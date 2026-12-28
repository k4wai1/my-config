#!/usr/bin/env sh
# Contribuciones GitHub -> 28 dígitos (4 semanas x 7 días, niveles 0..4).
# Usa gh + caché en ~/.cache/vitbar/github.txt para no consultar cada rato.
set -u

CACHE_DIR="${XDG_CACHE_HOME:-$HOME/.cache}/vitbar"
CACHE="$CACHE_DIR/github.txt"
USER_CACHE="$CACHE_DIR/github_user.txt"
TTL="${VITBAR_GITHUB_TTL:-1800}"
EMPTY="0000000000000000000000000000"

mkdir -p "$CACHE_DIR"

now=$(date +%s 2>/dev/null || echo 0)
if [ -s "$CACHE" ]; then
    mtime=$(stat -c %Y "$CACHE" 2>/dev/null || echo 0)
    if [ $((now - mtime)) -lt "$TTL" ]; then
        cat "$CACHE"
        exit 0
    fi
fi

fallback() {
    if [ -s "$CACHE" ]; then cat "$CACHE"; else printf '%s\n' "$EMPTY"; fi
    exit 0
}

command -v gh >/dev/null 2>&1 || fallback
command -v jq >/dev/null 2>&1 || fallback

login="${GITHUB_USER:-}"
if [ -z "$login" ] && [ -s "$USER_CACHE" ]; then
    login=$(cat "$USER_CACHE")
fi
if [ -z "$login" ]; then
    login=$(gh api user -q .login 2>/dev/null || true)
    if [ -n "$login" ]; then
        printf '%s\n' "$login" > "$USER_CACHE"
    fi
fi
[ -n "$login" ] || fallback

query='query($login: String!) { user(login: $login) { contributionsCollection { contributionCalendar { weeks { contributionDays { contributionCount } } } } } }'
raw=$(gh api graphql -f query="$query" -F login="$login" 2>/dev/null) || fallback

digits=$(printf '%s' "$raw" | jq -r '
  (.data.user.contributionsCollection.contributionCalendar.weeks[-4:][]?.contributionDays[0:7][]?.contributionCount // empty)
' 2>/dev/null | awk '
  { c[NR] = $1 + 0 }
  END {
    m = NR > 28 ? 28 : NR
    for (i = 1; i <= 28; i++) {
      v = (i <= m) ? c[i] : 0
      if (v <= 0) l = 0
      else if (v <= 2) l = 1
      else if (v <= 5) l = 2
      else if (v <= 9) l = 3
      else l = 4
      printf "%d", l
    }
    printf "\n"
  }
')
[ -n "$digits" ] || fallback

printf '%s\n' "$digits" > "$CACHE.tmp" && mv "$CACHE.tmp" "$CACHE"
printf '%s\n' "$digits"
