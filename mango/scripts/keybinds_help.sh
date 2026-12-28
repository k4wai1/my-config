#!/bin/sh
set -eu

CONF="$HOME/.config/mango/config.conf"
[ -f "$CONF" ] || CONF="$HOME/.config/mango/config.base.conf"
[ -f "$CONF" ] || exit 1

ITEMS="$(awk '
function trim(s) {
    sub(/^[ \t]+/, "", s)
    sub(/[ \t]+$/, "", s)
    return s
}
function fmtkey(mod, key) {
    if (key == "space") key = "Space"
    if (mod == "NONE") return key
    return mod "+" key
}
/^# @cat:[^|]+\|/ {
    line = $0
    sub(/^# @cat:/, "", line)
    pos = index(line, "|")
    cat = trim(substr(line, 1, pos - 1))
    desc = trim(substr(line, pos + 1))
    next
}
/^bind=/ {
    rest = substr($0, 6)
    n = split(rest, parts, ",")
    label = fmtkey(parts[1], parts[2])
    if (cat == "") {
        c = "Otros"
        d = parts[3]
    } else {
        c = cat
        d = desc
    }
    printf "%s | %s | %s\n", c, label, d
    cat = ""
    desc = ""
}
' "$CONF")"
[ -n "$ITEMS" ] || exit 0

if command -v fuzzel >/dev/null 2>&1; then
    printf '%s\n' "$ITEMS" | fuzzel --dmenu --prompt='Atajos > ' >/dev/null || exit 0
else
    printf '%s\n' "$ITEMS" | rofi -dmenu -i -p 'Atajos' >/dev/null || exit 0
fi
