module Api
  module V1
    class DiretoriasController < ApplicationController
      before_action :set_diretoria, only: [:show, :update, :destroy]
      before_action :require_admin!, only: [:create, :destroy]
      before_action :authorize_update!, only: [:update]

      def index
        render json: Diretoria.order(:nome).map { |d| d.to_json_safe }
      end

      def show
        render json: @diretoria.to_json_safe
      end

      def create
        @diretoria = Diretoria.new(diretoria_params)
        @diretoria.senha = senha_param
        if @diretoria.save
          render json: @diretoria.to_json_safe, status: :created
        else
          render json: { errors: @diretoria.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @diretoria.update(diretoria_params)
          # Troca de senha é opcional e só pode ser feita por admin ou pelo
          # próprio usuário.
          @diretoria.update(senha: senha_param) if senha_param.present?
          render json: @diretoria.to_json_safe
        else
          render json: { errors: @diretoria.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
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

      def authorize_update!
        return if @current_diretor.admin? || @current_diretor.id == @diretoria.id

        render json: { error: 'Apenas a presidência pode editar outros membros' }, status: :forbidden
      end

      # O frontend envia {"diretoria": {..., "senha": "..."}}; clientes antigos
      # mandavam a senha na raiz do corpo.
      def senha_param
        params.dig(:diretoria, :senha).presence || params[:senha]
      end

      def diretoria_params
        params.require(:diretoria).permit(:nome, :ra, :curso, :cargo, :idade, :disponibilidade, :mandato_inicio, :mandato_fim)
      end
    end
  end
end
