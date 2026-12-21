module Api
  module V1
    class DashboardController < ApplicationController
      def index
        projetos = Projeto.all
        clientes = Cliente.all
        colaboradores = Colaborador.all
        por_status = projetos.group(:status).count

        render json: {
          projetos: {
            total: projetos.count,
            pendentes: por_status['pendente'].to_i,
            aprovados: por_status['aprovado'].to_i,
            em_andamento: por_status['em_andamento'].to_i,
            concluidos: por_status['concluido'].to_i,
            reprovados: por_status['reprovado'].to_i,
            valor_total: projetos.where(status: %w[aprovado em_andamento concluido]).sum(:valor).to_f,
            recentes: projetos.recentes.limit(5).map { |p|
              {
                id: p.id,
                titulo: p.titulo,
                status: p.status,
                valor: p.valor&.to_f,
                cliente: p.cliente&.razao_social
              }
            }
          },
          clientes: {
            total: clientes.count,
            com_projetos_ativos: clientes.joins(:projetos).where(projetos: { status: %w[pendente aprovado em_andamento] }).distinct.count
          },
          colaboradores: {
            total: colaboradores.count,
            ativos: colaboradores.ativos.count,
            disponiveis: colaboradores.disponiveis.count,
            lotados: colaboradores.where('horas_aacc >= 480').count
          },
          financeiro: {
            entradas: Financeiro.entradas.sum(:valor).to_f,
            saidas: Financeiro.saidas.sum(:valor).to_f,
            saldo: (Financeiro.entradas.sum(:valor) - Financeiro.saidas.sum(:valor)).to_f
          },
          prospeccoes: {
            total: Prospeccao.count,
            pendentes: Prospeccao.pendentes.count,
            ativas: Prospeccao.ativas.count,
            convertidas: Prospeccao.where(status: 'convertido').count
          }
        }
      end
    end
  end
end
