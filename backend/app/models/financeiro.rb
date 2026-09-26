class Financeiro < ApplicationRecord
  belongs_to :projeto, optional: true

  validates :tipo, presence: { message: 'não pode ficar em branco' },
                   inclusion: { in: %w[entrada saida despesa infraestrutura evento], message: '%{value} não é um tipo válido' }
  validates :valor, presence: { message: 'não pode ficar em branco' },
                    numericality: { greater_than: 0, message: 'deve ser maior que zero' }
  validates :data, presence: { message: 'não pode ficar em branco' }
  validates :descricao, presence: { message: 'não pode ficar em branco' }

  scope :entradas, -> { where(tipo: 'entrada') }
  scope :saidas, -> { where(tipo: %w[saida despesa infraestrutura evento]) }
  scope :por_periodo, ->(inicio, fim) { where(data: inicio..fim) }
  scope :por_tipo, ->(tipo) { where(tipo: tipo) }
  scope :recentes, -> { order(data: :desc) }

  def lucro?
    tipo == 'entrada'
  end

  def saldo
    entradas.sum(:valor) - saidas.sum(:valor)
  end
end
