class Contrato < ApplicationRecord
  belongs_to :projeto

  validates :status, inclusion: { in: %w[rascunho ativo finalizado cancelado], message: '%{value} não é um status válido' }
  validates :valor, numericality: { greater_than: 0, message: 'deve ser maior que zero' }, allow_nil: true

  before_validation :set_defaults

  scope :ativos, -> { where(status: 'ativo') }

  private

  def set_defaults
    self.status ||= 'rascunho'
  end
end
