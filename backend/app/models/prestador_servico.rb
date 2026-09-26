class PrestadorServico < ApplicationRecord
  belongs_to :colaborador
  belongs_to :projeto

  validates :horas_alocadas, presence: { message: 'não pode ficar em branco' },
                             numericality: { greater_than: 0, message: 'deve ser maior que zero' }
  validate :colaborador_nao_lotado
  validate :projeto_ativo

  scope :por_projeto, ->(projeto_id) { where(projeto_id: projeto_id) }
  scope :por_colaborador, ->(colaborador_id) { where(colaborador_id: colaborador_id) }

  private

  def colaborador_nao_lotado
    return unless colaborador

    total_horas = colaborador.prestador_servicos.sum(:horas_alocadas) + (horas_alocadas || 0)
    if total_horas > 480
      errors.add(:horas_alocadas, "excede o limite de horas disponível (restam #{colaborador.horas_disponiveis}h)")
    end
  end

  def projeto_ativo
    return unless projeto
    unless projeto.status.in?(%w[aprovado em_andamento])
      errors.add(:base, 'Só é possível alocar colaboradores em projetos aprovados ou em andamento')
    end
  end
end
