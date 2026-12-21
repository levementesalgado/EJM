module Api
  module V1
    class ContratosController < ApplicationController
      before_action :set_projeto
      before_action :set_contrato, only: [:show, :update]
      before_action :require_gerenciar_projetos!, only: [:create, :update]

      # GET /api/v1/contratos            -> todos os contratos
      # GET /api/v1/projetos/:id/contratos -> contratos do projeto
      def index
        contratos = escopo.includes(projeto: :cliente).order(created_at: :desc)
        contratos = contratos.where(status: params[:status]) if params[:status].present?

        render json: contratos.map { |c| contrato_json(c) }
      end

      def show
        render json: contrato_json(@contrato)
      end

      def create
        @contrato = escopo.new(contrato_params)
        if @contrato.save
          render json: contrato_json(@contrato), status: :created
        else
          render json: { errors: @contrato.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @contrato.update(contrato_params)
          render json: contrato_json(@contrato)
        else
          render json: { errors: @contrato.errors.full_messages }, status: :unprocessable_entity
        end
      end

      private

      def escopo
        @projeto ? @projeto.contratos : Contrato.all
      end

      def set_projeto
        @projeto = Projeto.find(params[:projeto_id]) if params[:projeto_id].present?
      end

      def set_contrato
        @contrato = escopo.find(params[:id])
      end

      def contrato_params
        params.require(:contrato).permit(:projeto_id, :valor, :periodo_inicio, :periodo_fim, :clausulas, :status, :anexo_path)
      end

      def contrato_json(contrato)
        {
          id: contrato.id,
          projeto_id: contrato.projeto_id,
          projeto_titulo: contrato.projeto&.titulo,
          cliente: contrato.projeto&.cliente&.razao_social,
          # BigDecimal viraria string no JSON e o Qt leria 0.
          valor: contrato.valor&.to_f,
          periodo_inicio: contrato.periodo_inicio,
          periodo_fim: contrato.periodo_fim,
          clausulas: contrato.clausulas,
          status: contrato.status,
          created_at: contrato.created_at,
          updated_at: contrato.updated_at
        }
      end
    end
  end
end
