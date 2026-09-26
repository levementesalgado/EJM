module Api
  module V1
    class FinanceirosController < ApplicationController
      before_action :set_projeto
      before_action :set_financeiro, only: [:show, :update]

      def index
        financeiros = @projeto.financeiros.recentes

        if params[:tipo].present?
          financeiros = financeiros.por_tipo(params[:tipo])
        end

        entradas = financeiros.entradas.sum(:valor)
        saidas = financeiros.saidas.sum(:valor)

        render json: {
          financeiros: financeiros.as_json,
          resumo: {
            entradas: entradas,
            saidas: saidas,
            saldo: entradas - saidas,
            total_transacoes: financeiros.count
          }
        }
      end

      def show
        render json: @financeiro.as_json
      end

      def create
        unless @current_diretor.pode_gerenciar_financeiro?
          return render json: { error: 'Acesso restrito a diretoria financeira e administrativa' }, status: :forbidden
        end

        @financeiro = @projeto.financeiros.new(financeiro_params)
        if @financeiro.save
          render json: @financeiro, status: :created
        else
          render json: { errors: @financeiro.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        unless @current_diretor.pode_gerenciar_financeiro?
          return render json: { error: 'Acesso restrito a diretoria financeira e administrativa' }, status: :forbidden
        end

        if @financeiro.update(financeiro_params)
          render json: @financeiro
        else
          render json: { errors: @financeiro.errors.full_messages }, status: :unprocessable_entity
        end
      end

      private

      def set_projeto
        @projeto = Projeto.find(params[:projeto_id])
      end

      def set_financeiro
        @financeiro = @projeto.financeiros.find(params[:id])
      end

      def financeiro_params
        params.require(:financeiro).permit(:tipo, :valor, :descricao, :data, :categoria, :impostos, :descontos)
      end
    end
  end
end
