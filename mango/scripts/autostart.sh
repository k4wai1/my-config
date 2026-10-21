#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
REPO_ROOT="$(dirname "$(dirname "$SCRIPT_DIR")")"
WALLPAPER_DIR="$REPO_ROOT/wallpapers"
source "$SCRIPT_DIR/wallpaper_common.sh"
CACHE="$HOME/.cache/current_wallpaper"
mkdir -p "$HOME/.cache"

pgrep -x foot >/dev/null 2>&1 || foot --server &
pgrep -x mako >/dev/null 2>&1 || mako &
pgrep -x waybar >/dev/null 2>&1 || waybar &

if pgrep -x swaybg >/dev/null 2>&1; then
    exit 0
fi

WALL=""
if [ -f "$CACHE" ] && [ -f "$(cat "$CACHE")" ]; then
    CACHED="$(cat "$CACHE")"
    WALL="$(resolve_wallpaper "$CACHED")" || WALL=""
    if [ -n "$WALL" ] && [ "$WALL" != "$CACHED" ]; then
        printf '%s' "$WALL" > "$CACHE"
    fi
fi

if [ -z "$WALL" ]; then
    FIRST_WALL="$(find "$WALLPAPER_DIR" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) | sort | head -n 1)"
    if [ -n "$FIRST_WALL" ]; then
        WALL="$(resolve_wallpaper "$FIRST_WALL")" || WALL=""
        if [ -n "$WALL" ]; then
            mkdir -p "$(dirname "$CACHE")"
            printf '%s' "$WALL" > "$CACHE"
        fi
    fi
fi

if [ -n "$WALL" ]; then
    swaybg -i "$WALL" -m fill &
fi
