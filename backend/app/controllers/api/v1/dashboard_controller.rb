module Api
  module V1
    class DashboardController < ApplicationController
      def index
        projetos = Projeto.all
        clientes = Cliente.all
        colaboradores = Colaborador.all

        render json: {
          projetos: {
            total: projetos.count,
            pendentes: projetos.por_status('pendente').count,
            aprovados: projetos.por_status('aprovado').count,
            em_andamento: projetos.por_status('em_andamento').count,
            concluidos: projetos.por_status('concluido').count,
            reprovados: projetos.por_status('reprovado').count,
            valor_total: projetos.where(status: %w[aprovado em_andamento concluido]).sum(:valor),
            recentes: projetos.recentes.limit(5).map { |p|
              {
                id: p.id,
                titulo: p.titulo,
                status: p.status,
                valor: p.valor,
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
            entradas: Financeiro.entradas.sum(:valor),
            saidas: Financeiro.saidas.sum(:valor),
            saldo: Financeiro.entradas.sum(:valor) - Financeiro.saidas.sum(:valor)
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
