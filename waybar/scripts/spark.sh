#!/usr/bin/env bash
# Lightweight sparkline for Waybar: spark.sh cpu|ram|net
set -euo pipefail
metric="${1:-cpu}"
len=8
dir="${XDG_RUNTIME_DIR:-/tmp}"
state="$dir/waybar-spark-$metric"
blocks=(▁ ▂ ▃ ▄ ▅ ▆ ▇ █)
glyphs=("${blocks[@]}")

prev1=0; prev2=0; hist=""
if [ -r "$state" ]; then read -r prev1 prev2 hist < "$state" || true; fi

val=0; label=""; prefix=""
case "$metric" in
  cpu)
    read -r _ u n s i w irq sirq st _ < /proc/stat
    total=$((u+n+s+i+w+irq+sirq+st)); idle=$((i+w))
    if [ "${prev1:-0}" -gt 0 ] && [ "$total" -gt "$prev1" ]; then
      dt=$((total-prev1)); di=$((idle-prev2))
      val=$(( (dt-di)*100/dt ))
    fi
    prev1=$total; prev2=$idle
    prefix="󰻠 CPU"; label="${val}%"
    ;;
  ram)
    total=$(awk '/MemTotal/{print $2}' /proc/meminfo)
    avail=$(awk '/MemAvailable/{print $2}' /proc/meminfo)
    val=$(( (total-avail)*100/total ))
    prefix="󰍛 RAM"; label="${val}%"
    ;;
  net)
    prefix="󰇚"
    glyphs=("${blocks[@]}")
    rx=$(awk 'NR>2{sub(/^[ \t]+/,""); if($1 ~ /^lo:/) next; sub(/:/,"",$1); s+=$2} END{print s+0}' /proc/net/dev)
    if [ "${prev1:-0}" -gt 0 ] && [ "$rx" -ge "$prev1" ]; then
      bps=$(( rx-prev1 ))
      val=$(awk -v b="$bps" 'BEGIN{v=100*log(b+1)/log(10485761); if(v>100)v=100; printf "%d", v}')
      if [ "$bps" -ge 1048576 ]; then
        label=$(awk -v b="$bps" 'BEGIN{printf "%.1fM/s", b/1048576}')
      elif [ "$bps" -ge 1024 ]; then
        label=$(awk -v b="$bps" 'BEGIN{printf "%.1fK/s", b/1024}')
      else
        label="${bps}B/s"
      fi
    else
      label="0B/s"
    fi
    prev1=$rx
    ;;
esac

[ "$val" -lt 0 ] && val=0
[ "$val" -gt 100 ] && val=100
hist="$hist $val"
hist=$(echo $hist | tr ' ' '\n' | tail -n "$len" | tr '\n' ' ')

spark=""
gmax=$(( ${#glyphs[@]} - 1 ))
for v in $hist; do
  idx=$(( v*gmax/100 ))
  spark+="${glyphs[$idx]}"
done

printf '{"text":"%s\\n%s %s","tooltip":"%s"}\n' "$prefix" "$spark" "$label" "$label"
printf '%s %s %s\n' "$prev1" "$prev2" "$hist" > "$state"
