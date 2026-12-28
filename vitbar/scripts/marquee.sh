#!/usr/bin/env sh
# Marquee de música para playerctl (uso opcional/standalone).
# Imprime una línea cada ~0.5 s con "Artista - Título" desplazándose.
# Vacío cuando no hay reproducción.  Uso: marquee.sh [ancho] [paso]
set -u

WIDTH="${1:-${MARQUEE_WIDTH:-22}}"
STEP="${2:-${MARQUEE_STEP:-1}}"
SLEEP="${MARQUEE_SLEEP:-0.5}"
SEP="   •   "
OFFSET=0
LAST=""

while :; do
    status=$(playerctl status 2>/dev/null || true)
    if [ -z "$status" ]; then
        printf '\n'
        LAST=""
        OFFSET=0
        sleep "$SLEEP"
        continue
    fi

    text=$(playerctl metadata --format '{{artist}} - {{title}}' 2>/dev/null || true)
    if [ "$text" = " - " ] || [ -z "$text" ]; then
        text=$(playerctl metadata --format '{{title}}{{artist}}' 2>/dev/null || true)
    fi
    text=$(printf '%s' "$text" | sed 's/[[:space:]]\+/ /g; s/^ //; s/ $//')

    if [ -z "$text" ]; then
        printf '\n'
        LAST=""
        OFFSET=0
        sleep "$SLEEP"
        continue
    fi

    if [ "$text" != "$LAST" ]; then
        LAST="$text"
        OFFSET=0
    fi

    if [ "${#text}" -le "$WIDTH" ]; then
        printf '%s\n' "$text"
    else
        loop="${text}${SEP}${text}${SEP}"
        len=${#loop}
        out=$(printf '%s' "$loop" | cut -c "$((OFFSET + 1))-$((OFFSET + WIDTH))")
        printf '%s\n' "$out"
        OFFSET=$(( (OFFSET + STEP) % len ))
    fi
    sleep "$SLEEP"
done
