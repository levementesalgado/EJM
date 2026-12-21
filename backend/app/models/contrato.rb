class Contrato < ApplicationRecord
  belongs_to :projeto

  validates :status, inclusion: { in: %w[rascunho ativo finalizado cancelado], message: '%{value} não é um status válido' }
  validates :valor, numericality: { greater_than: 0, message: 'deve ser maior que zero' }, allow_nil: true

  before_validation :set_defaults
  validate :periodo_valido

  scope :ativos, -> { where(status: 'ativo') }

  private

  def set_defaults
    self.status ||= 'rascunho'
  end

  def periodo_valido
    return if periodo_inicio.blank? || periodo_fim.blank?
    return if periodo_fim >= periodo_inicio

    errors.add(:periodo_fim, 'deve ser igual ou posterior ao início')
  end
end
