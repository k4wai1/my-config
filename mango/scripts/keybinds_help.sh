#!/bin/sh
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)"
REPO="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd -P)"

if [ ! -t 0 ] && [ "${1:-}" != "--inside" ]; then
    if command -v footclient >/dev/null 2>&1; then
        exec footclient -N --app-id=keybinds-help --title=keybinds-help "$0" --inside
    elif command -v foot >/dev/null 2>&1; then
        exec foot --app-id=keybinds-help --title=keybinds-help "$0" --inside
    fi
    exit 1
fi

CONF="$HOME/.config/mango/config.conf"
[ -f "$CONF" ] || CONF="$REPO/mango/config.base.conf"
[ -f "$CONF" ] || exit 1

THEME="$REPO/themes/active"
if [ -f "$THEME" ]; then
    # shellcheck disable=SC1090
    . "$THEME"
fi

ansi_fg() {
    h="${1:-}"
    case "$h" in
        [0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F]) ;;
        *) return 0 ;;
    esac
    r="${h%????}"
    g="${h#??}"; g="${g%??}"
    b="${h#????}"
    printf '\033[38;2;%d;%d;%dm' "0x$r" "0x$g" "0x$b"
}

C_RESET="$(printf '\033[0m')"
C_BOLD="$(printf '\033[1m')"
C_CAT="$(ansi_fg "${ACCENT_PRIMARY:-}")"
C_KEY="$(ansi_fg "${ACCENT_SECONDARY:-}")"
C_DESC="$(ansi_fg "${FG:-}")"
C_DIM="$(ansi_fg "${FG_SUB:-}")"

ROWS="$(awk '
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
    printf "%s\t%s\t%s\n", c, label, d
    cat = ""
    desc = ""
}
' "$CONF")"
[ -n "$ROWS" ] || exit 0

TOTAL="$(printf '%s\n' "$ROWS" | wc -l | tr -d ' ')"

CATS_LINES="$(printf '%s\n' "$ROWS" | awk -F'\t' '
!($1 in seen) { seen[$1] = 1; order[++n] = $1 }
END {
    line = "Categorías: "
    for (i = 1; i <= n; i++) {
        sep = (line == "Categorías: " || line == "            ") ? "" : " · "
        add = sep order[i]
        if (length(line) + length(add) > 60 && line != "Categorías: " && line != "            ") {
            printf "%s\n", line
            line = "            " order[i]
        } else {
            line = line add
        }
    }
    if (line != "Categorías: " && line != "            ") printf "%s\n", line
}')"

RENDERED="$(printf '%s\n' "$ROWS" | awk -F'\t' \
    -v cat_color="$C_CAT" -v key_color="$C_KEY" -v desc_color="$C_DESC" \
    -v dim_color="$C_DIM" -v reset="$C_RESET" -v bold="$C_BOLD" '
{
    if (!($1 in seen)) { seen[$1] = 1; order[++n] = $1 }
    cat = $1; key = $2; desc = $3
    rows[cat, ++count[cat]] = key "\t" desc
    if (length(key) > maxw) maxw = length(key)
}
END {
    if (maxw < 16) maxw = 16
    for (i = 1; i <= n; i++) {
        c = order[i]
        if (i > 1) printf "\n"
        printf "%s%s▌ %s (%d)%s\n", bold, cat_color, c, count[c], reset
        for (j = 1; j <= count[c]; j++) {
            split(rows[c, j], r, "\t")
            k = r[1]; d = r[2]
            pad = ""
            for (p = length(k); p < maxw; p++) pad = pad " "
            printf "  %s%s%s%s  %s%s%s\n", key_color, k, pad, reset, desc_color, d, reset
        }
    }
}')"

HEADER="$(printf 'Atajos de MangoWC (%s)\n%s\nEsc/q: cerrar · Enter: cerrar · Escribe para filtrar' "$TOTAL" "$CATS_LINES")"

if command -v fzf >/dev/null 2>&1; then
    printf '%s\n' "$RENDERED" | fzf --ansi --no-sort --layout=reverse --header-first \
        --prompt='Filtrar atajos > ' \
        --pointer='▶' \
        --bind 'q:abort,esc:abort' \
        --header="$HEADER" || true
elif command -v less >/dev/null 2>&1; then
    printf '%s\n' "$RENDERED" | less -R || true
else
    printf '%s\n' "$RENDERED"
fi
