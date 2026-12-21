#!/bin/bash
# Renderiza os blocos ```plantuml dos documentos em docs/ para SVG.
#
# Requisitos:
#   - python3
#   - PlantUML: comando `plantuml`, ou PLANTUML_JAR apontando para o .jar,
#     ou ~/.local/opt/plantuml/plantuml.jar
#   - Java no PATH quando o .jar for usado
#
# Uso:
#   ./scripts/render-docs.sh            # gera docs/diagramas/*.svg
#   PLANTUML_JAR=/caminho/plantuml.jar ./scripts/render-docs.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
DOCS="$ROOT/docs"
SAIDA="$DOCS/diagramas"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

if command -v plantuml >/dev/null 2>&1; then
  PLANTUML=(plantuml)
elif [ -n "${PLANTUML_JAR:-}" ] && [ -f "$PLANTUML_JAR" ]; then
  PLANTUML=(java -jar "$PLANTUML_JAR")
elif [ -f "$HOME/.local/opt/plantuml/plantuml.jar" ]; then
  PLANTUML=(java -jar "$HOME/.local/opt/plantuml/plantuml.jar")
else
  echo "ERRO: PlantUML não encontrado. Instale o comando 'plantuml' ou defina PLANTUML_JAR." >&2
  exit 1
fi

mkdir -p "$SAIDA"

TOTAL="$(python3 - "$DOCS" "$TMP" <<'PY'
import pathlib, re, sys

docs, tmp = map(pathlib.Path, sys.argv[1:3])
total = 0

for md in sorted(docs.glob('*.md')):
    texto = md.read_text(encoding='utf-8')
    blocos = re.findall(r'```plantuml\n(.*?)```', texto, re.S)

    for indice, bloco in enumerate(blocos, 1):
        destino = tmp / f"{md.stem}-{indice:02d}.puml"
        destino.write_text(bloco, encoding='utf-8')
        total += 1

print(total)
PY
)"

if [ "$TOTAL" = "0" ]; then
  echo "Nenhum bloco PlantUML encontrado em $DOCS."
  exit 0
fi

echo "Renderizando $TOTAL diagrama(s)..."
# Smetana é o motor de layout interno do PlantUML: dispensa o Graphviz.
"${PLANTUML[@]}" -charset UTF-8 -tsvg -Playout=smetana -o "$SAIDA" "$TMP"/*.puml

echo "Diagramas gerados em $SAIDA"
