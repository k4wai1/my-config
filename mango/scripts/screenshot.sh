#!/usr/bin/env bash
grim -g "$(slurp)" - | wl-copy && notify-send "󰄀 Captura copiada" "Lista en el portapapeles (Ctrl+V)"
