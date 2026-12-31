# 00 - Arquitectura actual de `my-config`

## 1. Stack verificado

| Capa | Tecnología / binario | Estado |
| --- | --- | --- |
| Sistema | Void Linux `x86_64-musl`, `xbps` | Activo |
| Sesión Wayland | `mangowc` (`/usr/bin/mango`), IPC `mmsg` | Activo |
| Compositor perfiles | `mango/profiles/shore.conf` + `mango/profiles/high-end.conf` + `mango/config.base.conf` -> `~/.config/mango/config.conf` | `shore` activo (hostname `shore`) |
| Barra principal | `vitbar` (C11, `wlr-layer-shell`, `pixman`, `fcft`, `wl_shm`), namespace `vitbar` | Activo (`~/.local/bin/vitbar`) |
| Barra alternativa | `waybar` (`waybar/config.jsonc`, `waybar/style.css`) | Fallback (`ALT+w`, `toggle_waybar.sh`) |
| Lanzador por defecto | `fuzzel` (`fuzzel/fuzzel.ini`, `namespace=fuzzel`) | Activo (`ALT+d`, clic launcher vitbar) |
| Menús `--dmenu` | `fuzzel --dmenu` con fallback `rofi -dmenu` | Activo (`theme_menu.sh`, `keybinds_help.sh`, `scratchpad_hub.sh`) |
| Selector de fondos | `rofi` + `rofi/wallpaper.rasi` + `mango/scripts/wallpaper_selector.sh` | Activo (`ALT+p`) |
| Notificaciones | `mako` + `makoctl` + `mango/scripts/mako_watchdog.sh` | Activo |
| Terminal | `foot --server` / `footclient` (`foot/foot.ini`) | Activo |
| Monitor / audio | `btop` (`btop/themes/active.theme`), `cava` (raw ASCII) | Activos |
| Fondos | `mango/scripts/wallpaperctl` (Python 3 + `tomllib`), `swaybg`, `kitty +kitten panel` | Activo |
| Temas | `themes/active -> dark-pastel-neon.sh` + `mango/scripts/theme_apply.sh` | Activo |

## 2. Perfil `shore` vs `high-end`

Hostname `shore` selecciona automáticamente `shore` en `install.sh` y en
`~/.dotfiles_rebuild.sh`. El perfil está diseñado para una máquina con **4 GB RAM**:

| Parámetro | `shore` (activo) | `high-end` |
| --- | --- | --- |
| `blur`, `blur_layer`, `blur_optimized` | `1`, `1`, `1` | `1`, `1`, `1` |
| Parámetros blur | 1 pasada (`blur_params_num_passes=1`) | 2 pasadas, radio 6, ruido 0.02 |
| `shadows`, `layer_shadows` | `0`, `0` | `1`, `1` |
| `border_radius` | `6` | `10` |
| `focused_opacity`, `unfocused_opacity` | `1.0`, `1.0` | `0.98`, `0.92` |
| Animación apertura/cierre | `slide` / `slide` | `zoom` / `slide` |
| Duraciones | 140–180 ms | 150–350 ms |

El perfil `shore` activa blur ligero de 1 pasada; el efecto glass de `vitbar` se
apoya en el fondo translúcido `#0D0E14D9` definido en `vitbar/config`.

## 3. Diagrama de capas

```text
  [ /proc, /proc/net/dev, /sys/class/backlight, /sys/class/power_supply ]
                                  |
  [ Pipewire / Wireplumber / pipewire-pulse | foot --server | mako_watchdog.sh ]
                                  |
  +-------------------------------------------------------------------------+
  | MangoWC (mango + mmsg)  ~/.config/mango/config.conf                     |
  |   profiles/<shore|high-end>.conf + config.base.conf                     |
  |   autostart.sh -> foot, audio, vitbar|waybar, wallpaperctl restore      |
  +-------------------------------------------------------------------------+
        |                    |                         |                  |
        v                    v                         v                  v
  [ layer shell ]      [ overlay ]              [ overlay ]        [ notifications ]
  vitbar (ACTIVA)      fuzzel (ALT+d,           rofi                  mako
  waybar (FALLBACK)    --dmenu,                 (ALT+p wallpaper.rasi, (makoctl reload)
  namespace=vitbar     namespace=fuzzel)        fallback --dmenu)
        |                    |                         |
        +----------+---------+-------------------------+
                   v
  [ Apps ] foot/footclient, btop, cava, micro, luciole, brave-origin+startpage
                   |
                   v
  [ Fondos ] wallpaperctl -> swaybg (estático) | kitty +kitten panel (live)
             wallpaper_selector.sh (rofi) | wallpaperctl rotate (demonio opcional)
                   |
                   v
  [ Temas ] themes/active -> theme_apply.sh
            -> fuzzel.ini | mako/config | foot.ini | mango/config.base.conf
            -> rofi/*.rasi | cava/config | btop/themes/active.theme | startpage
            -> vitbar/config (SIGHUP, sin recompilar) | rebuild + mmsg reload
```

## 4. Piezas activas, fallback y transición

| Pieza | Clasificación | Evidencia |
| --- | --- | --- |
| `vitbar` | Activa | `autostart.sh` la lanza; `~/.local/bin/vitbar` instalado |
| `waybar` | Fallback | `toggle_waybar.sh`, `vitbar` ausente o `ALT+w` |
| `rofi` | Activa (fondos) | `wallpaper_selector.sh` + `rofi/wallpaper.rasi`; fallback `--dmenu` |
| `fuzzel` | Activa (principal) | `ALT+d`, `launcher_click`, `scratchpad_hub.sh`, `layer_rule` zoom |
| `theme_apply.sh` | Activa, completa | Aplica 15 destinos; `vitbar/config` + `SIGHUP` sin recompilar C |
| `wallpaperctl` | Activa | `restore` en autostart, `ALT+SHIFT+p`, selector `ALT+p` |
| `mako_watchdog.sh` | Activa | `autostart.sh` la arranca; comprueba cada 5 s |
| `waybar/scripts/apt_check.sh` | Heredada / no fiable en Void | Usa `apt-get`, no `xbps` |

## 5. Presupuesto de diseño

1. **Nativo y ligero**: `vitbar` dibuja en C con `pixman` + `fcft` sobre `wl_shm`;
   CPU/RAM/red salen de `/proc`, brillo y batería de `/sys`.
2. **Sin scripts por segundo**: módulos nativos en C; jobs con pipes no bloqueantes
   para `music`, `volume`, `updates`, `workspaces` y `github`. Cava duerme tras
   3 s (`sleep_timer = 3`) y se mata por grupo al salir/recargar vitbar.
3. **POSIX `sh` donde importa**: `theme_apply.sh` y `vitbar/scripts/*.sh` son
   `#!/bin/sh` o `#!/usr/bin/env sh`. Los scripts heredados de Mango/Waybar e
   `install.sh` siguen siendo `#!/usr/bin/env bash` (arrays, process substitution).
4. **Cero demonios innecesarios en reposo**: solo `foot --server`, PipeWire y el
   watchdog de mako (bucle de 5 s). La rotación de fondos y los fondos `live`
   solo existen si el usuario los activa; el estado se guarda en
   `~/.local/state/wallpaper/state.json`.
5. **Caché y TTL**: contribuciones GitHub en `~/.cache/vitbar/github.txt` con
   `VITBAR_GITHUB_TTL=1800`; actualizaciones cada 3600 s; SVG y formatos no
   nativos de `swaybg` convertidos y miniaturas de rofi en `~/.cache/wallpapers/`.
6. **Un solo archivo por tema**: `themes/<nombre>.sh` define la paleta; el
   symlink `themes/active` decide la paleta vigente.

## 6. Estado real del árbol (verificado)

- Modificados sin commit: `DEPENDENCIAS.md`, `btop/btop.conf`, `cava/config`,
  `foot/foot.ini`, `install.sh`, `mako/config`, `mango/config.base.conf`,
  `mango/profiles/shore.conf`, `rofi/config.rasi`, `rofi/wallpaper.rasi`,
  `startpage/index.html`, `vitbar/README.md`, `vitbar/config`, `vitbar/vitbar.c`,
  `waybar/config.jsonc`.
- Untracked: `INFORME.md`, `btop/themes/active.theme`, `docs/`, `fuzzel/`,
  `mango/scripts/keybinds_help.sh`, `mango/scripts/mako_watchdog.sh`,
  `mango/scripts/theme_apply.sh`, `mango/scripts/theme_menu.sh`, `themes/`,
  `vitbar/.rpi/`, `vitbar/scripts/`.
- `docs/sdd/` es documentación de especificación; no modifica runtime.

Comando de verificación rápida del estado:

```sh
cd ~/my-config
git status --short
grep -c '^bind=' mango/config.base.conf              # 69
readlink themes/active                               # dark-pastel-neon.sh
pgrep -af 'vitbar|mango|mako|mako_watchdog'
```
