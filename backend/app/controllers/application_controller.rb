class ApplicationController < ActionController::API
  before_action :authenticate_request

  private

  def authenticate_request
    token = request.headers['Authorization']&.split(' ')&.last

    if token.blank?
      return render json: { error: 'Token não fornecido' }, status: :unauthorized
    end

    decoded = JsonWebToken.decode(token)
    @current_diretor = Diretoria.find_by(id: decoded[:diretor_id])

    unless @current_diretor
      render json: { error: 'Usuário do token não encontrado' }, status: :unauthorized
    end
  rescue JsonWebToken::DecodeError
    render json: { error: 'Token inválido ou expirado' }, status: :unauthorized
  end

  # Filtros de autorização (RBAC). Usar como before_action para que o render
  # interrompa a cadeia antes da action.
  def require_admin!
    return if @current_diretor&.admin?

    render json: { error: 'Acesso restrito à presidência' }, status: :forbidden
  end

  def require_gerenciar_projetos!
    return if @current_diretor&.pode_gerenciar_projetos?

    render json: { error: 'Acesso restrito à diretoria comercial, técnica e presidência' }, status: :forbidden
  end

  def require_gerenciar_financeiro!
    return if @current_diretor&.pode_gerenciar_financeiro?

    render json: { error: 'Acesso restrito à diretoria financeira, administrativa e presidência' }, status: :forbidden
  end

  def require_cadastrar_pessoas!
    return if @current_diretor&.pode_cadastrar_pessoas?

    render json: { error: 'Acesso restrito à diretoria acadêmica, administrativa e presidência' }, status: :forbidden
  end

  def current_diretor
    @current_diretor
  end
end
