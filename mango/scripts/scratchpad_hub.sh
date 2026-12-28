#!/usr/bin/env bash
set -u

OPCIONES=(
    "󰻠 Monitor del Sistema (btop)"
    "󰝚 Visualizador de Audio (cava)"
    "󰉋 Gestor de Archivos Rápido"
    "󰂚 Limpiar Notificaciones"
)

if command -v fuzzel >/dev/null 2>&1; then
    ELECCION="$(printf '%s\n' "${OPCIONES[@]}" | fuzzel --dmenu --prompt='Panel Rápido > ')"
else
    ELECCION="$(printf '%s\n' "${OPCIONES[@]}" | rofi -dmenu -i -p "🎛️ Panel Rápido")"
fi
[ -z "$ELECCION" ] && exit 0

case "$ELECCION" in
    "󰻠 Monitor del Sistema (btop)")
        footclient -e btop
        ;;
    "󰝚 Visualizador de Audio (cava)")
        footclient -e cava
        ;;
    "󰉋 Gestor de Archivos Rápido")
        luciole
        ;;
    "󰂚 Limpiar Notificaciones")
        makoctl dismiss -a
        ;;
esac
