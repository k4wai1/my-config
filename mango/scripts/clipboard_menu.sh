#!/bin/sh
set -eu

if ! command -v cliphist >/dev/null 2>&1; then
    notify-send "Portapapeles" "Falta cliphist (sudo xbps-install -Sy cliphist)" 2>/dev/null || true
    exit 1
fi
if ! command -v wl-copy >/dev/null 2>&1; then
    notify-send "Portapapeles" "Falta wl-copy (wl-clipboard)" 2>/dev/null || true
    exit 1
fi

if command -v fuzzel >/dev/null 2>&1; then
    cliphist list | fuzzel --dmenu --prompt='Portapapeles > ' | cliphist decode | wl-copy
else
    cliphist list | rofi -dmenu -i -p 'Portapapeles' | cliphist decode | wl-copy
fi
