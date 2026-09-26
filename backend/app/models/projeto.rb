class Projeto < ApplicationRecord
  belongs_to :cliente
  belongs_to :diretoria, optional: true
  has_one :contrato, dependent: :destroy
  has_many :prestador_servicos, dependent: :destroy
  has_many :colaboradores, through: :prestador_servicos
  has_many :financeiros, dependent: :destroy
  has_many :projeto_areas, dependent: :destroy
  has_many :area_atuacoes, through: :projeto_areas

  validates :titulo, presence: { message: 'não pode ficar em branco' },
                     length: { minimum: 5, message: 'deve ter pelo menos 5 caracteres' }
  validates :status, inclusion: { in: %w[pendente aprovado reprovado em_andamento concluido cancelado], message: '%{value} não é um status válido' }
  validates :valor, numericality: { greater_than: 0, message: 'deve ser maior que zero' }, allow_nil: true

  before_validation :set_defaults

  scope :ativos, -> { where(status: %w[pendente aprovado em_andamento]) }
  scope :por_status, ->(status) { where(status: status) }
  scope :recentes, -> { order(created_at: :desc) }

  def pode_aprovar?
    status == 'pendente'
  end

  def pode_iniciar?
    status == 'aprovado'
  end

  def pode_concluir?
    status == 'em_andamento'
  end

  def colaboradores_alocados
    colaboradores.pluck(:nome)
  end

  def total_horas
    prestador_servicos.sum(:horas_alocadas)
  end

  private

  def set_defaults
    self.status ||= 'pendente'
    self.data_criacao ||= Date.current
  end
end
