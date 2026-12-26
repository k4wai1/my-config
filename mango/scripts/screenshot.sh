#!/usr/bin/env bash
set -uo pipefail

mode="${1:-region}"

case "$mode" in
    full)
        geom=""
        ;;
    window)
        geom=$(mmsg get focusing-client | jq -r '"\(.x),\(.y) \(.width)x\(.height)"')
        if [ -z "$geom" ] || [ "$geom" = "null,null nullxnull" ]; then
            notify-send "Captura" "No hay ventana enfocada"
            exit 1
        fi
        ;;
    *)
        geom=$(slurp) || exit 0
        ;;
esac

if [ -n "$geom" ]; then
    grim -g "$geom" - | wl-copy --type image/png
else
    grim - | wl-copy --type image/png
fi || { notify-send "Captura" "Falló la captura"; exit 1; }

notify-send "󰄀 Captura copiada" "Lista en el portapapeles (Ctrl+V)"
