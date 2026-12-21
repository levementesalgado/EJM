class AddIndicesDeConsulta < ActiveRecord::Migration[7.2]
  # Índices para os filtros mais usados (status nas telas e agregações dos
  # gráficos). `if_not_exists` mantém a migração segura em bases antigas.
  def change
    add_index :prospeccoes, :status, if_not_exists: true
    add_index :contratos, :status, if_not_exists: true
    add_index :financeiros, [:tipo, :data], if_not_exists: true
  end
end
