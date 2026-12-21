#!/bin/bash
# Monta o AppDir (frontend + backend + Qt 5 + Ruby) e, se possível, gera o
# AppImage único que roda servidor e interface.
#
# Requisitos:
#   - cmake, g++, Qt 5.15 (Widgets, Charts, Network) em QT_PREFIX.
#   - ruby + bundle para instalar as gems do backend.
#   - appimagetool no PATH (ou baixe e rode com --appimage-extract-and-run)
#     para gerar o .AppImage; sem ele só o AppDir é montado.
#
# Variáveis:
#   QT_PREFIX   instalação do Qt 5   (padrão: ~/Qt5/5.15.2/gcc_64)
#   RUBY_PREFIX instalação do Ruby   (padrão: o prefixo do ruby do PATH)
#   KRB5_LIBDIR bibliotecas krb5 do Qt Network (opcional)
#   APPIMAGE=1   gera o AppImage ao final (precisa de appimagetool)
#   SELFEXTRACT=1 gera um único executável autoextraível (EJM-x86_64.run),
#                 sem depender de appimagetool/FUSE
#
# Uso:
#   APPIMAGE=1 ./scripts/build-appimage.sh
#   SELFEXTRACT=1 ./scripts/build-appimage.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
APPDIR="$ROOT/AppDir"
BUILD_DIR="$ROOT/frontend/build"
VERSION="$(cat "$APPDIR/VERSION" 2>/dev/null || echo "0.0.0")"

QT_PREFIX="${QT_PREFIX:-$HOME/Qt5/5.15.2/gcc_64}"
RUBY_PREFIX="${RUBY_PREFIX:-$(ruby -e 'print RbConfig::CONFIG["prefix"]')}"
KRB5_LIBDIR="${KRB5_LIBDIR:-$HOME/.local/ubuntu-libs/root}"

QTDEST="$APPDIR/usr/lib"
PLUGINDEST="$APPDIR/usr/plugins"

if [ ! -d "$QT_PREFIX/lib" ]; then
  echo "ERRO: Qt 5 não encontrado em $QT_PREFIX (defina QT_PREFIX)." >&2
  exit 1
fi

if [ ! -x "$RUBY_PREFIX/bin/ruby" ]; then
  echo "ERRO: Ruby não encontrado em $RUBY_PREFIX (defina RUBY_PREFIX)." >&2
  exit 1
fi

# ---------------------------------------------------------------------------
# Frontend
# ---------------------------------------------------------------------------
echo "==> Compilando frontend (Qt 5)"
cmake -S "$ROOT/frontend" -B "$BUILD_DIR" \
  -DCMAKE_PREFIX_PATH="$QT_PREFIX" \
  -DCMAKE_BUILD_TYPE=Release
LD_LIBRARY_PATH="$KRB5_LIBDIR:$QT_PREFIX/lib:${LD_LIBRARY_PATH:-}" \
  cmake --build "$BUILD_DIR" -j"$(nproc)"

install -m 0755 "$BUILD_DIR/ejm-frontend" "$APPDIR/ejm-frontend"

# ---------------------------------------------------------------------------
# Serviço Rust (ML, notícias e agregações)
# ---------------------------------------------------------------------------
RUST_BIN="$ROOT/rust-service/target/release/ejm-rust-service"
if command -v cargo >/dev/null 2>&1; then
  echo "==> Compilando serviço Rust"
  ( cd "$ROOT/rust-service" && cargo build --release )
fi
if [ -x "$RUST_BIN" ]; then
  install -m 0755 "$RUST_BIN" "$APPDIR/ejm-rust-service"
else
  echo "AVISO: binário Rust não encontrado em $RUST_BIN; Inteligência e notícias ficarão indisponíveis." >&2
fi

# ---------------------------------------------------------------------------
# Backend
# ---------------------------------------------------------------------------
echo "==> Copiando backend"
mkdir -p "$APPDIR/app"
rsync -a --delete \
  --exclude 'vendor/bundle' \
  --exclude 'tmp' \
  --exclude 'log' \
  --exclude '.bundle' \
  --exclude 'storage' \
  --exclude 'config/master.key' \
  --exclude 'db/*.sqlite3*' \
  "$ROOT/backend/" "$APPDIR/app/"

echo "==> Instalando gems no AppDir (sem development/test)"
(
  cd "$APPDIR/app"
  bundle config set --local path vendor/bundle
  bundle config set --local without 'development test'
  bundle install
  # remove gems de development/test que já estavam no diretório
  bundle clean --force
)

# ---------------------------------------------------------------------------
# Qt 5
# ---------------------------------------------------------------------------
echo "==> Empacotando Qt 5 ($QT_PREFIX)"
mkdir -p "$QTDEST" "$PLUGINDEST"

# Copia recursivamente as dependências que vêm do Qt ou do krb5 local.
# Bibliotecas do sistema (glibc, X11, OpenGL, fontconfig...) ficam de fora:
# são do ambiente gráfico do usuário e variam por distribuição.
copiar_deps() {
  local fila=("$@") atual lib nome
  local processados=" "

  while [ ${#fila[@]} -gt 0 ]; do
    atual="${fila[0]}"
    fila=("${fila[@]:1}")

    case "$processados" in *" $atual "*) continue ;; esac
    processados="$processados$atual "

    while IFS= read -r lib; do
      [ -n "$lib" ] || continue
      case "$lib" in
        "$QT_PREFIX"/lib/*|"$KRB5_LIBDIR"/*)
          nome="$(basename "$lib")"
          if [ ! -e "$QTDEST/$nome" ]; then
            cp -L "$lib" "$QTDEST/$nome"
            echo "    $nome"
          fi
          fila+=("$lib")
          ;;
      esac
    done < <(LD_LIBRARY_PATH="$KRB5_LIBDIR:$QT_PREFIX/lib:${LD_LIBRARY_PATH:-}" \
               ldd "$atual" 2>/dev/null | awk '/=> \//{print $3}')
  done
}

echo "  bibliotecas do frontend:"
copiar_deps "$APPDIR/ejm-frontend"

# Plugins mínimos: xcb (execução normal), offscreen (testes), integração GLX,
# formatos de imagem e ícones SVG.
PLUGINS=(
  platforms/libqxcb.so
  platforms/libqoffscreen.so
  xcbglintegrations/libqxcb-glx-integration.so
  imageformats/libqjpeg.so
  imageformats/libqsvg.so
  imageformats/libqico.so
  iconengines/libqsvgicon.so
)

for plugin in "${PLUGINS[@]}"; do
  origem="$QT_PREFIX/plugins/$plugin"
  [ -f "$origem" ] || continue
  destino="$PLUGINDEST/$(dirname "$plugin")"
  mkdir -p "$destino"
  cp -L "$origem" "$destino/"
  echo "  plugin: $plugin"
  copiar_deps "$destino/$(basename "$plugin")"
done

# ---------------------------------------------------------------------------
# Ruby
# ---------------------------------------------------------------------------
echo "==> Empacotando Ruby"
ruby_relocavel() {
  [ -x "$1" ] && "$1" -rrbconfig -e 'exit(RbConfig::CONFIG["LIBRUBY_RELATIVE"] == "yes" ? 0 : 1)' 2>/dev/null
}

if ruby_relocavel "$RUBY_PREFIX/bin/ruby"; then
  rm -rf "$APPDIR/ruby"
  mkdir -p "$APPDIR/ruby"
  rsync -a \
    --exclude 'share/ri' \
    --exclude 'share/doc' \
    --exclude 'share/man' \
    --exclude 'lib/ruby/gems/*/cache' \
    "$RUBY_PREFIX/" "$APPDIR/ruby/"
elif ruby_relocavel "$APPDIR/ruby/bin/ruby"; then
  echo "  Ruby relocável já presente em $APPDIR/ruby (mantido)"
else
  echo "ERRO: o Ruby precisa ser compilado com --enable-load-relative." >&2
  echo "Compile em $APPDIR/ruby com:" >&2
  echo "  ./configure --prefix=\"$APPDIR/ruby\" --enable-load-relative --enable-shared" >&2
  echo "  make -j\"\$(nproc)\" && make install" >&2
  exit 1
fi

# Dependências do libruby que costumam faltar em outras distribuições
# (libcrypt.so.2 é do libxcrypt do Gentoo; Ubuntu usa libcrypt.so.1).
for lib in libcrypt.so.2 libgmp.so.10; do
  caminho="$(ldconfig -p 2>/dev/null | awk -v l="$lib" '$1 == l {print $NF; exit}' || true)"
  if [ -n "$caminho" ] && [ -f "$caminho" ]; then
    cp -L "$caminho" "$QTDEST/"
  fi
done

# ---------------------------------------------------------------------------
# Launcher e estrutura FHS
# ---------------------------------------------------------------------------
echo "==> Montando estrutura FHS"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" "$APPDIR/usr/share/icons"
cp -f "$APPDIR/ejm.desktop" "$APPDIR/usr/share/applications/ejm.desktop"
cp -f "$APPDIR/ejm.svg" "$APPDIR/usr/share/icons/ejm.svg"
chmod +x "$APPDIR/ejm"
ln -sfn ejm "$APPDIR/AppRun"

TAMANHO="$(du -sh "$APPDIR" | cut -f1)"
echo "AppDir pronto em $APPDIR ($TAMANHO, versão $VERSION)."

# ---------------------------------------------------------------------------
# AppImage
# ---------------------------------------------------------------------------
gerar_autoextraivel() {
  local saida="$ROOT/EJM-x86_64.run"
  local stub
  stub="$(mktemp)"

  cat > "$stub" <<STUB
#!/bin/bash
# EJM $VERSION - executável único autoextraível (AppImage-like, sem FUSE).
# Na primeira execução extrai o runtime para ~/.local/share/ejm e abre o app.
set -euo pipefail

ARQUIVO="\$(readlink -f "\$0")"
BASE="\${EJM_DATA_DIR:-\${XDG_DATA_HOME:-\$HOME/.local/share}/ejm}"
mkdir -p "\$BASE"
BASE="\$(cd "\$BASE" && pwd)"
DEST="\$BASE/runtime-$VERSION"
# Reextrai quando o .run foi regerado (tamanho/mtime mudam), não só na 1ª vez.
STAMP="\$(stat -c '%s-%Y' "\$ARQUIVO" 2>/dev/null || echo 0)"

if [ ! -x "\$DEST/AppRun" ] || [ "\$(cat "\$DEST/.ejm-stamp" 2>/dev/null)" != "\$STAMP" ]; then
  echo "Extraindo EJM $VERSION em \$DEST..." >&2
  TMP="\$BASE/runtime.tmp.\$\$"
  rm -rf "\$TMP"
  mkdir -p "\$TMP"

  INICIO="\$(awk '/^__PAYLOAD__\$/{print NR+1; exit}' "\$ARQUIVO")"
  if ! tail -n +"\$INICIO" "\$ARQUIVO" | tar xz -C "\$TMP"; then
    rm -rf "\$TMP"
    echo "ERRO: falha ao extrair o EJM." >&2
    exit 1
  fi

  printf '%s' "\$STAMP" > "\$TMP/.ejm-stamp"
  rm -rf "\$DEST"
  mv "\$TMP" "\$DEST"
fi

exec "\$DEST/AppRun" "\$@"
exit 0
__PAYLOAD__
STUB

  echo "==> Gerando executável único ($saida)"
  {
    cat "$stub"
    tar cz -C "$APPDIR" .
  } > "$saida"
  chmod +x "$saida"
  rm -f "$stub"

  echo "Executável gerado: $saida ($(du -h "$saida" | cut -f1))"
}

if [ "${APPIMAGE:-0}" = "1" ]; then
  if ! command -v appimagetool >/dev/null 2>&1; then
    echo "ERRO: appimagetool não encontrado no PATH." >&2
    echo "Baixe em https://github.com/AppImage/appimagetool/releases e tente de novo." >&2
    exit 1
  fi

  echo "==> Gerando AppImage"
  ARCH=x86_64 appimagetool "$APPDIR" "$ROOT/EJM-x86_64.AppImage"
  echo "AppImage gerado: $ROOT/EJM-x86_64.AppImage"
else
  echo "Para gerar o AppImage: APPIMAGE=1 $0 (ou SELFEXTRACT=1 para um executável único)"
fi

if [ "${SELFEXTRACT:-0}" = "1" ]; then
  gerar_autoextraivel
fi
