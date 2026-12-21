module Api
  module V1
    class FinanceirosController < ApplicationController
      before_action :set_projeto
      before_action :set_financeiro, only: [:show, :update]
      before_action :require_gerenciar_financeiro!, only: [:create, :update]

      # GET /api/v1/financeiros            -> todos os lançamentos
      # GET /api/v1/projetos/:id/financeiros -> lançamentos do projeto
      def index
        financeiros = escopo.includes(:projeto).recentes
        financeiros = financeiros.por_tipo(params[:tipo]) if params[:tipo].present?

        # Os totais usam a mesma base filtrada por tipo/projeto, mas sem o
        # filtro :tipo, para que o resumo reflita o recorte da tela.
        base = escopo
        entradas = base.entradas.sum(:valor).to_f
        saidas = base.saidas.sum(:valor).to_f

        render json: {
          # BigDecimal é serializado como string pelo Rails; o frontend Qt
          # espera número, então convertemos explicitamente.
          financeiros: financeiros.map { |f| financeiro_json(f) },
          resumo: {
            entradas: entradas,
            saidas: saidas,
            saldo: entradas - saidas,
            total_transacoes: base.count
          }
        }
      end

      def show
        render json: financeiro_json(@financeiro)
      end

      def create
        @financeiro = escopo.new(financeiro_params)
        if @financeiro.save
          render json: financeiro_json(@financeiro), status: :created
        else
          render json: { errors: @financeiro.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @financeiro.update(financeiro_params)
          render json: financeiro_json(@financeiro)
        else
          render json: { errors: @financeiro.errors.full_messages }, status: :unprocessable_entity
        end
      end

      private

      def escopo
        @projeto ? @projeto.financeiros : Financeiro.all
      end

      def set_projeto
        @projeto = Projeto.find(params[:projeto_id]) if params[:projeto_id].present?
      end

      def set_financeiro
        @financeiro = escopo.find(params[:id])
      end

      def financeiro_json(financeiro)
        financeiro.as_json.merge(
          'valor' => financeiro.valor&.to_f,
          'projeto_id' => financeiro.projeto_id,
          'projeto_titulo' => financeiro.projeto&.titulo
        )
      end

      def financeiro_params
        params.require(:financeiro).permit(:tipo, :valor, :descricao, :data, :categoria, :impostos, :descontos, :projeto_id)
      end
    end
  end
end
