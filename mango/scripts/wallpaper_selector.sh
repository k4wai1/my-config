#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"
source "$SCRIPT_DIR/wallpaper_common.sh"
CACHE="$HOME/.cache/current_wallpaper"
THEME="$HOME/.config/rofi/wallpaper.rasi"
MATRIX_OPT="Matrix Animada"

mapfile -t FILES < <(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) -printf '%f\n' | sort)

ROFI_ARGS=(-dmenu -i -show-icons -p "󰸉 Wallpaper")
[ -f "$THEME" ] && ROFI_ARGS+=(-theme "$THEME")

CHOICE="$(
    {
        printf '%s\0icon\x1f%s\n' "$MATRIX_OPT" "utilities-terminal"
        for f in "${FILES[@]}"; do
            full="$WALLPAPER_DIR/$f"
            preview="$(resolve_wallpaper "$full")" || preview="$full"
            printf '%s\0icon\x1f%s\n' "$f" "$preview"
        done
    } | rofi "${ROFI_ARGS[@]}"
)"
[ -z "$CHOICE" ] && exit 0

if [ "$CHOICE" = "$MATRIX_OPT" ]; then
    "$HOME/.config/mango/scripts/bg_matrix.sh"
    exit 0
fi

NAME="$CHOICE"
SELECTED="$WALLPAPER_DIR/$NAME"
[ -f "$SELECTED" ] || exit 1

WALL="$(resolve_wallpaper "$SELECTED")" || WALL=""
if [ -z "$WALL" ]; then
    notify-send "Fondo no válido" "No se pudo preparar $NAME"
    exit 1
fi

pkill -f 'kitty.*bg-wallpaper' 2>/dev/null || true
pkill -x swaybg 2>/dev/null || true
sleep 0.15

mkdir -p "$(dirname "$CACHE")"
printf '%s' "$WALL" > "$CACHE"
swaybg -i "$WALL" -m fill >/dev/null 2>&1 &

notify-send "Fondo actualizado" "$NAME"
