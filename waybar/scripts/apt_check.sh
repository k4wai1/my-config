#!/usr/bin/env bash

CACHE_FILE="/tmp/waybar_apt_cache"
LOCK_FILE="/tmp/waybar_apt_update.lock"
UPDATE_INTERVAL=1800

count_updates() {
    apt-get -s -o Debug::NoLocking=true upgrade 2>/dev/null | grep -c '^Inst' || true
}

updates=""
if [ -f "$CACHE_FILE" ] && [ -s "$CACHE_FILE" ]; then
    updates="$(cat "$CACHE_FILE")"
else
    updates="$(count_updates)"
fi

if [ "${updates:-0}" -gt 0 ]; then
    echo "{\"text\": \"󰚰 $updates Pkgs\", \"class\": \"pending\"}"
else
    echo "{\"text\": \"󰚰 OK\", \"class\": \"updated\"}"
fi

if [ ! -f "$CACHE_FILE" ] || [ $(( $(date +%s) - $(stat -c %Y "$CACHE_FILE") )) -gt "$UPDATE_INTERVAL" ]; then
    (
        flock -n 200 || exit 1
        count_updates > "$CACHE_FILE"
    ) 200>"$LOCK_FILE" &
fi
