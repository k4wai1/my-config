# 03 - Verification Gates

Ejecutar **antes de cualquier commit**. Todos los comandos asumen
`cd ~/my-config`. Ningún gate modifica el historial git; los de tema y vitbar
sí reescriben archivos de configuración y reconstruyen el binario, por lo que
deben correrse en el árbol de trabajo real.

## Gate 1 - Sintaxis de scripts

**Nota de estado real:** no todos los `*.sh` son POSIX. Son `#!/bin/sh` o
`#!/usr/bin/env sh`: `mango/scripts/theme_apply.sh`,
`mango/scripts/clipboard_menu.sh`, `vitbar/scripts/*.sh`.
Los temas `themes/*.sh` son fragmentos de asignaciones sin shebang. Son
`#!/usr/bin/env bash` (arrays, `mapfile`, `< <(...)`, `flock`): `install.sh`,
`make_share_zip.sh`, `mango/scripts/autostart.sh`, `mako_watchdog.sh`,
`scratchpad_hub.sh`, `screen_record.sh`, `screenshot.sh`, `toggle_waybar.sh`,
`wallpaper_selector.sh` y `waybar/scripts/*.sh`.

Por eso el gate despacha según shebang en vez de aplicar `sh -n` a ciegas:

```sh
cd ~/my-config
for f in $(find . -path ./.git -prune -o -name '*.sh' -print | sort); do
    case "$(head -n1 "$f")" in
        *bash*) bash -n "$f" || { echo "FAIL bash: $f"; exit 1; } ;;
        *)      sh -n "$f"   || { echo "FAIL sh:   $f"; exit 1; } ;;
    esac
done
python3 -c 'import ast,sys; ast.parse(open(sys.argv[1]).read())' mango/scripts/wallpaperctl
echo "OK sintaxis"
```

Si se quiere un gate **estrictamente POSIX** sobre el código nuevo:

```sh
cd ~/my-config
for f in mango/scripts/theme_apply.sh mango/scripts/clipboard_menu.sh vitbar/scripts/*.sh themes/*.sh; do
    sh -n "$f" || exit 1
done
```

## Gate 2 - Compilación de `vitbar`

```sh
cd ~/my-config/vitbar
make clean
make                                  # -O2 -Wall -Wextra -std=c11
make install PREFIX="$HOME/.local"
test -x "$HOME/.local/bin/vitbar"
make -n | grep -q 'Nothing to be done'
```

Comprobación de limpieza de procesos auxiliares tras recarga:

```sh
pkill -HUP -x vitbar 2>/dev/null || true
sleep 1
pgrep -af 'vitbar|cava' | grep -v 'pgrep' || true
# No debe quedar ningún "sh -c cava" ni cava huérfano del binario anterior.
```

## Gate 3 - `theme_apply.sh` en los ocho temas

Valida ida y vuelta: `dark-pastel-neon` -> `catppuccin-mocha` ->
`tokyo-night` -> `dark-pastels` -> `dark-pride` -> `challenger-deep` ->
`github-dark-hc` -> `hardhacker` -> `dark-pastel-neon`, comprobando los 15
destinos tras cada cambio (incluidos `starship/starship.toml`,
`fastfetch/config.jsonc`, `clock-rs/conf.toml`, `rcal/theme.toml` y los acentos distintos) y verificando que **ni `vitbar/vitbar.c` ni `~/.local/bin/vitbar`
cambian** (recarga por `SIGHUP` desde `vitbar/config`, sin recompilar).

```sh
cd ~/my-config
VITBAR_C_HASH="$(sha256sum vitbar/vitbar.c | cut -d' ' -f1)"
VITBAR_C_MTIME="$(stat -c %Y vitbar/vitbar.c)"
VITBAR_BIN_HASH="$(sha256sum "$HOME/.local/bin/vitbar" | cut -d' ' -f1)"
VITBAR_BIN_MTIME="$(stat -c %Y "$HOME/.local/bin/vitbar")"

for t in dark-pastel-neon catppuccin-mocha tokyo-night dark-pastels dark-pride challenger-deep github-dark-hc hardhacker; do
    ./mango/scripts/theme_apply.sh "$t" || exit 1
    . "./themes/$t.sh" || exit 1

    [ "$(readlink themes/active)" = "$t.sh" ] || exit 1

    grep -qx "background=${BG}${ALPHA_HEX}" fuzzel/fuzzel.ini || exit 1
    grep -qx "text=${FG}ff" fuzzel/fuzzel.ini || exit 1
    grep -qx "prompt=${ACCENT_PRIMARY}ff" fuzzel/fuzzel.ini || exit 1
    grep -qx "border=${ACCENT_FOCUS}ff" fuzzel/fuzzel.ini || exit 1
    grep -qx 'prompt="  "' fuzzel/fuzzel.ini || exit 1      # [main] intacto

    grep -qx "background-color=#${BG_ALT}${ALPHA_HEX}" mako/config || exit 1
    grep -qx "text-color=#${FG}" mako/config || exit 1
    grep -qx "border-color=#${ACCENT_CRIT}" mako/config || exit 1

    grep -qx "background=${BG_ALT}" foot/foot.ini || exit 1
    grep -qx "foreground=${FG}" foot/foot.ini || exit 1
    grep -qx "selection-background=${ACCENT_FOCUS}" foot/foot.ini || exit 1

    grep -qx "focus_color=0x${ACCENT_FOCUS}ff" mango/config.base.conf || exit 1
    grep -qx "split_color=0x${ACCENT_PRIMARY}ff" mango/config.base.conf || exit 1
    grep -qx "maximized_screen_color=0x${ACCENT_OK}ff" mango/config.base.conf || exit 1
    grep -q "bind=ALT,d,spawn,fuzzel" mango/config.base.conf || exit 1
    grep -q "layer_rule=animation_type_open:zoom,layer_name:fuzzel" mango/config.base.conf || exit 1

    grep -qx "gradient_color_1 = '#${ACCENT_OK}'" cava/config || exit 1
    grep -qx "gradient_color_6 = '#${ACCENT_PRIMARY}'" cava/config || exit 1
    grep -qx 'color_theme = "active"' btop/btop.conf || exit 1
    grep -qF "theme[main_bg]=\"#${BG_ALT}\"" btop/themes/active.theme || exit 1
    grep -qF -- "--base: #${BG_ALT};" startpage/index.html || exit 1

    grep -qx 'palette = "active"' starship/starship.toml || exit 1
    grep -qx "bg = \"#${BG_ALT}\"" starship/starship.toml || exit 1
    grep -qx "primary = \"#${ACCENT_PRIMARY}\"" starship/starship.toml || exit 1
    grep -qx "secondary = \"#${ACCENT_SECONDARY}\"" starship/starship.toml || exit 1
    grep -qx "ok = \"#${ACCENT_OK}\"" starship/starship.toml || exit 1
    grep -qx "focus = \"#${ACCENT_FOCUS}\"" starship/starship.toml || exit 1
    grep -qx "crit = \"#${ACCENT_CRIT}\"" starship/starship.toml || exit 1

    grep -qx "      \"keys\": \"#${ACCENT_PRIMARY}\"," fastfetch/config.jsonc || exit 1
    grep -qx "      \"separator\": \"#${ACCENT_SECONDARY}\"," fastfetch/config.jsonc || exit 1
    grep -qx "      \"title\": \"#${ACCENT_FOCUS}\"," fastfetch/config.jsonc || exit 1
    grep -qx "      \"output\": \"#${FG}\"" fastfetch/config.jsonc || exit 1

    grep -qx "color = \"#${ACCENT_PRIMARY}\"" clock-rs/conf.toml || exit 1
    grep -qx "bg = \"#${BG_ALT}\"" rcal/theme.toml || exit 1
    grep -qx "primary = \"#${ACCENT_PRIMARY}\"" rcal/theme.toml || exit 1
    grep -qx "danger = \"#${ACCENT_CRIT}\"" rcal/theme.toml || exit 1

    grep -qx "color_bg = ${BG}" vitbar/config || exit 1
    grep -qx "color_bg_alpha = ${ALPHA_DEC}" vitbar/config || exit 1
    grep -qx "color_surface = ${SURFACE}" vitbar/config || exit 1
    grep -qx "color_text = ${FG}" vitbar/config || exit 1
    grep -qx "color_subtext = ${FG_SUB}" vitbar/config || exit 1
    grep -qx "color_bright = ${FG_BRIGHT}" vitbar/config || exit 1
    grep -qx "color_primary = ${ACCENT_PRIMARY}" vitbar/config || exit 1
    grep -qx "color_secondary = ${ACCENT_SECONDARY}" vitbar/config || exit 1
    grep -qx "color_ok = ${ACCENT_OK}" vitbar/config || exit 1
    grep -qx "color_focus = ${ACCENT_FOCUS}" vitbar/config || exit 1
    grep -qx "color_crit = ${ACCENT_CRIT}" vitbar/config || exit 1

    echo "OK tema: $t"
done
./mango/scripts/theme_apply.sh dark-pastel-neon

[ "$(sha256sum vitbar/vitbar.c | cut -d' ' -f1)" = "$VITBAR_C_HASH" ] || exit 1
[ "$(stat -c %Y vitbar/vitbar.c)" = "$VITBAR_C_MTIME" ] || exit 1
[ "$(sha256sum "$HOME/.local/bin/vitbar" | cut -d' ' -f1)" = "$VITBAR_BIN_HASH" ] || exit 1
[ "$(stat -c %Y "$HOME/.local/bin/vitbar")" = "$VITBAR_BIN_MTIME" ] || exit 1
echo "OK vitbar.c y ~/.local/bin/vitbar sin cambios de hash ni mtime"
```

Recarga y validación de Mango en vivo:

```sh
~/.dotfiles_rebuild.sh
mmsg dispatch reload_config      # esperado: {"success":true}
makoctl reload
```

## Gate 4 - `install.sh` y symlinks

No ejecutar `install.sh` a ciegas en una sesión activa sin querer regenerar
configs; validar sintaxis, enlaces y equivalencia de config generada:

```sh
cd ~/my-config
bash -n install.sh || exit 1

check_link() {
    src="$1" dst="$2"
    [ -L "$dst" ] || { echo "FAIL no symlink: $dst"; return 1; }
    [ "$(readlink -f "$dst")" = "$(readlink -f "$src")" ] || {
        echo "FAIL destino: $dst -> $(readlink "$dst")"; return 1
    }
}

check_link mango/scripts ~/.config/mango/scripts
check_link waybar        ~/.config/waybar
check_link vitbar        ~/.config/vitbar
check_link rofi          ~/.config/rofi
check_link fuzzel        ~/.config/fuzzel
check_link mako          ~/.config/mako
check_link foot          ~/.config/foot
check_link startpage     ~/.config/startpage
check_link gtk/gtk-3.0   ~/.config/gtk-3.0
check_link gtk/gtk-4.0   ~/.config/gtk-4.0
check_link qt/qt5ct      ~/.config/qt5ct
check_link qt/qt6ct      ~/.config/qt6ct
check_link starship/starship.toml ~/.config/starship.toml
check_link btop/btop.conf ~/.config/btop/btop.conf
check_link btop/themes/catppuccin_mocha.theme ~/.config/btop/themes/catppuccin_mocha.theme
check_link btop/themes/active.theme ~/.config/btop/themes/active.theme
check_link cava/config   ~/.config/cava/config
echo "OK symlinks"

PROFILE=shore
[ "$(hostname)" = "shore" ] || PROFILE=high-end
{ cat "mango/profiles/$PROFILE.conf"; printf '\n'; cat mango/config.base.conf; } > /tmp/expected_mango.conf
cmp -s /tmp/expected_mango.conf ~/.config/mango/config.conf && echo "OK config mango"
```

Comprobación de permisos que `install.sh` debe garantizar:

```sh
cd ~/my-config
for f in mango/scripts/*.sh mango/scripts/wallpaperctl waybar/scripts/*.sh vitbar/scripts/*.sh install.sh make_share_zip.sh ~/.dotfiles_rebuild.sh; do
    [ -x "$f" ] || echo "FAIL no ejecutable: $f"
done
```

## Gate 5 - Estado de `DEPENDENCIAS.md` (usados vs documentados)

```sh
cd ~/my-config
echo "=== Paquetes/binarios documentados ==="
grep -oE '`[a-zA-Z0-9_.-]+`' DEPENDENCIAS.md | sort -u

echo "=== Binarios usados por configs y scripts ==="
for c in mango mmsg vitbar waybar rofi fuzzel mako makoctl foot footclient \
         btop cava playerctl swaybg grim slurp wl-copy wl-paste gh jq \
         xbps-install pavucontrol brightnessctl amixer pactl wpctl \
         kitty rsvg-convert magick notify-send zip waybar-module-music \
         alacritty brave-origin luciole micro cmatrix wf-recorder \
         cliphist starship qt5ct qt6ct; do
    command -v "$c" >/dev/null 2>&1 && printf 'OK      %s\n' "$c" || printf 'FALTA   %s\n' "$c"
done
```

**Estado tras P2-1 y mejoras posteriores:** todos los binarios anteriores están
documentados en `DEPENDENCIAS.md`; `cliphist`, `starship` y `qt5ct`/`qt6ct` son
opcionales hasta su instalación (sus configs y enlaces ya están listos), y el
resto de opcionales solo aplica al fallback `waybar` o a fondos `live`.

## Gate 6 - Higiene final antes de commitear

```sh
cd ~/my-config
git diff --check
git status --short
git diff --stat
# Confirmar que NO se tocaron archivos fuera de docs/sdd si la tarea era solo documentación:
git status --porcelain | grep '^ M' || true
```

Criterio de aprobación: todos los gates con salida `OK`/vacía en errores,
`mmsg dispatch reload_config` devuelve `{"success":true}`, y no hay
`cava` huérfano tras recargar `vitbar`.
