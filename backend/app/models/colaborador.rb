class Colaborador < ApplicationRecord
  has_many :prestador_servicos, dependent: :destroy
  has_many :projetos, through: :prestador_servicos

  validates :nome, presence: { message: 'não pode ficar em branco' },
                   length: { minimum: 3, message: 'deve ter pelo menos 3 caracteres' }
  validates :ra, presence: { message: 'não pode ficar em branco' },
                 uniqueness: { message: 'já está cadastrado' }
  validates :curso, presence: { message: 'não pode ficar em branco' }
  validates :periodo, numericality: { only_integer: true, greater_than: 0, less_than_or_equal_to: 10, message: 'deve ser entre 1 e 10' }, allow_nil: true
  validates :horas_aacc, numericality: { greater_than_or_equal_to: 0, message: 'não pode ser negativa' }

  before_validation :set_defaults

  scope :ativos, -> { where(ativo: true) }
  scope :disponiveis, -> { ativos.where('horas_aacc < 480') }

  def horas_disponiveis
    max_horas = 480
    max_horas - (horas_aacc || 0)
  end

  def horas_restantes
    horas_disponiveis
  end

  def lotado?
    (horas_aacc || 0) >= 480
  end

  private

  def set_defaults
    self.horas_aacc ||= 0
    self.ativo = true if ativo.nil?
  end
end
