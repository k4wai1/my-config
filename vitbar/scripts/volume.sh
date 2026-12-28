#!/usr/bin/env sh
# Control de volumen: up | down | toggle | mute | get
# Usa amixer -M como primer método y cae a pactl/wpctl si hace falta.
set -u

STEP="${VOLUME_STEP:-5}"
action="${1:-get}"

amixer_pct() {
    amixer -M sget Master 2>/dev/null | awk -F'[][]' '/%/ {print $2; exit}'
}

pactl_ok() { command -v pactl >/dev/null 2>&1 && pactl get-sink-volume @DEFAULT_SINK@ >/dev/null 2>&1; }
wpctl_ok() { command -v wpctl >/dev/null 2>&1 && wpctl get-volume @DEFAULT_AUDIO_SINK@ >/dev/null 2>&1; }

case "$action" in
up)
    if command -v amixer >/dev/null 2>&1 && amixer -M sget Master >/dev/null 2>&1; then
        amixer -M -q set Master "${STEP}%+"
    elif pactl_ok; then
        pactl set-sink-volume @DEFAULT_SINK@ "+${STEP}%"
    elif wpctl_ok; then
        wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ "${STEP}%+"
    fi
    ;;
down)
    if command -v amixer >/dev/null 2>&1 && amixer -M sget Master >/dev/null 2>&1; then
        amixer -M -q set Master "${STEP}%-"
    elif pactl_ok; then
        pactl set-sink-volume @DEFAULT_SINK@ "-${STEP}%"
    elif wpctl_ok; then
        wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ "${STEP}%-"
    fi
    ;;
mute|toggle)
    if command -v amixer >/dev/null 2>&1 && amixer -M sget Master >/dev/null 2>&1; then
        amixer -M -q set Master toggle
    elif pactl_ok; then
        pactl set-sink-mute @DEFAULT_SINK@ toggle
    elif wpctl_ok; then
        wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle
    fi
    ;;
get)
    if command -v amixer >/dev/null 2>&1 && amixer -M sget Master >/dev/null 2>&1; then
        v=$(amixer_pct)
        printf '%s\n' "${v:-0}"
    elif pactl_ok; then
        pactl get-sink-volume @DEFAULT_SINK@ | awk -F'[][]' '/%/ {print $2; exit}'
    elif wpctl_ok; then
        wpctl get-volume @DEFAULT_AUDIO_SINK@ | awk '{printf "%.0f\n", $2 * 100}'
    else
        printf '0\n'
    fi
    ;;
sync)
    if pactl_ok; then systemctl --user try-restart wireplumber >/dev/null 2>&1 || true; fi
    ;;
*)
    printf 'uso: %s {up|down|toggle|get}\n' "$0" >&2
    exit 2
    ;;
esac
