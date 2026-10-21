#!/usr/bin/env bash
set -u

CACHE="$HOME/.cache/current_wallpaper"
SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"
source "$SCRIPT_DIR/wallpaper_common.sh"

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
    first="$(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) | sort | head -n 1)"
    if [ -n "$first" ]; then
        resolved="$(resolve_wallpaper "$first")" || resolved=""
        [ -n "$resolved" ] && swaybg -i "$resolved" -m fill >/dev/null 2>&1 &
    fi
    return 0
}

if pgrep -f 'kitty.*bg-wallpaper' >/dev/null 2>&1; then
    pkill -f 'kitty.*bg-wallpaper' 2>/dev/null || true
    sleep 0.2
    pgrep -x swaybg >/dev/null 2>&1 || restore_wallpaper
else
    pkill -x swaybg 2>/dev/null || true
    sleep 0.15
    kitty --class="bg-wallpaper" +kitten panel --edge=background -o background_opacity=1.0 -o background=#1e1e2e -o font_size=10 sh -c "cmatrix -b -u 7 -C magenta" &
fi
