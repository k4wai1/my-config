#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
source "$SCRIPT_DIR/wallpaper_common.sh"
CACHE="$HOME/.cache/current_wallpaper"
THEME="$HOME/.config/rofi/wallpaper.rasi"
MATRIX_OPT="Matrix Animada"

mapfile -t FILES < <(list_wallpapers)
declare -A WALLPAPER_PATHS=()
for full in "${FILES[@]}"; do
    WALLPAPER_PATHS["$(basename "$full")"]="$full"
done

ROFI_ARGS=(-dmenu -i -show-icons -p "󰸉 Wallpaper")
[ -f "$THEME" ] && ROFI_ARGS+=(-theme "$THEME")

ANIMATED=(
    "$MATRIX_OPT|utilities-terminal|$SCRIPT_DIR/bg_matrix.sh"
    "Clima Animado (weathr)|weather-clear|$SCRIPT_DIR/bg_weathr.sh"
    "Tormenta Animada (tempest)|weather-storm|$SCRIPT_DIR/bg_tempest.sh"
)

CHOICE="$(
    {
        for entry in "${ANIMATED[@]}"; do
            IFS='|' read -r label icon _script <<< "$entry"
            printf '%s\0icon\x1f%s\n' "$label" "$icon"
        done
        for full in "${FILES[@]}"; do
            name="$(basename "$full")"
            preview="$(resolve_wallpaper "$full")" || preview="$full"
            printf '%s\0icon\x1f%s\n' "$name" "$preview"
        done
    } | rofi "${ROFI_ARGS[@]}"
)"
[ -z "$CHOICE" ] && exit 0

for entry in "${ANIMATED[@]}"; do
    IFS='|' read -r label _icon script <<< "$entry"
    if [ "$CHOICE" = "$label" ]; then
        "$script"
        exit 0
    fi
done

NAME="$CHOICE"
SELECTED="${WALLPAPER_PATHS[$NAME]:-}"
[ -n "$SELECTED" ] && [ -f "$SELECTED" ] || exit 1

WALL="$(resolve_wallpaper "$SELECTED")" || WALL=""
if [ -z "$WALL" ]; then
    notify-send "Fondo no válido" "No se pudo preparar $NAME"
    exit 1
fi

pkill -f '^kitty .*bg-wallpaper' 2>/dev/null || true
pkill -x swaybg 2>/dev/null || true
rm -f "$HOME/.cache/animated_wallpaper"
sleep 0.15

mkdir -p "$(dirname "$CACHE")"
printf '%s' "$WALL" > "$CACHE"
swaybg -i "$WALL" -m fill >/dev/null 2>&1 &

notify-send "Fondo actualizado" "$NAME"
