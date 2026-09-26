class AddFieldsToProjetos < ActiveRecord::Migration[7.2]
  def change
    add_reference :projetos, :diretoria, foreign_key: true
    add_column :projetos, :data_inicio, :date
    add_column :projetos, :data_fim, :date
    add_column :projetos, :motivo_reprovacao, :text
  end
end
