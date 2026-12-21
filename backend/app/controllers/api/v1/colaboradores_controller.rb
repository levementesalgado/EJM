module Api
  module V1
    class ColaboradoresController < ApplicationController
      before_action :set_colaborador, only: [:show, :update, :destroy]
      before_action :require_cadastrar_pessoas!, only: [:create, :update]
      before_action :require_admin!, only: [:destroy]

      def index
        @colaboradores = Colaborador.busca_textual(params[:search], 'nome', 'ra', 'curso')
        @colaboradores = @colaboradores.order(:nome)

        render json: @colaboradores.map { |c| colaborador_json(c) }
      end

      def show
        render json: colaborador_detalhes_json(@colaborador)
      end

      def create
        @colaborador = Colaborador.new(colaborador_params)
        if @colaborador.save
          render json: colaborador_json(@colaborador), status: :created
        else
          render json: { errors: @colaborador.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @colaborador.update(colaborador_params)
          render json: colaborador_json(@colaborador)
        else
          render json: { errors: @colaborador.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        @colaborador.destroy
        head :no_content
      end

      private

      def set_colaborador
        @colaborador = Colaborador.find(params[:id])
      end

      def colaborador_params
        params.require(:colaborador).permit(:nome, :ra, :curso, :periodo, :skills, :areas_interesse, :horas_aacc, :ativo)
      end

      def colaborador_json(colaborador)
        {
          id: colaborador.id,
          nome: colaborador.nome,
          ra: colaborador.ra,
          curso: colaborador.curso,
          periodo: colaborador.periodo,
          skills: colaborador.skills,
          areas_interesse: colaborador.areas_interesse,
          horas_aacc: colaborador.horas_aacc,
          horas_disponiveis: colaborador.horas_disponiveis,
          ativo: colaborador.ativo,
          lotado: colaborador.lotado?,
          projetos_count: colaborador.projetos.count
        }
      end

      def colaborador_detalhes_json(colaborador)
        colaborador_json(colaborador).merge(
          prestador_servicos: colaborador.prestador_servicos.includes(:projeto).map { |ps|
            { projeto_id: ps.projeto_id, horas: ps.horas_alocadas, projeto_titulo: ps.projeto&.titulo }
          }
        )
      end
    end
  end
end
