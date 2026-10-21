#!/usr/bin/env bash

resolve_wallpaper() {
    local source="$1"
    local cache_dir="${XDG_CACHE_HOME:-$HOME/.cache}/wallpapers"
    local name output

    case "${source,,}" in
        *.svg)
            mkdir -p "$cache_dir" || return 1
            name="$(basename "$source")"
            output="$cache_dir/${name%.*}.png"
            if [ ! -f "$output" ] || [ "$source" -nt "$output" ]; then
                if command -v rsvg-convert >/dev/null 2>&1; then
                    rsvg-convert -w 1920 -o "$output" "$source" >/dev/null 2>&1 || {
                        rm -f "$output"
                        return 1
                    }
                elif command -v magick >/dev/null 2>&1; then
                    magick "$source" -resize 1920x1080 "$output" >/dev/null 2>&1 || {
                        rm -f "$output"
                        return 1
                    }
                elif command -v convert >/dev/null 2>&1; then
                    convert "$source" -resize 1920x1080 "$output" >/dev/null 2>&1 || {
                        rm -f "$output"
                        return 1
                    }
                else
                    return 1
                fi
            fi
            printf '%s\n' "$output"
            ;;
        *)
            printf '%s\n' "$source"
            ;;
    esac
}
