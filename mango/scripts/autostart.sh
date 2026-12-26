#!/usr/bin/env bash
set -u

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
source "$SCRIPT_DIR/wallpaper_common.sh"
CACHE="$HOME/.cache/current_wallpaper"
LIVE_CACHE="$HOME/.cache/animated_wallpaper"
mkdir -p "$HOME/.cache"
ensure_wallpaper_dir >/dev/null 2>&1 || true

if [ -f "$LIVE_CACHE" ]; then
    if ! pgrep -f '^kitty .*bg-wallpaper' >/dev/null 2>&1; then
        case "$(cat "$LIVE_CACHE")" in
            matrix|weathr|tempest) "$SCRIPT_DIR/bg_terminal.sh" "$(cat "$LIVE_CACHE")" >/dev/null 2>&1 ;;
        esac
    fi
    exit 0
fi

pgrep -x foot >/dev/null 2>&1 || foot --server &
pgrep -x mako >/dev/null 2>&1 || mako &
pgrep -x pipewire >/dev/null 2>&1 || pipewire >/dev/null 2>&1 &
if ! pgrep -x wireplumber >/dev/null 2>&1; then
    (sleep 0.5; wireplumber >/dev/null 2>&1) &
fi
if ! pgrep -x pipewire-pulse >/dev/null 2>&1; then
    (sleep 0.5; pipewire-pulse >/dev/null 2>&1) &
fi
if [ -x "$HOME/.local/bin/vitbar" ] || command -v vitbar >/dev/null 2>&1; then
    VITBAR_BIN="$(command -v vitbar 2>/dev/null || true)"
    [ -z "$VITBAR_BIN" ] && VITBAR_BIN="$HOME/.local/bin/vitbar"
    pgrep -x vitbar >/dev/null 2>&1 || "$VITBAR_BIN" &
else
    pgrep -x waybar >/dev/null 2>&1 || waybar &
fi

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
    FIRST_WALL="$(list_wallpapers | head -n 1)"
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
