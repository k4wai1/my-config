#!/usr/bin/env bash
set -u

CACHE="$HOME/.cache/current_wallpaper"
LIVE_CACHE="$HOME/.cache/animated_wallpaper"
SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
source "$SCRIPT_DIR/wallpaper_common.sh"

PANEL_PATTERN='^kitty .*bg-wallpaper'
MODE="${1:-matrix}"

active_mode() {
    pgrep -f "$PANEL_PATTERN" >/dev/null 2>&1 || return 1
    [ -f "$LIVE_CACHE" ] && cat "$LIVE_CACHE"
}

restore_wallpaper() {
    local cached resolved first
    if [ -f "$CACHE" ] && [ -f "$(cat "$CACHE")" ]; then
        cached="$(cat "$CACHE")"
        resolved="$(resolve_wallpaper "$cached")" || resolved=""
        if [ -n "$resolved" ]; then
            [ "$resolved" != "$cached" ] && printf '%s' "$resolved" > "$CACHE"
            swaybg -i "$resolved" -m fill >/dev/null 2>&1 &
            return 0
        fi
    fi
    first="$(list_wallpapers | head -n 1)"
    if [ -n "$first" ]; then
        resolved="$(resolve_wallpaper "$first")" || resolved=""
        [ -n "$resolved" ] && swaybg -i "$resolved" -m fill >/dev/null 2>&1 &
    fi
    return 0
}

stop_panel() {
    pkill -f "$PANEL_PATTERN" 2>/dev/null || true
    sleep 0.2
    rm -f "$LIVE_CACHE"
}

case "$MODE" in
    matrix)
        LABEL="Matrix Animada"
        REQUIRE=(cmatrix)
        CMD=(cmatrix -b -u 7 -C magenta)
        ;;
    weathr)
        LABEL="Clima Animado (weathr)"
        REQUIRE=(weathr)
        CMD=(weathr --hide-hud --metric)
        ;;
    tempest)
        LABEL="Tormenta Animada (tempest)"
        REQUIRE=(tempest)
        CMD=(tempest -F 60 -d 0.7 -f 10)
        ;;
    *)
        notify-send "Fondo animado desconocido" "$MODE"
        exit 1
        ;;
esac

CURRENT="$(active_mode || true)"
if [ "$CURRENT" = "$MODE" ]; then
    stop_panel
    pgrep -x swaybg >/dev/null 2>&1 || restore_wallpaper
    exit 0
fi

for dep in kitty "${REQUIRE[@]}"; do
    if ! command -v "$dep" >/dev/null 2>&1; then
        notify-send "$LABEL no disponible" "Instala $dep para usar este fondo"
        pgrep -x swaybg >/dev/null 2>&1 || restore_wallpaper
        exit 1
    fi
done

if [ -n "$CURRENT" ]; then
    stop_panel
else
    pkill -x swaybg 2>/dev/null || true
    sleep 0.15
fi

printf '%s' "$MODE" > "$LIVE_CACHE"
kitty +kitten panel --edge=background --class="bg-wallpaper" \
    -o background_opacity=1.0 -o background=#1e1e2e -o font_size=10 \
    "${CMD[@]}" >/dev/null 2>&1 &
notify-send "Fondo animado" "$LABEL"
