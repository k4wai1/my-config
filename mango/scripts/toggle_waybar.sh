#!/usr/bin/env bash
if pgrep -x vitbar >/dev/null 2>&1; then
    pkill -SIGUSR1 -x vitbar
elif pgrep -x waybar >/dev/null 2>&1; then
    pkill -SIGUSR1 -x waybar
elif [ -x "$HOME/.local/bin/vitbar" ] || command -v vitbar >/dev/null 2>&1; then
    VITBAR_BIN="$(command -v vitbar 2>/dev/null || true)"
    [ -z "$VITBAR_BIN" ] && VITBAR_BIN="$HOME/.local/bin/vitbar"
    "$VITBAR_BIN" &
else
    waybar &
fi
