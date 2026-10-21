#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"
CACHE="$HOME/.cache/current_wallpaper"
THEME="$HOME/.config/rofi/wallpaper.rasi"
MATRIX_OPT="󰆍 Terminal Matrix Animada"

mapfile -t FILES < <(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) -printf '%f\n' | sort)

OPTIONS=("$MATRIX_OPT")
for f in "${FILES[@]}"; do
    OPTIONS+=("󰸉 $f")
done

ROFI_ARGS=(-dmenu -i -p "󰸉 Wallpaper")
[ -f "$THEME" ] && ROFI_ARGS+=(-theme "$THEME")

CHOICE="$(printf '%s\n' "${OPTIONS[@]}" | rofi "${ROFI_ARGS[@]}")"
[ -z "$CHOICE" ] && exit 0

if [ "$CHOICE" = "$MATRIX_OPT" ]; then
    "$HOME/.config/mango/scripts/bg_matrix.sh"
    exit 0
fi

NAME="${CHOICE#󰸉 }"
SELECTED="$WALLPAPER_DIR/$NAME"
[ -f "$SELECTED" ] || exit 1

pkill -f 'kitty.*bg-wallpaper' 2>/dev/null || true
pkill -x swaybg 2>/dev/null || true
sleep 0.15

mkdir -p "$(dirname "$CACHE")"
printf '%s' "$SELECTED" > "$CACHE"
swaybg -i "$SELECTED" -m fill >/dev/null 2>&1 &

notify-send "Fondo actualizado" "$NAME"
