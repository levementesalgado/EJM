#!/bin/bash
# Monta o AppDir a partir do código-fonte e (se possível) gera o AppImage.
#
# Requisitos:
#   - cmake, g++, Qt 5.15 (Widgets, Charts, Network) — use CMAKE_PREFIX_PATH
#     para apontar para uma instalação fora do padrão.
#   - ruby + bundle (as gems são instaladas em AppDir/app/vendor/bundle).
#   - appimagetool no PATH para gerar o .AppImage (opcional).
#
# Uso:
#   ./scripts/build-appimage.sh            # só monta o AppDir
#   APPIMAGE=1 ./scripts/build-appimage.sh # monta e gera o AppImage
set -euo pipefail

ROOT="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
APPDIR="$ROOT/AppDir"
BUILD_DIR="$ROOT/frontend/build"
VERSION="$(cat "$APPDIR/VERSION" 2>/dev/null || echo "0.0.0")"

echo "==> Compilando frontend (Qt 5)"
cmake -S "$ROOT/frontend" -B "$BUILD_DIR" \
  ${CMAKE_PREFIX_PATH:+-DCMAKE_PREFIX_PATH="$CMAKE_PREFIX_PATH"} \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "==> Copiando binário do frontend"
install -m 0755 "$BUILD_DIR/ejm-frontend" "$APPDIR/ejm-frontend"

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

echo "==> Instalando gems no AppDir (sem grupos de desenvolvimento/teste)"
(
  cd "$APPDIR/app"
  bundle config set --local path vendor/bundle
  bundle config set --local without 'development test'
  bundle install
)

echo "==> Montando estrutura FHS"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" "$APPDIR/usr/share/icons"
cp -f "$APPDIR/ejm.desktop" "$APPDIR/usr/share/applications/ejm.desktop"
cp -f "$APPDIR/ejm.svg" "$APPDIR/usr/share/icons/ejm.svg"
ln -sfn ejm "$APPDIR/AppRun"

if [ "${APPIMAGE:-0}" = "1" ]; then
  command -v appimagetool >/dev/null 2>&1 \
    || { echo "ERRO: appimagetool não encontrado no PATH." >&2; exit 1; }

  echo "==> Gerando AppImage"
  ARCH=x86_64 appimagetool "$APPDIR" "$ROOT/EJM-x86_64.AppImage"
else
  echo "AppDir pronto em $APPDIR (versão $VERSION)."
  echo "Para gerar o AppImage: APPIMAGE=1 $0"
  command -v linuxdeployqt >/dev/null 2>&1 || \
    echo "Aviso: linuxdeployqt não encontrado — o AppImage dependerá do Qt 5 do sistema." >&2
fi
