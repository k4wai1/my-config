#!/usr/bin/env bash
set -euo pipefail
len=8
dir="${XDG_RUNTIME_DIR:-/tmp}"
state="$dir/waybar-net-state"
blocks=(▁ ▂ ▃ ▄ ▅ ▆ ▇ █)

prx=0; ptx=0; dh=""; uh=""
if [ -r "$state" ]; then
  mapfile -t st < "$state"
  prx=${st[0]:-0}; ptx=${st[1]:-0}; dh=${st[2]:-}; uh=${st[3]:-}
fi

read -r rx tx < <(awk 'NR>2{sub(/^[ \t]+/,""); if($1 ~ /^lo:/) next; sub(/:/,"",$1); rx+=$2; tx+=$10} END{print rx+0, tx+0}' /proc/net/dev)

bd=0; bu=0
[ "$prx" -gt 0 ] && [ "$rx" -ge "$prx" ] && bd=$((rx-prx))
[ "$ptx" -gt 0 ] && [ "$tx" -ge "$ptx" ] && bu=$((tx-ptx))

dh="$dh $bd"; uh="$uh $bu"
dh=$(echo $dh | tr ' ' '\n' | tail -n "$len" | tr '\n' ' ')
uh=$(echo $uh | tr ' ' '\n' | tail -n "$len" | tr '\n' ' ')

render() {
  local vals="$1" max=0 v idx out="" vmax
  for v in $vals; do [ "$v" -gt "$max" ] && max=$v; done
  vmax=$(awk -v m="$max" 'BEGIN{printf "%.9f", log(m+1)}')
  for v in $vals; do
    if awk -v m="$vmax" 'BEGIN{exit !(m==0)}'; then idx=0
    else idx=$(awk -v v="$v" -v m="$vmax" 'BEGIN{r=log(v+1)/m; i=7*(r^1.7); if(i>7)i=7; if(i<0)i=0; printf "%d", i+0.5}'); fi
    out+="${blocks[$idx]}"
  done
  printf '%s' "$out"
}

sd=$(render "$dh")
su=$(render "$uh")

fmt() { awk -v b="$1" 'BEGIN{if(b>=1048576)printf "%.1fM",b/1048576; else if(b>=1024)printf "%.1fK",b/1024; else printf "%dB",b}'; }
printf '{"text":"󰇚\\n%s ↓%s/s\\n%s ↑%s/s","tooltip":"↓%s/s ↑%s/s"}\n' \
  "$sd" "$(fmt "$bd")" "$su" "$(fmt "$bu")" "$(fmt "$bd")" "$(fmt "$bu")"

printf '%s\n%s\n%s\n%s\n' "$rx" "$tx" "$dh" "$uh" > "$state"
