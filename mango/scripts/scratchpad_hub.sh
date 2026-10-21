#!/usr/bin/env bash
set -u

OPCIONES=(
    "󰻠 Monitor del Sistema (btop)"
    "󰝚 Visualizador de Audio (cava)"
    "󰉋 Gestor de Archivos Rápido"
    "󰂚 Limpiar Notificaciones"
)

ELECCION="$(printf '%s\n' "${OPCIONES[@]}" | rofi -dmenu -i -p "🎛️ Panel Rápido")"
[ -z "$ELECCION" ] && exit 0

case "$ELECCION" in
    "󰻠 Monitor del Sistema (btop)")
        footclient -e btop
        ;;
    "󰝚 Visualizador de Audio (cava)")
        footclient -e cava
        ;;
    "󰉋 Gestor de Archivos Rápido")
        pcmanfm-qt
        ;;
    "󰂚 Limpiar Notificaciones")
        makoctl dismiss -a
        ;;
esac
