#!/usr/bin/env bash
set -uo pipefail

RUNTIME="${XDG_RUNTIME_DIR:-/tmp}"
PID_FILE="$RUNTIME/mango-screen-record.pid"
OUT_FILE="$RUNTIME/mango-screen-record.out"
BACKEND_FILE="$RUNTIME/mango-screen-record.backend"
OUT_DIR="$HOME/Videos/grabaciones"
FPS="${RECORD_FPS:-30}"
SLEEP="${RECORD_SLEEP:-0.025}"
JPEG_Q="${RECORD_JPEG_QUALITY:-80}"
CODEC="${RECORD_CODEC:-libx264}"

notify() {
    command -v notify-send >/dev/null 2>&1 || return 0
    notify-send "$@" 2>/dev/null || true
}

stop() {
    local pid backend out i
    pid="$(cat "$PID_FILE" 2>/dev/null || true)"
    backend="$(cat "$BACKEND_FILE" 2>/dev/null || true)"
    out="$(cat "$OUT_FILE" 2>/dev/null || echo "$OUT_DIR")"
    rm -f "$PID_FILE" "$OUT_FILE" "$BACKEND_FILE"
    if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
        if [ "$backend" = "wfr" ]; then
            kill -INT "$pid" 2>/dev/null || true
        fi
        for i in $(seq 1 30); do
            kill -0 "$pid" 2>/dev/null || break
            sleep 0.1
        done
        kill -TERM -- "-$pid" 2>/dev/null || kill -TERM "$pid" 2>/dev/null || true
        notify "󰄀 Grabación detenida" "Guardada en $out"
    fi
}

if [ "${1:-}" = "--run-grim" ]; then
    OUT="$2"
    echo "$$" > "$PID_FILE"
    trap 'rm -f "$PID_FILE" "$OUT_FILE" "$BACKEND_FILE"' EXIT INT TERM
    while [ -f "$PID_FILE" ]; do
        grim -t jpeg -q "$JPEG_Q" - || break
        sleep "$SLEEP"
    done | ffmpeg -hide_banner -loglevel error -y \
        -f image2pipe -vcodec mjpeg -framerate "$FPS" -i - \
        -c:v "$CODEC" -preset ultrafast -crf 28 -threads 2 -pix_fmt yuv420p \
        -movflags +faststart "$OUT"
    rc=$?
    if [ "$rc" -eq 0 ] && [ -s "$OUT" ]; then
        notify "󰄀 Grabación guardada" "$OUT"
    else
        rm -f "$OUT"
        notify "Grabación" "Falló la grabación"
    fi
    exit "$rc"
fi

if [ "${1:-}" = "--stop" ] || [ -f "$PID_FILE" ]; then
    stop
    exit 0
fi

mkdir -p "$OUT_DIR"
OUT="$OUT_DIR/$(date +%Y%m%d-%H%M%S).mp4"

if command -v wf-recorder >/dev/null 2>&1; then
    setsid wf-recorder -r "$FPS" \
        -c "$CODEC" -p preset=ultrafast -p crf=28 -p threads=2 \
        -f "$OUT" </dev/null >/dev/null 2>&1 &
    echo $! > "$PID_FILE"
    echo "wfr" > "$BACKEND_FILE"
    echo "$OUT" > "$OUT_FILE"
    notify "󰄀 Grabando pantalla completa" "wlr-screencopy · SUPER+Print para detener"
    exit 0
fi

for dep in grim ffmpeg; do
    command -v "$dep" >/dev/null 2>&1 || { notify "Grabación" "Falta $dep"; exit 1; }
done

GRIM_FPS="${RECORD_FPS:-15}"
RECORD_FPS="$GRIM_FPS" setsid "$0" --run-grim "$OUT" </dev/null >/dev/null 2>&1 &
echo "grim" > "$BACKEND_FILE"
echo "$OUT" > "$OUT_FILE"
notify "󰄀 Grabando pantalla completa" "grim+ffmpeg (${GRIM_FPS} fps) · SUPER+Print para detener"
