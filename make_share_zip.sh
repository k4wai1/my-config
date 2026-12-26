#!/usr/bin/env bash
set -euo pipefail

REPO_DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
OUT="${1:-$REPO_DIR/dotfiles_texto.zip}"

cd "$REPO_DIR"
rm -f "$OUT"

zip -0 -r "$OUT" \
    install.sh \
    make_share_zip.sh \
    mango \
    waybar \
    vitbar \
    rofi \
    mako \
    foot \
    btop \
    cava \
    startpage \
    wallpapers/svg \
    -x 'vitbar/build/*' 'vitbar/vitbar'

echo "ZIP sin compresión creado: $OUT"
