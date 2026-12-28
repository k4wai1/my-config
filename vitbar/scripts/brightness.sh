#!/usr/bin/env sh
# Control de brillo: up | down | get
# Usa brightnessctl y cae a escritura directa en /sys/class/backlight.
set -u

STEP="${BACKLIGHT_STEP:-5}"
action="${1:-get}"

sysfs_dir() {
    for d in /sys/class/backlight/*; do
        [ -d "$d" ] || continue
        [ -r "$d/max_brightness" ] && [ -w "$d/brightness" ] && { printf '%s\n' "$d"; return 0; }
    done
    return 1
}

case "$action" in
up)
    if command -v brightnessctl >/dev/null 2>&1; then
        brightnessctl set "${STEP}%+" >/dev/null 2>&1
    else
        d=$(sysfs_dir) || exit 0
        max=$(cat "$d/max_brightness")
        cur=$(cat "$d/brightness")
        inc=$(( max * STEP / 100 ))
        [ "$inc" -lt 1 ] && inc=1
        nxt=$(( cur + inc ))
        [ "$nxt" -gt "$max" ] && nxt=$max
        printf '%s\n' "$nxt" > "$d/brightness"
    fi
    ;;
down)
    if command -v brightnessctl >/dev/null 2>&1; then
        brightnessctl set "${STEP}%-" >/dev/null 2>&1
    else
        d=$(sysfs_dir) || exit 0
        max=$(cat "$d/max_brightness")
        cur=$(cat "$d/brightness")
        dec=$(( max * STEP / 100 ))
        [ "$dec" -lt 1 ] && dec=1
        nxt=$(( cur - dec ))
        [ "$nxt" -lt 1 ] && nxt=1
        printf '%s\n' "$nxt" > "$d/brightness"
    fi
    ;;
get)
    if command -v brightnessctl >/dev/null 2>&1; then
        brightnessctl -m 2>/dev/null | awk -F',' '{gsub(/%/,"",$4); print $4; exit}'
    else
        for d in /sys/class/backlight/*; do
            [ -r "$d/max_brightness" ] || continue
            max=$(cat "$d/max_brightness")
            cur=$(cat "$d/brightness")
            [ "$max" -gt 0 ] && printf '%d\n' "$(( cur * 100 / max ))"
            break
        done
    fi
    ;;
*)
    printf 'uso: %s {up|down|get}\n' "$0" >&2
    exit 2
    ;;
esac
