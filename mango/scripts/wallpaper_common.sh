#!/usr/bin/env bash

_WALLPAPER_COMMON_SCRIPT="$(readlink -f "${BASH_SOURCE[0]}")"
_WALLPAPER_COMMON_DIR="$(dirname "$_WALLPAPER_COMMON_SCRIPT")"
_WALLPAPER_REPO_ROOT="$(dirname "$(dirname "$_WALLPAPER_COMMON_DIR")")"

wallpaper_repo_dir() {
    printf '%s\n' "$_WALLPAPER_REPO_ROOT/wallpapers"
}

wallpaper_dir() {
    local pictures=""
    if command -v xdg-user-dir >/dev/null 2>&1; then
        pictures="$(xdg-user-dir PICTURES 2>/dev/null || true)"
    fi
    if [ -z "$pictures" ] || [ "$pictures" = "$HOME" ]; then
        pictures="$HOME/Pictures"
    fi
    printf '%s\n' "$pictures/Wallpapers"
}

wallpaper_has_images() {
    local dir="$1"
    [ -d "$dir" ] || return 1
    [ -n "$(find "$dir" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) -print -quit 2>/dev/null)" ]
}

wallpaper_images_in() {
    local dir="$1"
    [ -d "$dir" ] || return 0
    find "$dir" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) -print | sort
}

ensure_wallpaper_dir() {
    local dir repo
    dir="$(wallpaper_dir)"
    mkdir -p "$dir" || return 1
    if ! wallpaper_has_images "$dir"; then
        repo="$(wallpaper_repo_dir)"
        if [ -d "$repo" ]; then
            find "$repo" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.webp' -o -iname '*.svg' \) -exec cp -n {} "$dir" \; 2>/dev/null || true
        fi
    fi
    printf '%s\n' "$dir"
}

list_wallpapers() {
    local dir
    dir="$(ensure_wallpaper_dir 2>/dev/null || true)"
    if [ -n "$dir" ] && wallpaper_has_images "$dir"; then
        wallpaper_images_in "$dir"
    else
        wallpaper_images_in "$(wallpaper_repo_dir)"
    fi
}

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
