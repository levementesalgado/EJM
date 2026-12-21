module Api
  module V1
    # Séries agregadas para o painel de decisões (gráficos e KPIs).
    #
    # As agregações simples (group/count/sum) são feitas em SQL. As séries
    # temporais e as que precisam de tratamento de nulos/fallback são
    # montadas em Ruby para não depender de funções de data específicas do
    # SQLite (assim o código continua portátil para Postgres/MySQL).
    class GraficosController < ApplicationController
      MESES = %w[Jan Fev Mar Abr Mai Jun Jul Ago Set Out Nov Dez].freeze
      MESES_JANELA = 12
      LIMITE_HORAS = 480
      TOP = 8

      def index
        render json: {
          financeiro_mensal: financeiro_mensal,
          financeiro_por_tipo: financeiro_por_tipo,
          financeiro_por_categoria: financeiro_por_categoria,
          financeiro_por_projeto: financeiro_por_projeto,
          projetos_por_status: projetos_por_status,
          projetos_por_area: projetos_por_area,
          projetos_por_mes: projetos_por_mes,
          projetos_por_cliente: projetos_por_cliente,
          projetos_por_prazo: projetos_por_prazo,
          horas_por_colaborador: horas_por_colaborador,
          colaboradores_por_curso: colaboradores_por_curso,
          prospeccoes_por_status: agrupar_contagem(Prospeccao.group(:status).count),
          contratos_por_status: contratos_por_status,
          resumo: resumo
        }
      end

      private

      def meses_da_janela
        @meses_da_janela ||= begin
          inicio = (MESES_JANELA - 1).months.ago.to_date.beginning_of_month
          (0...MESES_JANELA).map { |i| (inicio + i.months).strftime('%Y-%m') }
        end
      end

      def rotulo_mes(chave)
        ano, mes = chave.split('-').map(&:to_i)
        "#{MESES[mes - 1]}/#{format('%02d', ano % 100)}"
      end

      def financeiro_mensal
        inicio = Date.strptime("#{meses_da_janela.first}-01", '%Y-%m-%d')
        dados = Financeiro.where(data: inicio..Date.current.end_of_month).pluck(:data, :tipo, :valor)

        por_mes = meses_da_janela.index_with { { entradas: 0.0, saidas: 0.0 } }
        dados.each do |data, tipo, valor|
          bucket = por_mes[data.to_s[0, 7]]
          next unless bucket

          if tipo == 'entrada'
            bucket[:entradas] += valor.to_f
          else
            bucket[:saidas] += valor.to_f
          end
        end

        acumulado = 0.0
        meses_da_janela.map do |chave|
          valores = por_mes[chave]
          saldo = valores[:entradas] - valores[:saidas]
          acumulado += saldo
          {
            chave: chave,
            rotulo: rotulo_mes(chave),
            entradas: arredondar(valores[:entradas]),
            saidas: arredondar(valores[:saidas]),
            saldo: arredondar(saldo),
            acumulado: arredondar(acumulado)
          }
        end
      end

      def financeiro_por_tipo
        Financeiro.group(:tipo).sum(:valor)
                   .map { |tipo, valor| { chave: tipo, valor: arredondar(valor) } }
                   .sort_by { |item| -item[:valor] }
      end

      def financeiro_por_categoria
        totais = Hash.new(0.0)
        Financeiro.where.not(tipo: 'entrada').pluck(:categoria, :valor).each do |categoria, valor|
          totais[categoria.presence || 'Sem categoria'] += valor.to_f
        end

        totais.map { |chave, valor| { chave: chave, valor: arredondar(valor) } }
              .sort_by { |item| -item[:valor] }
              .first(TOP)
      end

      def financeiro_por_projeto
        Financeiro.where(tipo: 'entrada').where.not(projeto_id: nil)
                   .joins(:projeto)
                   .group('projetos.titulo')
                   .sum(:valor)
                   .map { |titulo, valor| { chave: titulo, valor: arredondar(valor) } }
                   .sort_by { |item| -item[:valor] }
                   .first(TOP)
      end

      def projetos_por_status
        contagem = Projeto.group(:status).count
        valores = Projeto.group(:status).sum(:valor)

        contagem.map do |status, quantidade|
          { chave: status, quantidade: quantidade, valor: arredondar(valores[status]) }
        end.sort_by { |item| -item[:quantidade] }
      end

      def projetos_por_area
        totais = Hash.new { |hash, chave| hash[chave] = { quantidade: 0, valor: 0.0 } }
        ProjetoArea.joins(:area_atuacao, :projeto)
                   .pluck('area_atuacoes.nome', 'projetos.valor')
                   .each do |nome, valor|
          totais[nome][:quantidade] += 1
          totais[nome][:valor] += valor.to_f
        end

        totais.map do |chave, dados|
          { chave: chave, quantidade: dados[:quantidade], valor: arredondar(dados[:valor]) }
        end.sort_by { |item| -item[:quantidade] }
      end

      def projetos_por_mes
        inicio = Date.strptime("#{meses_da_janela.first}-01", '%Y-%m-%d')
        por_mes = meses_da_janela.index_with { { quantidade: 0, valor: 0.0 } }

        Projeto.pluck(:data_criacao, :created_at, :valor).each do |data_criacao, created_at, valor|
          data = data_criacao || created_at&.to_date
          next unless data

          bucket = por_mes[data.strftime('%Y-%m')]
          next unless bucket
          next if data < inicio

          bucket[:quantidade] += 1
          bucket[:valor] += valor.to_f
        end

        meses_da_janela.map do |chave|
          dados = por_mes[chave]
          {
            chave: chave,
            rotulo: rotulo_mes(chave),
            quantidade: dados[:quantidade],
            valor: arredondar(dados[:valor])
          }
        end
      end

      def projetos_por_cliente
        contagem = Projeto.joins(:cliente).group('clientes.razao_social').count
        valores = Projeto.joins(:cliente).group('clientes.razao_social').sum(:valor)

        contagem.map do |cliente, quantidade|
          {
            chave: cliente,
            quantidade: quantidade,
            valor: arredondar(valores[cliente])
          }
        end.sort_by { |item| -item[:valor] }.first(TOP)
      end

      def projetos_por_prazo
        faixas = ['Atrasado', '0-30d', '31-60d', '61-90d', '>90d', 'Sem prazo']
        contagem = faixas.index_with(0)
        valores = faixas.index_with(0.0)
        ativos = Projeto.where(status: %w[pendente aprovado em_andamento])

        ativos.pluck(:prazo, :valor).each do |prazo, valor|
          faixa =
            if prazo.nil?
              'Sem prazo'
            else
              dias = (prazo - Date.current).to_i
              if dias.negative? then 'Atrasado'
              elsif dias <= 30 then '0-30d'
              elsif dias <= 60 then '31-60d'
              elsif dias <= 90 then '61-90d'
              else '>90d'
              end
            end
          contagem[faixa] += 1
          valores[faixa] += valor.to_f
        end

        faixas.map do |faixa|
          { chave: faixa, quantidade: contagem[faixa], valor: arredondar(valores[faixa]) }
        end
      end

      def horas_por_colaborador
        somas = PrestadorServico.joins(:colaborador)
                                .group('colaboradores.nome')
                                .sum(:horas_alocadas)
                                .sort_by { |_, horas| -horas }
                                .first(8)

        somas.map do |nome, horas|
          alocadas = horas.to_i
          {
            chave: nome,
            valor: alocadas,
            disponivel: [LIMITE_HORAS - alocadas, 0].max,
            limite: LIMITE_HORAS
          }
        end
      end

      def colaboradores_por_curso
        Colaborador.ativos.group(:curso).count
                   .map { |curso, quantidade| { chave: curso, quantidade: quantidade } }
                   .sort_by { |item| -item[:quantidade] }
      end

      def contratos_por_status
        contagem = Contrato.group(:status).count
        valores = Contrato.group(:status).sum(:valor)

        contagem.map do |status, quantidade|
          { chave: status, quantidade: quantidade, valor: arredondar(valores[status]) }
        end.sort_by { |item| -item[:quantidade] }
      end

      def agrupar_contagem(contagem)
        contagem.map { |chave, quantidade| { chave: chave, quantidade: quantidade } }
                .sort_by { |item| -item[:quantidade] }
      end

      def resumo
        por_tipo = Financeiro.group(:tipo).sum(:valor)
        entradas = por_tipo['entrada'].to_f
        saidas = por_tipo.except('entrada').values.sum(&:to_f)

        projetos = Projeto.all
        por_status = projetos.group(:status).count
        ativos = por_status.slice('pendente', 'aprovado', 'em_andamento').values.sum
        valor_pipeline = projetos.where(status: %w[pendente aprovado em_andamento]).sum(:valor).to_f
        valores_com_projeto = projetos.where.not(valor: nil).where('valor > 0')
        ticket_medio = valores_com_projeto.average(:valor).to_f

        prospeccoes_por_status = Prospeccao.group(:status).count
        total_prospeccoes = prospeccoes_por_status.values.sum
        convertidas = prospeccoes_por_status['convertido'].to_i

        colaboradores_ativos = Colaborador.ativos
        horas_alocadas = PrestadorServico.sum(:horas_alocadas).to_i
        capacidade = colaboradores_ativos.count * LIMITE_HORAS

        atrasados = projetos.where(status: %w[pendente aprovado em_andamento])
                            .where.not(prazo: nil)
                            .where('prazo < ?', Date.current)
                            .count

        {
          entradas: arredondar(entradas),
          saidas: arredondar(saidas),
          saldo: arredondar(entradas - saidas),
          projetos: projetos.count,
          projetos_ativos: ativos,
          projetos_atrasados: atrasados,
          valor_pipeline: arredondar(valor_pipeline),
          ticket_medio: arredondar(ticket_medio),
          clientes: Cliente.count,
          colaboradores: colaboradores_ativos.count,
          colaboradores_disponiveis: colaboradores_ativos.where('horas_aacc < ?', LIMITE_HORAS).count,
          horas_alocadas: horas_alocadas,
          horas_capacidade: capacidade,
          ocupacao_horas: capacidade.positive? ? (horas_alocadas.to_f / capacidade * 100).round(1) : 0.0,
          prospeccoes: Prospeccao.count,
          prospeccoes_ativas: Prospeccao.ativas.count,
          prospeccoes_convertidas: convertidas,
          taxa_conversao: total_prospeccoes.positive? ? (convertidas.to_f / total_prospeccoes * 100).round(1) : 0.0,
          contratos: Contrato.count,
          contratos_ativos: Contrato.ativos.count,
          valor_contratado: arredondar(Contrato.sum(:valor))
        }
      end

      def arredondar(valor)
        valor.to_f.round(2)
      end
    end
  end
end
