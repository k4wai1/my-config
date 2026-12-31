#!/bin/sh
set -eu

if [ -n "${DOTFILES_DIR:-}" ]; then
    REPO="$DOTFILES_DIR"
else
    SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)"
    REPO="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd -P)"
fi
if [ ! -d "$REPO/themes" ] && [ -d "$HOME/my-config/themes" ]; then
    REPO="$HOME/my-config"
fi

THEME_ARG="${1:-}"
if [ -n "$THEME_ARG" ]; then
    THEME_NAME_ARG="${THEME_ARG%.sh}"
    THEME_FILE="$REPO/themes/${THEME_NAME_ARG}.sh"
else
    THEME_NAME_ARG=""
    THEME_FILE="$REPO/themes/active"
fi

if [ ! -f "$THEME_FILE" ]; then
    printf 'Error: no existe el tema %s\n' "$THEME_FILE" >&2
    exit 1
fi

# shellcheck source=/dev/null
. "$THEME_FILE"

is_hex6() {
    case "$1" in
        [0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F]) return 0 ;;
        *) return 1 ;;
    esac
}

is_hex2() {
    case "$1" in
        [0-9a-fA-F][0-9a-fA-F]) return 0 ;;
        *) return 1 ;;
    esac
}

for var in BG BG_ALT SURFACE FG FG_SUB FG_BRIGHT ACCENT_PRIMARY ACCENT_SECONDARY ACCENT_OK ACCENT_FOCUS ACCENT_CRIT; do
    eval "val=\${$var:-}"
    if ! is_hex6 "$val"; then
        printf 'Error: %s debe ser RRGGBB sin # (valor: %s)\n' "$var" "$val" >&2
        exit 1
    fi
done
if ! is_hex2 "$ALPHA_HEX"; then
    printf 'Error: ALPHA_HEX debe ser dos digitos hex (valor: %s)\n' "$ALPHA_HEX" >&2
    exit 1
fi
if [ -z "${ALPHA_DEC:-}" ]; then
    printf 'Error: falta ALPHA_DEC en el tema\n' >&2
    exit 1
fi

if [ -n "$THEME_NAME_ARG" ]; then
    ln -sf "${THEME_NAME_ARG}.sh" "$REPO/themes/active"
fi

TMP="${TMPDIR:-/tmp}/theme_apply.$$.tmp"
cleanup() {
    rm -f "$TMP" 2>/dev/null || true
}
trap cleanup 0 HUP INT TERM

# 1. fuzzel
FUZZEL_INI="$REPO/fuzzel/fuzzel.ini"
if [ -f "$FUZZEL_INI" ]; then
    sed -i \
        -e "s/^background=[0-9a-fA-F]\{6,8\}$/background=${BG}${ALPHA_HEX}/" \
        -e "s/^text=[0-9a-fA-F]\{6,8\}$/text=${FG}ff/" \
        -e "s/^message=[0-9a-fA-F]\{6,8\}$/message=${FG_SUB}ff/" \
        -e "s/^prompt=[0-9a-fA-F]\{6,8\}$/prompt=${ACCENT_PRIMARY}ff/" \
        -e "s/^placeholder=[0-9a-fA-F]\{6,8\}$/placeholder=${FG_SUB}80/" \
        -e "s/^input=[0-9a-fA-F]\{6,8\}$/input=${FG_BRIGHT}ff/" \
        -e "s/^match=[0-9a-fA-F]\{6,8\}$/match=${ACCENT_FOCUS}ff/" \
        -e "s/^selection=[0-9a-fA-F]\{6,8\}$/selection=${ACCENT_FOCUS}${ALPHA_HEX}/" \
        -e "s/^selection-text=[0-9a-fA-F]\{6,8\}$/selection-text=${BG}ff/" \
        -e "s/^selection-match=[0-9a-fA-F]\{6,8\}$/selection-match=${BG}ff/" \
        -e "s/^counter=[0-9a-fA-F]\{6,8\}$/counter=${FG_SUB}80/" \
        -e "s/^border=[0-9a-fA-F]\{6,8\}$/border=${ACCENT_FOCUS}ff/" \
        "$FUZZEL_INI"
fi

# 2. mako
MAKO_CONF="$REPO/mako/config"
if [ -f "$MAKO_CONF" ]; then
    sed -i \
        -e "s/^background-color=.*/background-color=#${BG_ALT}${ALPHA_HEX}/" \
        -e "s/^text-color=.*/text-color=#${FG}/" \
        -e "s/^progress-color=.*/progress-color=over #${SURFACE}ff/" \
        -e "s/^border-color=.*/border-color=#${ACCENT_PRIMARY}/" \
        "$MAKO_CONF"
    sed -i "/^\[urgency=low\]$/,/^\[urgency=normal\]$/ s/^border-color=.*/border-color=#${ACCENT_SECONDARY}/" "$MAKO_CONF"
    sed -i "/^\[urgency=critical\]$/,\$ s/^border-color=.*/border-color=#${ACCENT_CRIT}/" "$MAKO_CONF"
    command -v makoctl >/dev/null 2>&1 && makoctl reload || true
fi

# 3. foot
FOOT_INI="$REPO/foot/foot.ini"
if [ -f "$FOOT_INI" ]; then
    sed -i \
        -e "s/^background=.*/background=${BG_ALT}/" \
        -e "s/^foreground=.*/foreground=${FG}/" \
        -e "s/^regular0=.*/regular0=${SURFACE}/" \
        -e "s/^regular1=.*/regular1=${ACCENT_CRIT}/" \
        -e "s/^regular2=.*/regular2=${ACCENT_OK}/" \
        -e "s/^regular3=.*/regular3=${FG_BRIGHT}/" \
        -e "s/^regular4=.*/regular4=${ACCENT_PRIMARY}/" \
        -e "s/^regular5=.*/regular5=${ACCENT_FOCUS}/" \
        -e "s/^regular6=.*/regular6=${ACCENT_SECONDARY}/" \
        -e "s/^regular7=.*/regular7=${FG_SUB}/" \
        -e "s/^bright0=.*/bright0=${FG_SUB}/" \
        -e "s/^bright1=.*/bright1=${ACCENT_CRIT}/" \
        -e "s/^bright2=.*/bright2=${ACCENT_OK}/" \
        -e "s/^bright3=.*/bright3=${FG_BRIGHT}/" \
        -e "s/^bright4=.*/bright4=${ACCENT_PRIMARY}/" \
        -e "s/^bright5=.*/bright5=${ACCENT_FOCUS}/" \
        -e "s/^bright6=.*/bright6=${ACCENT_SECONDARY}/" \
        -e "s/^bright7=.*/bright7=${FG_BRIGHT}/" \
        -e "s/^selection-foreground=.*/selection-foreground=${BG_ALT}/" \
        -e "s/^selection-background=.*/selection-background=${ACCENT_FOCUS}/" \
        "$FOOT_INI"
fi

# 4. MangoWC base
MANGO_BASE="$REPO/mango/config.base.conf"
if [ -f "$MANGO_BASE" ]; then
    sed -i \
        -e "s/^root_color=.*/root_color=0x${BG_ALT}ff/" \
        -e "s/^border_color=.*/border_color=0x${SURFACE}ff/" \
        -e "s/^focus_color=.*/focus_color=0x${ACCENT_FOCUS}ff/" \
        -e "s/^split_color=.*/split_color=0x${ACCENT_PRIMARY}ff/" \
        -e "s/^drop_color=.*/drop_color=0x${ACCENT_SECONDARY}ff/" \
        -e "s/^maximized_screen_color=.*/maximized_screen_color=0x${ACCENT_OK}ff/" \
        -e "s/^urgent_color=.*/urgent_color=0x${ACCENT_CRIT}ff/" \
        -e "s/^scratchpad_color=.*/scratchpad_color=0x${ACCENT_PRIMARY}ff/" \
        -e "s/^global_color=.*/global_color=0x${ACCENT_FOCUS}ff/" \
        -e "s/^overlay_color=.*/overlay_color=0x${ACCENT_SECONDARY}ff/" \
        "$MANGO_BASE"
fi

# 5. rofi
apply_rasi() {
    rasi_file="$1"
    rasi_border="$2"
    rasi_prompt="$3"
    rasi_sel_bg="$4"
    rasi_sel_fg="$5"
    [ -f "$rasi_file" ] || return 0
    awk \
        -v bg_alt="$BG_ALT" \
        -v bg_alpha="${BG_ALT}${ALPHA_HEX}" \
        -v surface="$SURFACE" \
        -v fg="$FG" \
        -v fg_sub="$FG_SUB" \
        -v primary="$ACCENT_PRIMARY" \
        -v crit="$ACCENT_CRIT" \
        -v border="$rasi_border" \
        -v prompt="$rasi_prompt" \
        -v sel_bg="$rasi_sel_bg" \
        -v sel_fg="$rasi_sel_fg" '
    function trim(s) {
        sub(/^[ \t]+/, "", s)
        sub(/[ \t]+$/, "", s)
        return s
    }
    /\{[ \t]*$/ {
        block = $0
        sub(/\{[ \t]*$/, "", block)
        block = trim(block)
    }
    /^[ \t]*background-color:/ {
        if (block == "element") val = "transparent"
        else if (block == "window" || block == "*") val = "#" bg_alpha
        else if (block == "element selected" || block == "button selected") val = "#" sel_bg
        else val = "#" surface
        sub(/:.*/, ": " val ";")
        print
        next
    }
    /^[ \t]*text-color:/ {
        if (block == "element selected" || block == "element selected element-text" || block == "element selected element-icon" || block == "button selected") val = "#" sel_fg
        else if (block == "prompt") val = "#" prompt
        else if (block == "element-text urgent") val = "#" crit
        else val = "#" fg
        sub(/:.*/, ": " val ";")
        print
        next
    }
    /^[ \t]*border-color:/ {
        sub(/:.*/, ": #" border ";")
        print
        next
    }
    /^[ \t]*placeholder-color:/ {
        sub(/:.*/, ": #" fg_sub "99;")
        print
        next
    }
    /^[ \t]*color:/ {
        if (block ~ /selected/) val = "#" sel_fg
        else val = "#" primary
        sub(/:.*/, ": " val ";")
        print
        next
    }
    { print }
    ' "$rasi_file" > "$TMP"
    mv "$TMP" "$rasi_file"
}

apply_rasi "$REPO/rofi/config.rasi" "$ACCENT_FOCUS" "$ACCENT_FOCUS" "$ACCENT_FOCUS" "$BG_ALT"
apply_rasi "$REPO/rofi/wallpaper.rasi" "$ACCENT_SECONDARY" "$ACCENT_SECONDARY" "$SURFACE" "$ACCENT_FOCUS"

# 6. cava
CAVA_CONF="$REPO/cava/config"
if [ -f "$CAVA_CONF" ]; then
    sed -i \
        -e "s/^gradient_color_1 = .*/gradient_color_1 = '#${ACCENT_OK}'/" \
        -e "s/^gradient_color_2 = .*/gradient_color_2 = '#${ACCENT_SECONDARY}'/" \
        -e "s/^gradient_color_3 = .*/gradient_color_3 = '#${ACCENT_PRIMARY}'/" \
        -e "s/^gradient_color_4 = .*/gradient_color_4 = '#${ACCENT_FOCUS}'/" \
        -e "s/^gradient_color_5 = .*/gradient_color_5 = '#${ACCENT_CRIT}'/" \
        -e "s/^gradient_color_6 = .*/gradient_color_6 = '#${ACCENT_PRIMARY}'/" \
        "$CAVA_CONF"
fi

# 7. btop
BTOP_THEME="$REPO/btop/themes/active.theme"
BTOP_CONF="$REPO/btop/btop.conf"
if [ -d "$REPO/btop/themes" ]; then
    cat > "$TMP" <<EOF
# Tema activo generado por theme_apply.sh
theme[main_bg]="#${BG_ALT}"
theme[main_fg]="#${FG}"
theme[title]="#${ACCENT_FOCUS}"
theme[hi_fg]="#${ACCENT_PRIMARY}"
theme[selected_bg]="#${SURFACE}"
theme[selected_fg]="#${ACCENT_FOCUS}"
theme[inactive_fg]="#${FG_SUB}"
theme[graph_text]="#${ACCENT_PRIMARY}"
theme[meter_bg]="#${SURFACE}"
theme[proc_misc]="#${ACCENT_SECONDARY}"
theme[cpu_box]="#${ACCENT_PRIMARY}"
theme[mem_box]="#${ACCENT_OK}"
theme[net_box]="#${ACCENT_SECONDARY}"
theme[proc_box]="#${ACCENT_FOCUS}"
theme[div_line]="#${SURFACE}"
theme[temp_start]="#${ACCENT_OK}"
theme[temp_mid]="#${FG_BRIGHT}"
theme[temp_end]="#${ACCENT_CRIT}"
theme[cpu_start]="#${ACCENT_OK}"
theme[cpu_mid]="#${FG_BRIGHT}"
theme[cpu_end]="#${ACCENT_CRIT}"
theme[cpu_graph_start]="#${ACCENT_SECONDARY}"
theme[cpu_graph_end]="#${ACCENT_PRIMARY}"
theme[free_start]="#${ACCENT_OK}"
theme[free_mid]="#${ACCENT_SECONDARY}"
theme[free_end]="#${ACCENT_PRIMARY}"
theme[cached_start]="#${ACCENT_SECONDARY}"
theme[cached_mid]="#${ACCENT_PRIMARY}"
theme[cached_end]="#${ACCENT_FOCUS}"
theme[available_start]="#${FG_BRIGHT}"
theme[available_mid]="#${ACCENT_FOCUS}"
theme[available_end]="#${ACCENT_CRIT}"
theme[used_start]="#${ACCENT_FOCUS}"
theme[used_mid]="#${ACCENT_PRIMARY}"
theme[used_end]="#${ACCENT_SECONDARY}"
theme[download_start]="#${ACCENT_SECONDARY}"
theme[download_mid]="#${ACCENT_PRIMARY}"
theme[download_end]="#${ACCENT_FOCUS}"
theme[upload_start]="#${ACCENT_OK}"
theme[upload_mid]="#${FG_BRIGHT}"
theme[upload_end]="#${ACCENT_FOCUS}"
theme[process_start]="#${ACCENT_SECONDARY}"
theme[process_mid]="#${ACCENT_PRIMARY}"
theme[process_end]="#${ACCENT_FOCUS}"
EOF
    mv "$TMP" "$BTOP_THEME"
fi
if [ -f "$BTOP_CONF" ]; then
    sed -i 's/^color_theme = .*/color_theme = "active"/' "$BTOP_CONF"
fi

# 8. startpage
STARTPAGE="$REPO/startpage/index.html"
if [ -f "$STARTPAGE" ]; then
    set_css_var() {
        sed -i "s/^\([[:space:]]*\)--$1: #[0-9a-fA-F]\{3,8\};/\1--$1: #$2;/" "$STARTPAGE"
    }
    set_css_var base "${BG_ALT}"
    set_css_var mantle "${BG}"
    set_css_var crust "${BG}"
    set_css_var surface0 "${SURFACE}"
    set_css_var surface1 "${FG_SUB}"
    set_css_var overlay0 "${FG_SUB}"
    set_css_var text "${FG}"
    set_css_var subtext0 "${FG_SUB}"
    set_css_var pink "${ACCENT_FOCUS}"
    set_css_var mauve "${ACCENT_PRIMARY}"
    set_css_var blue "${ACCENT_PRIMARY}"
    set_css_var sky "${ACCENT_SECONDARY}"
    set_css_var green "${ACCENT_OK}"
    set_css_var peach "${FG_BRIGHT}"
    set_css_var red "${ACCENT_CRIT}"
fi

# 9. vitbar (config en caliente via SIGHUP)
VITBAR_CONF="$REPO/vitbar/config"
if [ -f "$VITBAR_CONF" ]; then
    sed -i \
        -e "s/^color_bg = .*/color_bg = ${BG}/" \
        -e "s/^color_bg_alpha = .*/color_bg_alpha = ${ALPHA_DEC}/" \
        -e "s/^color_surface = .*/color_surface = ${SURFACE}/" \
        -e "s/^color_text = .*/color_text = ${FG}/" \
        -e "s/^color_subtext = .*/color_subtext = ${FG_SUB}/" \
        -e "s/^color_bright = .*/color_bright = ${FG_BRIGHT}/" \
        -e "s/^color_primary = .*/color_primary = ${ACCENT_PRIMARY}/" \
        -e "s/^color_secondary = .*/color_secondary = ${ACCENT_SECONDARY}/" \
        -e "s/^color_ok = .*/color_ok = ${ACCENT_OK}/" \
        -e "s/^color_focus = .*/color_focus = ${ACCENT_FOCUS}/" \
        -e "s/^color_crit = .*/color_crit = ${ACCENT_CRIT}/" \
        "$VITBAR_CONF"
fi
if command -v pkill >/dev/null 2>&1; then
    pkill -HUP -x vitbar 2>/dev/null || true
fi

# 10. starship
STARSHIP_TOML="$REPO/starship/starship.toml"
if [ -f "$STARSHIP_TOML" ]; then
    sed -i \
        -e "s/^bg = \"#[0-9a-fA-F]\{6\}\"$/bg = \"#${BG_ALT}\"/" \
        -e "s/^surface = \"#[0-9a-fA-F]\{6\}\"$/surface = \"#${SURFACE}\"/" \
        -e "s/^text = \"#[0-9a-fA-F]\{6\}\"$/text = \"#${FG}\"/" \
        -e "s/^subtext = \"#[0-9a-fA-F]\{6\}\"$/subtext = \"#${FG_SUB}\"/" \
        -e "s/^bright = \"#[0-9a-fA-F]\{6\}\"$/bright = \"#${FG_BRIGHT}\"/" \
        -e "s/^primary = \"#[0-9a-fA-F]\{6\}\"$/primary = \"#${ACCENT_PRIMARY}\"/" \
        -e "s/^secondary = \"#[0-9a-fA-F]\{6\}\"$/secondary = \"#${ACCENT_SECONDARY}\"/" \
        -e "s/^ok = \"#[0-9a-fA-F]\{6\}\"$/ok = \"#${ACCENT_OK}\"/" \
        -e "s/^focus = \"#[0-9a-fA-F]\{6\}\"$/focus = \"#${ACCENT_FOCUS}\"/" \
        -e "s/^crit = \"#[0-9a-fA-F]\{6\}\"$/crit = \"#${ACCENT_CRIT}\"/" \
        "$STARSHIP_TOML"
fi

# 11. fastfetch (display.color)
FASTFETCH_CONF="$REPO/fastfetch/config.jsonc"
if [ -f "$FASTFETCH_CONF" ]; then
    sed -i \
        -e "s/^      \"keys\": \"#[0-9a-fA-F]\{6\}\",\$/      \"keys\": \"#${ACCENT_PRIMARY}\",/" \
        -e "s/^      \"separator\": \"#[0-9a-fA-F]\{6\}\",\$/      \"separator\": \"#${ACCENT_SECONDARY}\",/" \
        -e "s/^      \"title\": \"#[0-9a-fA-F]\{6\}\",\$/      \"title\": \"#${ACCENT_FOCUS}\",/" \
        -e "s/^      \"output\": \"#[0-9a-fA-F]\{6\}\"\$/      \"output\": \"#${FG}\"/" \
        "$FASTFETCH_CONF"
fi

# 12. clock-rs
CLOCK_RS_CONF="$REPO/clock-rs/conf.toml"
if [ -f "$CLOCK_RS_CONF" ]; then
    sed -i \
        -e "s/^color = \"#[0-9a-fA-F]\{6\}\"$/color = \"#${ACCENT_PRIMARY}\"/" \
        "$CLOCK_RS_CONF"
fi

# 13. rcal
RCAL_CONF="$REPO/rcal/theme.toml"
if [ -f "$RCAL_CONF" ]; then
    sed -i \
        -e "s/^bg = \"#[0-9a-fA-F]\{6\}\"$/bg = \"#${BG_ALT}\"/" \
        -e "s/^panel_bg = \"#[0-9a-fA-F]\{6\}\"$/panel_bg = \"#${BG}\"/" \
        -e "s/^border = \"#[0-9a-fA-F]\{6\}\"$/border = \"#${SURFACE}\"/" \
        -e "s/^border_focused = \"#[0-9a-fA-F]\{6\}\"$/border_focused = \"#${ACCENT_FOCUS}\"/" \
        -e "s/^primary = \"#[0-9a-fA-F]\{6\}\"$/primary = \"#${ACCENT_PRIMARY}\"/" \
        -e "s/^secondary = \"#[0-9a-fA-F]\{6\}\"$/secondary = \"#${ACCENT_SECONDARY}\"/" \
        -e "s/^accent = \"#[0-9a-fA-F]\{6\}\"$/accent = \"#${ACCENT_FOCUS}\"/" \
        -e "s/^danger = \"#[0-9a-fA-F]\{6\}\"$/danger = \"#${ACCENT_CRIT}\"/" \
        -e "s/^text_normal = \"#[0-9a-fA-F]\{6\}\"$/text_normal = \"#${FG}\"/" \
        -e "s/^text_muted = \"#[0-9a-fA-F]\{6\}\"$/text_muted = \"#${FG_SUB}\"/" \
        -e "s/^text_dim = \"#[0-9a-fA-F]\{6\}\"$/text_dim = \"#${SURFACE}\"/" \
        -e "s/^text_highlight = \"#[0-9a-fA-F]\{6\}\"$/text_highlight = \"#${FG_BRIGHT}\"/" \
        -e "s/^today_bg = \"#[0-9a-fA-F]\{6\}\"$/today_bg = \"#${SURFACE}\"/" \
        -e "s/^selected_bg = \"#[0-9a-fA-F]\{6\}\"$/selected_bg = \"#${SURFACE}\"/" \
        -e "s/^tab_active_bg = \"#[0-9a-fA-F]\{6\}\"$/tab_active_bg = \"#${ACCENT_PRIMARY}\"/" \
        -e "s/^tab_inactive_bg = \"#[0-9a-fA-F]\{6\}\"$/tab_inactive_bg = \"#${BG_ALT}\"/" \
        -e "s/^button_bg = \"#[0-9a-fA-F]\{6\}\"$/button_bg = \"#${SURFACE}\"/" \
        -e "s/^button_fg = \"#[0-9a-fA-F]\{6\}\"$/button_fg = \"#${FG}\"/" \
        "$RCAL_CONF"
fi

# 14. Reconstruir y recargar MangoWC
if [ -x "$HOME/.dotfiles_rebuild.sh" ]; then
    "$HOME/.dotfiles_rebuild.sh" >/dev/null 2>&1 || true
fi
if command -v mmsg >/dev/null 2>&1; then
    mmsg dispatch reload_config >/dev/null 2>&1 || true
fi

# 15. Aviso
notify-send "Tema aplicado" "$THEME_NAME" 2>/dev/null || true
