#!/usr/bin/env bash
set -u

CTL="$HOME/.config/mango/scripts/wallpaperctl"
THEME="$HOME/.config/rofi/wallpaper.rasi"
ICON_DIR="$(dirname "$THEME")/icons"
HINT="Enter: aplicar  |  Alt+m: marcar/quitar favorito  |  Esc: volver/salir"
ROFI_ARGS=(-dmenu -i -show-icons -kb-custom-1 "Alt+m")
for icon_theme in Mignon-pastel Mignon-pastel-dark; do
    if [ -f "$HOME/.local/share/icons/$icon_theme/index.theme" ]; then
        ROFI_ARGS+=(-icon-theme "$icon_theme")
        break
    fi
done
[ -f "$THEME" ] && ROFI_ARGS+=(-theme "$THEME")

custom_icon() {
    local name="$1" fallback="${2:-$1}"
    if [ -f "$ICON_DIR/$name.svg" ]; then
        printf '%s' "$ICON_DIR/$name.svg"
    else
        printf '%s' "$fallback"
    fi
}

declare -A IDS=()
declare -A FAVS=()
PICKED_ID=""
PICKED_LABEL=""

load_favs() {
    FAVS=()
    while IFS= read -r id; do
        [ -n "$id" ] && FAVS["$id"]=1
    done < <("$CTL" favorite --list)
}

run_pick() {
    local input="$1" prompt="$2" mesg="${3:-}"
    local tmp rc
    tmp="$(mktemp)"
    local args=("${ROFI_ARGS[@]}" -p "$prompt")
    [ -n "$mesg" ] && args+=(-mesg "$mesg")
    rofi "${args[@]}" < "$input" > "$tmp"
    rc=$?
    PICKED_LABEL="$(cat "$tmp")"
    rm -f "$tmp"
    if [ -n "$PICKED_LABEL" ]; then
        PICKED_ID="${IDS[$PICKED_LABEL]:-}"
    else
        PICKED_ID=""
    fi
    return "$rc"
}

build_tsv_menu() {
    local tsv="$1" allow_fav="$2" prefix="$3"
    shift 3
    : > "$tsv"
    while IFS=$'\t' read -r id label icon; do
        [ -z "$id" ] && continue
        local star=""
        if [ "$allow_fav" = "yes" ] && [ -n "${FAVS[$id]:-}" ]; then
            star="★ "
        fi
        local display="${prefix}${star}${label}"
        printf '%s\t%s\t%s\n' "$display" "$id" "$icon" >> "$tsv"
        printf '%s\0icon\x1f%s\n' "$display" "$icon"
    done < <("$CTL" "$@")
}

show_items() {
    local kind="$1" title="$2"
    shift 2
    local tsv input rc
    while true; do
        IDS=()
        load_favs
        tsv="$(mktemp)"
        input="$(mktemp)"
        build_tsv_menu "$tsv" yes "" list --kind "$kind" "$@" > "$input"
        while IFS=$'\t' read -r display id icon; do
            IDS["$display"]="$id"
        done < "$tsv"
        run_pick "$input" "$title" "$HINT"
        rc=$?
        rm -f "$tsv" "$input"
        case "$rc" in
            0)
                if [ -z "$PICKED_ID" ]; then
                    return 1
                fi
                case "$PICKED_ID" in
                    live:*)
                        name="${PICKED_ID#live:}"
                        if [ "$("$CTL" list --kind variants --name "$name" | wc -l)" -gt 1 ]; then
                            show_variants "$name"
                        else
                            "$CTL" set "$PICKED_ID"
                        fi
                        ;;
                    *)
                        "$CTL" set "$PICKED_ID"
                        ;;
                esac
                return 0
                ;;
            10)
                [ -n "$PICKED_ID" ] && "$CTL" favorite --toggle "$PICKED_ID"
                ;;
            *)
                return 1
                ;;
        esac
    done
}

show_variants() {
    local name="$1"
    local tsv input rc
    IDS=()
    load_favs
    tsv="$(mktemp)"
    input="$(mktemp)"
    build_tsv_menu "$tsv" yes "‹ " list --kind variants --name "$name" > "$input"
    while IFS=$'\t' read -r display id icon; do
        IDS["$display"]="$id"
    done < "$tsv"
    run_pick "$input" "$name" "$HINT"
    rc=$?
    rm -f "$tsv" "$input"
    if [ "$rc" = 0 ] && [ -n "$PICKED_ID" ]; then
        "$CTL" set "$PICKED_ID"
    elif [ "$rc" = 10 ] && [ -n "$PICKED_ID" ]; then
        "$CTL" favorite --toggle "$PICKED_ID"
    fi
    return 0
}

show_categories() {
    local dir="$HOME/Wallpapers/images"
    local input rc
    while true; do
        IDS=()
        input="$(mktemp)"
        printf '%s\0icon\x1f%s\n' "Todas las imágenes" "folder-pictures" >> "$input"
        IDS["Todas las imágenes"]="__all__"
        if [ -d "$dir" ]; then
            while IFS= read -r cat; do
                [ -d "$cat" ] || continue
                local label
                label="$(basename "$cat")"
                local count
                count="$(find "$cat" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.jfif' -o -iname '*.webp' -o -iname '*.svg' -o -iname '*.gif' -o -iname '*.bmp' -o -iname '*.tif' -o -iname '*.tiff' -o -iname '*.avif' -o -iname '*.jxl' -o -iname '*.heic' -o -iname '*.webm' -o -iname '*.mp4' -o -iname '*.mkv' -o -iname '*.mov' -o -iname '*.m4v' -o -iname '*.avi' \) | wc -l)"
                local display="$label ($count)"
                IDS["$display"]="$label"
                printf '%s\0icon\x1f%s\n' "$display" "folder" >> "$input"
            done < <(find "$dir" -mindepth 1 -maxdepth 1 -type d | sort)
        fi
        run_pick "$input" "Categorías" "$HINT"
        rc=$?
        rm -f "$input"
        case "$rc" in
            0)
                case "$PICKED_ID" in
                    __all__) show_items images "Imágenes" ;;
                    "") return 1 ;;
                    *) show_items images "$PICKED_ID" --source "$PICKED_ID" ;;
                esac
                return 0
                ;;
            *) return 1 ;;
        esac
    done
}

rotation_menu() {
    local tsv input rc source interval order status new_val
    status="$("$CTL" rotate status)"
    source="$(printf '%s\n' "$status" | sed -n 's/^origen: \([^ ]*\).*/\1/p')"
    interval="$(printf '%s\n' "$status" | sed -n 's/^.*intervalo: \([^ ]*\).*/\1/p')"
    order="$(printf '%s\n' "$status" | sed -n 's/^.*orden: \(.*\)$/\1/p')"
    [ -z "$source" ] && source="all"
    [ -z "$interval" ] && interval="5m"
    [ -z "$order" ] && order="shuffle"
    while true; do
        status="$("$CTL" rotate status)"
        IDS=()
        input="$(mktemp)"
        local active
        active="$(printf '%s\n' "$status" | sed -n 's/^rotación: //p')"
        local action_label="Activar rotación"
        local action_icon
        action_icon="$(custom_icon play media-playback-start-symbolic)"
        [ "$active" = "activa" ] && action_label="Detener rotación" && action_icon="$(custom_icon pause media-playback-pause-symbolic)"
        local order_icon
        order_icon="$(custom_icon shuffle media-playlist-shuffle-symbolic)"
        [ "$order" = "sequential" ] && order_icon="$(custom_icon sort go-down-symbolic)"
        local entries=(
            "$action_label|toggle|$action_icon"
            "Siguiente imagen|next|$(custom_icon next go-next-symbolic)"
            "Origen: $source|source|folder"
            "Intervalo: $interval|interval|preferences-system-time"
            "Orden: $order|order|$order_icon"
            "Volver|back|$(custom_icon back go-previous-symbolic)"
        )
        for entry in "${entries[@]}"; do
            IFS='|' read -r label id icon <<< "$entry"
            IDS["$label"]="$id"
            printf '%s\0icon\x1f%s\n' "$label" "$icon" >> "$input"
        done
        run_pick "$input" "Rotación automática" "$status"
        rc=$?
        rm -f "$input"
        case "$rc" in
            0)
                case "$PICKED_ID" in
                    back|"") return 0 ;;
                    toggle)
                        if [ "$active" = "activa" ]; then
                            "$CTL" rotate stop
                        else
                            "$CTL" rotate start --source "$source" --interval "$interval" --order "$order"
                        fi
                        ;;
                    next) "$CTL" rotate next ;;
                    source)
                        new_val="$(pick_option "Origen" "$status" "Todo|all|folder-pictures" "Favoritos|favorites|$(custom_icon star starred-symbolic)" "Volver|back|$(custom_icon back go-previous-symbolic)")" && [ -n "$new_val" ] && [ "$new_val" != "back" ] && source="$new_val"
                        ;;
                    interval)
                        new_val="$(pick_option "Intervalo" "$status" "1m|1m|preferences-system-time" "5m|5m|preferences-system-time" "10m|10m|preferences-system-time" "30m|30m|preferences-system-time" "1h|1h|preferences-system-time")" && [ -n "$new_val" ] && interval="$new_val"
                        ;;
                    order)
                        new_val="$(pick_option "Orden" "$status" "Aleatorio|shuffle|$(custom_icon shuffle media-playlist-shuffle-symbolic)" "Secuencial|sequential|$(custom_icon sort go-down-symbolic)")" && [ -n "$new_val" ] && order="$new_val"
                        ;;

                esac
                ;;
            *) return 0 ;;
        esac
    done
}

pick_option() {
    local title="$1" status="$2"
    shift 2
    local input rc
    IDS=()
    input="$(mktemp)"
    for entry in "$@"; do
        IFS='|' read -r label id icon <<< "$entry"
        IDS["$label"]="$id"
        printf '%s\0icon\x1f%s\n' "$label" "$icon" >> "$input"
    done
    run_pick "$input" "$title" "$status"
    rc=$?
    rm -f "$input"
    if [ "$rc" = 0 ]; then
        printf '%s' "$PICKED_ID"
        return 0
    fi
    return 1
}

main_menu() {
    local input rc
    while true; do
        IDS=()
        input="$(mktemp)"
        local entries=(
            "Imágenes|images|folder-images"
            "Favoritos|favorites|$(custom_icon star starred-symbolic)"
            "Rotación automática|rotation|$(custom_icon refresh view-refresh-symbolic)"
            "Fondos animados|live|utilities-terminal"
            "Fondo estático|static|$(custom_icon stop process-stop-symbolic)"
        )
        for entry in "${entries[@]}"; do
            IFS='|' read -r label id icon <<< "$entry"
            IDS["$label"]="$id"
            printf '%s\0icon\x1f%s\n' "$label" "$icon" >> "$input"
        done
        run_pick "$input" "Wallpaper" "$("$CTL" rotate status)"
        rc=$?
        rm -f "$input"
        case "$rc" in
            0)
                case "$PICKED_ID" in
                    images) show_categories ;;
                    favorites) show_items favorites "Favoritos" ;;
                    rotation) rotation_menu ;;
                    live) show_items live "Fondos animados" ;;
                    static) "$CTL" stop ;;
                esac
                return 0
                ;;
            *) return 0 ;;
        esac
    done
}

main_menu
