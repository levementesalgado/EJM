class Diretoria < ApplicationRecord
  has_many :projetos, dependent: :nullify

  validates :nome, presence: { message: 'não pode ficar em branco' },
                   length: { minimum: 3, message: 'deve ter pelo menos 3 caracteres' }
  validates :ra, presence: { message: 'não pode ficar em branco' },
                 uniqueness: { message: 'já está cadastrado' }
  validates :curso, presence: { message: 'não pode ficar em branco' }
  validates :cargo, presence: { message: 'não pode ficar em branco' },
                    inclusion: { in: %w[Presidente Vice-Presidente Diretor-Academico Diretor-Financeiro Diretor-Comercial Diretor-Administrativo Diretor-Tecnico], message: '%{value} não é um cargo válido' }

  def senha=(plain_text)
    self.senha_hash = BCrypt::Password.create(plain_text)
  end

  def authenticate(plain_text)
    BCrypt::Password.new(senha_hash).is_password?(plain_text) ? self : nil
  end

  def admin?
    %w[Presidente Vice-Presidente].include?(cargo)
  end

  def pode_gerenciar_projetos?
    %w[Presidente Vice-Presidente Diretor-Comercial Diretor-Tecnico].include?(cargo)
  end

  def pode_gerenciar_financeiro?
    %w[Presidente Vice-Presidente Diretor-Financeiro Diretor-Administrativo].include?(cargo)
  end

  def pode_cadastrar_pessoas?
    %w[Presidente Vice-Presidente Diretor-Academico Diretor-Administrativo].include?(cargo)
  end

  def to_json_safe
    as_json(except: [:senha_hash])
  end
end
