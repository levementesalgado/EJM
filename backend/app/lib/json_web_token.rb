class JsonWebToken
  # Erro de token inválido/expirado, capturado pelo ApplicationController.
  class DecodeError < StandardError; end

  ALGORITHM = 'HS256'.freeze
  EXPIRACAO_PADRAO = 24.hours

  def self.encode(payload, exp = EXPIRACAO_PADRAO.from_now)
    payload = payload.dup
    payload[:exp] = exp.to_i
    JWT.encode(payload, secret, ALGORITHM)
  end

  def self.decode(token)
    decoded = JWT.decode(token, secret, true, algorithm: ALGORITHM).first
    HashWithIndifferentAccess.new(decoded)
  rescue JWT::DecodeError, JWT::ExpiredSignature => e
    raise DecodeError, e.message
  end

  def self.secret
    ENV.fetch('EJM_JWT_SECRET') { Rails.application.secret_key_base }
  end
  private_class_method :secret
end
