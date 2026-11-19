class RemoveHorasDisponiveisFromColaboradores < ActiveRecord::Migration[7.2]
  # A coluna era sempre 0 e nunca atualizada; o valor real é calculado pelo
  # método Colaborador#horas_disponiveis (480 - horas_aacc). Manter a coluna
  # apenas confundia (o método sombreava o atributo).
  def up
    remove_column :colaboradores, :horas_disponiveis
  end

  def down
    add_column :colaboradores, :horas_disponiveis, :integer, default: 0
  end
end
