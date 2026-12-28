#!/usr/bin/env bash
# Mantiene mako vivo: si se cierra o cae, lo relanza.
while true; do
    pgrep -x mako >/dev/null 2>&1 || mako >/dev/null 2>&1 &
    sleep 5
done
