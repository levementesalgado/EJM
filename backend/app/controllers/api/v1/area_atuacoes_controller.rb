module Api
  module V1
    class AreaAtuacoesController < ApplicationController
      before_action :set_area_atuacao, only: [:show, :update, :destroy]

      def index
        render json: AreaAtuacao.all.map { |a|
          {
            id: a.id,
            nome: a.nome,
            descricao: a.descricao,
            projetos_count: a.projetos.count
          }
        }
      end

      def show
        render json: @area_atuacao.as_json.merge(projetos_count: @area_atuacao.projetos.count)
      end

      def create
        unless @current_diretor.admin?
          return render json: { error: 'Apenas o presidente pode criar áreas de atuação' }, status: :forbidden
        end

        @area_atuacao = AreaAtuacao.new(area_atuacao_params)
        if @area_atuacao.save
          render json: @area_atuacao, status: :created
        else
          render json: { errors: @area_atuacao.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        unless @current_diretor.admin?
          return render json: { error: 'Apenas o presidente pode editar áreas de atuação' }, status: :forbidden
        end

        if @area_atuacao.update(area_atuacao_params)
          render json: @area_atuacao
        else
          render json: { errors: @area_atuacao.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        unless @current_diretor.admin?
          return render json: { error: 'Apenas o presidente pode remover áreas de atuação' }, status: :forbidden
        end

        @area_atuacao.destroy
        head :no_content
      end

      private

      def set_area_atuacao
        @area_atuacao = AreaAtuacao.find(params[:id])
      end

      def area_atuacao_params
        params.require(:area_atuacao).permit(:nome, :descricao)
      end
    end
  end
end
