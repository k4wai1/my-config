#!/bin/sh
set -eu

FF=/usr/bin/fastfetch
LOGO="${HOME}/.config/fastfetch/logo.jpg"

case "${TERM:-}" in
    foot*|*-sixel|mlterm|yaft|contour|mintty*)
        PROTO=sixel ;;
    kitty*|xterm-kitty)
        PROTO=kitty ;;
    wezterm*)
        PROTO=kitty ;;
    *)
        PROTO= ;;
esac

[ -n "${KITTY_WINDOW_ID:-}" ] && PROTO=kitty
[ -n "${WEZTERM_EXECUTABLE:-}" ] && PROTO=kitty
[ -n "${ITERM_SESSION_ID:-}" ] && PROTO=iterm

if [ -n "$PROTO" ] && [ -f "$LOGO" ]; then
    exec "$FF" --logo-type "$PROTO" --logo "$LOGO" --logo-width 28 "$@"
fi

exec "$FF" --logo linux "$@"
