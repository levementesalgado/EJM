class Cliente < ApplicationRecord
  has_many :projetos, dependent: :destroy
  has_many :prospeccoes, dependent: :destroy

  validates :razao_social, presence: { message: 'não pode ficar em branco' },
                           length: { minimum: 3, message: 'deve ter pelo menos 3 caracteres' }
  validates :cnpj, presence: { message: 'não pode ficar em branco' },
                   uniqueness: { message: 'já está cadastrado' },
                   format: { with: /\A\d{2}\.\d{3}\.\d{3}\/\d{4}-\d{2}\z/, message: 'formato inválido (XX.XXX.XXX/XXXX-XX)', allow_blank: true }
  validates :email, format: { with: URI::MailTo::EMAIL_REGEXP, message: 'formato de email inválido' }, allow_blank: true
  validates :telefone, format: { with: /\A[\d\s\-\(\)]+\z/, message: 'formato inválido' }, allow_blank: true

  def projetos_ativos
    projetos.where(status: %w[pendente aprovado em_andamento])
  end

  def total_projetos
    projetos.count
  end
end
