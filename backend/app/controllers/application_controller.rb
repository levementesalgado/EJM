class ApplicationController < ActionController::API
  before_action :authenticate_request

  private

  def authenticate_request
    token = request.headers['Authorization']&.split(' ')&.last
    if token
      decoded = JsonWebToken.decode(token)
      @current_diretor = Diretoria.find(decoded[:diretor_id])
    else
      render json: { error: 'Token não fornecido' }, status: :unauthorized
    end
  rescue => e
    render json: { error: 'Token inválido' }, status: :unauthorized
  end

  def require_diretoria!
    unless @current_diretor
      render json: { error: 'Acesso não autorizado' }, status: :forbidden
    end
  end

  def require_cargo(*cargos)
    unless cargos.map(&:downcase).include?(@current_diretor&.cargo&.downcase)
      render json: { error: "Acesso restrito a: #{cargos.join(', ')}" }, status: :forbidden
    end
  end

  def current_diretor
    @current_diretor
  end
end
