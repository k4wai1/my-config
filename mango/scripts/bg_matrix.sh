#!/usr/bin/env bash
set -u

CACHE="$HOME/.cache/current_wallpaper"
SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"

restore_wallpaper() {
    if [ -f "$CACHE" ] && [ -f "$(cat "$CACHE")" ]; then
        swaybg -i "$(cat "$CACHE")" -m fill >/dev/null 2>&1 &
    else
        local first
        first="$(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' \) | sort | head -n 1)"
        [ -n "$first" ] && swaybg -i "$first" -m fill >/dev/null 2>&1 &
    fi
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
