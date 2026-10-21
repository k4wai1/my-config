#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"
CACHE="$HOME/.cache/current_wallpaper"
mkdir -p "$HOME/.cache"

pgrep -x foot >/dev/null 2>&1 || foot --server &
pgrep -x mako >/dev/null 2>&1 || mako &
pgrep -x waybar >/dev/null 2>&1 || waybar &

if pgrep -x swaybg >/dev/null 2>&1; then
    exit 0
fi

if [ -f "$CACHE" ] && [ -f "$(cat "$CACHE")" ]; then
    swaybg -i "$(cat "$CACHE")" -m fill &
else
    FIRST_WALL="$(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' \) | sort | head -n 1)"
    if [ -n "$FIRST_WALL" ]; then
        mkdir -p "$(dirname "$CACHE")"
        printf '%s' "$FIRST_WALL" > "$CACHE"
        swaybg -i "$FIRST_WALL" -m fill &
    fi
fi
