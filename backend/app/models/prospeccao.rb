class Prospeccao < ApplicationRecord
  belongs_to :cliente

  validates :status, inclusion: { in: %w[pendente analisando convertido perdido], message: '%{value} não é um status válido' }
  validates :observacoes_ml, length: { maximum: 2000 }, allow_blank: true

  before_validation :set_defaults

  scope :pendentes, -> { where(status: 'pendente') }
  scope :ativas, -> { where(status: %w[pendente analisando]) }

  def pode_analisar?
    status.in?(%w[pendente analisando])
  end

  def converter!
    update!(status: 'convertido')
  end

  def perder!
    update!(status: 'perdido')
  end

  private

  def set_defaults
    self.status ||= 'pendente'
  end
end
