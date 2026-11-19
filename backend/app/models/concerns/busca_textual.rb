# Busca textual parcial e case-insensitive compatível com SQLite e PostgreSQL.
#
# SQLite não implementa ILIKE. LOWER(coluna) LIKE LOWER(?) funciona nos dois
# bancos e mantém a busca parcial. Acentuação não é normalizada (limitação
# conhecida; exigiria a extensão unaccent no PostgreSQL ou normalizar na
# aplicação).
module BuscaTextual
  extend ActiveSupport::Concern

  class_methods do
    # Ex.: Cliente.busca_textual(params[:search], 'razao_social', 'cnpj')
    def busca_textual(termo, *colunas)
      valor = termo.to_s.strip
      return all if valor.empty? || colunas.empty?

      padrao = "%#{sanitize_sql_like(valor.downcase)}%"
      condicoes = colunas.map { |coluna| "LOWER(#{coluna}) LIKE ? ESCAPE '\\'" }.join(' OR ')
      where(condicoes, *Array.new(colunas.size, padrao))
    end
  end
end
