module Api
  module V1
    class DiretoriasController < ApplicationController
      before_action :set_diretoria, only: [:show, :update, :destroy]

      def index
        render json: Diretoria.all.map { |d| d.to_json_safe }
      end

      def show
        render json: @diretoria.to_json_safe
      end

      def create
        unless @current_diretor.admin?
          return render json: { error: 'Apenas o presidente pode cadastrar membros da diretoria' }, status: :forbidden
        end

        @diretoria = Diretoria.new(diretoria_params)
        @diretoria.senha = params[:senha]
        if @diretoria.save
          render json: @diretoria.to_json_safe, status: :created
        else
          render json: { errors: @diretoria.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        unless @current_diretor.admin? || @current_diretor.id == @diretoria.id
          return render json: { error: 'Apenas o presidente pode editar outros membros' }, status: :forbidden
        end

        if @diretoria.update(diretoria_params)
          render json: @diretoria.to_json_safe
        else
          render json: { errors: @diretoria.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        unless @current_diretor.admin?
          return render json: { error: 'Apenas o presidente pode remover membros da diretoria' }, status: :forbidden
        end

        if @diretoria.id == @current_diretor.id
          return render json: { error: 'Você não pode remover a si mesmo' }, status: :forbidden
        end

        @diretoria.destroy
        head :no_content
      end

      private

      def set_diretoria
        @diretoria = Diretoria.find(params[:id])
      end

      def diretoria_params
        params.require(:diretoria).permit(:nome, :ra, :curso, :cargo, :idade, :disponibilidade, :mandato_inicio, :mandato_fim)
      end
    end
  end
end
