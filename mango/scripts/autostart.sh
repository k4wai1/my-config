#!/usr/bin/env bash
set -u
unset NO_COLOR

export XCURSOR_THEME=Layan-cursors
export XCURSOR_SIZE=24
export QT_QPA_PLATFORMTHEME="${QT_QPA_PLATFORMTHEME:-qt5ct}"

LOGIN_SHELL="$(getent passwd "$(id -un)" | cut -d: -f7)"
[ -x "$LOGIN_SHELL" ] && export SHELL="$LOGIN_SHELL"
export PATH="$HOME/.local/bin:$PATH"

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"

pgrep -x foot >/dev/null 2>&1 || foot --server &
if ! pgrep -f "mako_watchdog.sh" >/dev/null 2>&1; then
    "$SCRIPT_DIR/mako_watchdog.sh" >/dev/null 2>&1 &
fi
pgrep -x pipewire >/dev/null 2>&1 || pipewire >/dev/null 2>&1 &
if ! pgrep -x wireplumber >/dev/null 2>&1; then
    (sleep 0.5; wireplumber >/dev/null 2>&1) &
fi
if ! pgrep -x pipewire-pulse >/dev/null 2>&1; then
    (sleep 0.5; pipewire-pulse >/dev/null 2>&1) &
fi
pkill -x vitbar 2>/dev/null || true
pkill -x waybar 2>/dev/null || true
if [ -x "$HOME/.local/bin/vitbar" ] || command -v vitbar >/dev/null 2>&1; then
    VITBAR_BIN="$(command -v vitbar 2>/dev/null || true)"
    [ -z "$VITBAR_BIN" ] && VITBAR_BIN="$HOME/.local/bin/vitbar"
    pgrep -x vitbar >/dev/null 2>&1 || "$VITBAR_BIN" &
else
    pgrep -x waybar >/dev/null 2>&1 || waybar &
fi

if command -v cliphist >/dev/null 2>&1; then
    pgrep -f '^wl-paste --type text --watch cliphist store' >/dev/null 2>&1 || \
        wl-paste --type text --watch cliphist store >/dev/null 2>&1 &
    pgrep -f '^wl-paste --type image --watch cliphist store' >/dev/null 2>&1 || \
        wl-paste --type image --watch cliphist store >/dev/null 2>&1 &
fi

if [ -x "$HOME/.local/bin/mtp_automount" ]; then
    pgrep -x mtp_automount >/dev/null 2>&1 || \
        "$HOME/.local/bin/mtp_automount" >>"${XDG_CACHE_HOME:-$HOME/.cache}/mtp_automount.log" 2>&1 &
fi

"$SCRIPT_DIR/wallpaperctl" restore >/dev/null 2>&1 &
