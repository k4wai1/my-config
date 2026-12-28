#!/usr/bin/env sh
# Cuenta actualizaciones pendientes en varias distros.
# Uso: updates.sh [count|list]   (por defecto count: imprime un entero)
set -u

mode="${1:-count}"
case "$mode" in
count|list) ;;
*) printf 'uso: %s [count|list]\n' "$0" >&2; exit 2 ;;
esac

list_xbps() {
    command -v xbps-install >/dev/null 2>&1 || return 1
    xbps-install -un 2>/dev/null | sed '/^$/d'
}
list_apt() {
    command -v apt >/dev/null 2>&1 || return 1
    apt list --upgradable 2>/dev/null | sed '1d;/^$/d'
}
list_pacman() {
    command -v checkupdates >/dev/null 2>&1 || return 1
    checkupdates 2>/dev/null
}
list_dnf() {
    command -v dnf >/dev/null 2>&1 || return 1
    dnf check-update -q 2>/dev/null | sed '/^$/d'
}
list_zypper() {
    command -v zypper >/dev/null 2>&1 || return 1
    zypper -q list-updates 2>/dev/null | sed '1,2d;/^$/d'
}
list_apk() {
    command -v apk >/dev/null 2>&1 || return 1
    apk version -l '<' 2>/dev/null | sed '/^$/d'
}

out=""
for fn in list_xbps list_apt list_pacman list_dnf list_zypper list_apk; do
    res=$($fn 2>/dev/null || true)
    if [ -n "$res" ]; then
        out="$res"
        break
    fi
done

if [ "$mode" = "list" ]; then
    [ -n "$out" ] && printf '%s\n' "$out"
else
    if [ -n "$out" ]; then
        printf '%s\n' "$out" | wc -l | tr -d ' '
    else
        printf '0\n'
    fi
fi
