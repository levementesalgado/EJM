module Api
  module V1
    class PrestadorServicosController < ApplicationController
      before_action :set_prestador_servico, only: [:show, :update, :destroy]
      before_action :require_gerenciar_projetos!, only: [:create, :update, :destroy]

      def index
        prestador_servicos = PrestadorServico.includes(:colaborador, :projeto).order(created_at: :desc)

        prestador_servicos = prestador_servicos.where(projeto_id: params[:projeto_id]) if params[:projeto_id].present?
        prestador_servicos = prestador_servicos.where(colaborador_id: params[:colaborador_id]) if params[:colaborador_id].present?

        render json: prestador_servicos.map { |ps|
          {
            id: ps.id,
            horas_alocadas: ps.horas_alocadas,
            data_inicio: ps.data_inicio,
            data_fim: ps.data_fim,
            created_at: ps.created_at,
            colaborador: ps.colaborador&.as_json(only: [:id, :nome, :ra]),
            projeto: ps.projeto&.as_json(only: [:id, :titulo, :status])
          }
        }
      end

      def show
        render json: @prestador_servico.as_json(include: { colaborador: { only: [:id, :nome, :ra, :curso] }, projeto: { only: [:id, :titulo, :status] } })
      end

      def create
        @prestador_servico = PrestadorServico.new(prestador_servico_params)
        if @prestador_servico.save
          render json: @prestador_servico.as_json(include: [:colaborador]), status: :created
        else
          render json: { errors: @prestador_servico.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @prestador_servico.update(prestador_servico_params)
          render json: @prestador_servico.as_json(include: [:colaborador])
        else
          render json: { errors: @prestador_servico.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        @prestador_servico.destroy
        head :no_content
      end

      private

      def set_prestador_servico
        @prestador_servico = PrestadorServico.find(params[:id])
      end

      def prestador_servico_params
        params.require(:prestador_servico).permit(:colaborador_id, :projeto_id, :horas_alocadas, :data_inicio, :data_fim)
      end
    end
  end
end
