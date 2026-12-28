#!/bin/sh
set -eu

if [ -n "${DOTFILES_DIR:-}" ]; then
    REPO="$DOTFILES_DIR"
else
    SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)"
    REPO="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd -P)"
fi
if [ ! -d "$REPO/themes" ] && [ -d "$HOME/my-config/themes" ]; then
    REPO="$HOME/my-config"
fi

LIST="$(for f in "$REPO"/themes/*.sh; do
    [ -f "$f" ] || continue
    name="$(basename "$f" .sh)"
    [ "$name" = "active" ] && continue
    printf '%s\n' "$name"
done | sort)"
[ -n "$LIST" ] || exit 0

if command -v fuzzel >/dev/null 2>&1; then
    CHOICE="$(printf '%s\n' "$LIST" | fuzzel --dmenu --prompt='Tema > ')" || exit 0
else
    CHOICE="$(printf '%s\n' "$LIST" | rofi -dmenu -i -p 'Tema')" || exit 0
fi
[ -n "$CHOICE" ] || exit 0

exec "$REPO/mango/scripts/theme_apply.sh" "$CHOICE"
