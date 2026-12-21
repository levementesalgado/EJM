module Api
  module V1
    class AuthController < ApplicationController
      skip_before_action :authenticate_request, only: [:login]
      before_action :require_admin!, only: [:criar_conta]

      def login
        diretor = Diretoria.find_by(ra: params[:ra])
        if diretor&.authenticate(params[:senha])
          token = JsonWebToken.encode(diretor_id: diretor.id)
          render json: {
            token: token,
            diretor: diretor.to_json_safe
          }
        else
          render json: { error: 'RA ou senha inválidos' }, status: :unauthorized
        end
      end

      # Dados da conta logada (usada pela tela de perfil).
      def me
        render json: @current_diretor.to_json_safe
      end

      # Atualiza apenas os dados da própria conta. Cargo, RA e mandato não
      # podem ser alterados por aqui (só a presidência, via /diretorias).
      def perfil
        if @current_diretor.update(perfil_params.except(:senha))
          @current_diretor.update(senha: perfil_params[:senha]) if perfil_params[:senha].present?
          render json: @current_diretor.to_json_safe
        else
          render json: { errors: @current_diretor.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def criar_conta
        diretor = Diretoria.new(diretoria_params)
        diretor.senha = params.dig(:diretoria, :senha) || params[:senha]
        if diretor.save
          render json: diretor.to_json_safe, status: :created
        else
          render json: { errors: diretor.errors.full_messages }, status: :unprocessable_entity
        end
      end

      private

      def perfil_params
        params.require(:diretoria).permit(:nome, :curso, :idade, :disponibilidade, :senha)
      end

      def diretoria_params
        params.require(:diretoria).permit(:nome, :ra, :curso, :cargo, :idade, :disponibilidade, :mandato_inicio, :mandato_fim)
      end
    end
  end
end
