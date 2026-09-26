class AreaAtuacao < ApplicationRecord
  has_many :projeto_areas, dependent: :destroy
  has_many :projetos, through: :projeto_areas

  validates :nome, presence: { message: 'não pode ficar em branco' },
                   uniqueness: { message: 'já está cadastrada' }
  validates :descricao, length: { maximum: 500, message: 'deve ter no máximo 500 caracteres' }, allow_blank: true
end
