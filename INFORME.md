# Informe técnico del repositorio `my-config`

**Fecha:** 28 de diciembre de 2026
**Ruta:** `/home/luis/my-config`
**Entorno:** Void Linux (`x86_64-musl`), Wayland, MangoWC, perfil `shore` (host `shore`)

Este documento describe el estado real del repositorio y de la configuración instalada:
herramientas, archivos, decisiones de diseño, atajos, scripts, estado de ejecución y
pendientes. Está pensado como referencia única para entender y mantener el rice.

---

## 1. Resumen general

El repositorio es un conjunto de dotfiles para un escritorio Wayland minimalista basado en
**MangoWC**. El tema activo es `dark-pastel-neon` (fondo `#0d0e14d9`, texto `#cdd6f4`,
acentos pastel lavender/cyan/mint/peach pink) con estética
**Hyper-Minimalist Neon Pastel Glassmorphism** y blur ligero del compositor;
`catppuccin-mocha` está disponible como segundo tema conmutable en caliente.

Piezas principales:

| Pieza | Rol actual |
| --- | --- |
| `mango/` | Configuración del compositor MangoWC, perfiles y scripts de escritorio |
| `vitbar/` | Barra lateral Wayland escrita en C (barra activa) |
| `waybar/` | Barra lateral alternativa (fallback) |
| `fuzzel/` | Lanzador principal (`drun` y menús `--dmenu`) |
| `rofi/` | Selector visual de fondos (`wallpaper.rasi`) y fallback `--dmenu` |
| `mako/` | Notificaciones |
| `foot/` | Terminal |
| `btop/` | Monitor de recursos con tema `active.theme` |
| `cava/` | Visualizador de audio |
| `startpage/` | Página de inicio local para el navegador |
| `wallpapers/` | Semillas de fondos estáticos, SVG y animados |
| `install.sh` | Instalador de enlaces, config de Mango, fondos y vitbar |
| `make_share_zip.sh` | Empaquetado ZIP sin compresión para compartir |

---

## 2. Estado actual del repositorio

### Cambios locales sin commitear

Modificados:

- `DEPENDENCIAS.md`
- `btop/btop.conf` (cambios locales del usuario)
- `foot/foot.ini`
- `install.sh`
- `mako/config`
- `mango/config.base.conf`
- `rofi/config.rasi`
- `rofi/wallpaper.rasi`
- `vitbar/README.md`
- `vitbar/config`
- `vitbar/vitbar.c`

Sin trackear:

- `fuzzel/`
- `mango/scripts/mako_watchdog.sh`
- `mango/scripts/theme_apply.sh`
- `themes/`
- `vitbar/.rpi/`
- `vitbar/scripts/`

> No se ha hecho commit. Los cambios locales de `btop/btop.conf`, `vitbar/.rpi/` y
> `mako_watchdog.sh` se conservan tal cual.

### Diferencia local de `btop/btop.conf`

- `terminal_sync = false`
- `shown_boxes = "mem net proc cpu"`
- `nvml_measure_pcie_speeds = false`

### Procesos observados

En ejecución: `mango` (PID 1065), `autostart.sh`, `mako_watchdog.sh`, `mako` y `vitbar`
(PID 9045; el PID cambia al reiniciar). `fuzzel` ya está instalado en el sistema
(`/usr/bin/fuzzel`, versión `1.15.1`) aunque no estaba ejecutándose durante la inspección.

---

## 3. Estructura del repositorio

```text
my-config/
├── DEPENDENCIAS.md
├── INFORME.md                  (este informe)
├── install.sh
├── make_share_zip.sh
├── dotfiles_texto.zip
├── btop/
│   ├── btop.conf
│   └── themes/catppuccin_mocha.theme
├── cava/config
├── foot/foot.ini
├── fuzzel/fuzzel.ini
├── mako/config
├── mango/
│   ├── config.base.conf
│   ├── profiles/{shore,high-end}.conf
│   └── scripts/
│       ├── autostart.sh
│       ├── mako_watchdog.sh
│       ├── scratchpad_hub.sh
│       ├── screenshot.sh
│       ├── theme_apply.sh
│       ├── toggle_waybar.sh
│       ├── wallpaper_selector.sh
│       └── wallpaperctl
├── themes/
│   ├── active -> dark-pastel-neon.sh
│   ├── dark-pastel-neon.sh
│   ├── catppuccin-mocha.sh
├── rofi/{config.rasi,wallpaper.rasi}
├── startpage/index.html
├── vitbar/
│   ├── vitbar.c
│   ├── config
│   ├── cava.conf
│   ├── Makefile
│   ├── README.md
│   ├── protocols/
│   ├── scripts/{marquee,volume,brightness,updates,github_contrib}.sh
│   └── .rpi/                  (untracked)
├── wallpapers/
│   ├── README.md
│   ├── images/catppuccin/*.png
│   ├── live/{matrix,tempest,weathr}/{wallpaper.toml,preview.png}
│   └── svg/*.svg
└── waybar/
    ├── config.jsonc
    ├── style.css
    └── scripts/{apt_check,net,spark}.sh
```

---

## 4. Instalación (`install.sh`)

`install.sh` es idempotente y hace lo siguiente:

1. Detecta el perfil según hostname:
   - `shore` → perfil `shore` (bajo recursos).
   - cualquier otro → perfil `high-end`.
2. Genera `~/.config/mango/config.conf` concatenando
   `mango/profiles/<perfil>.conf` + `mango/config.base.conf`.
3. Crea `~/.dotfiles_rebuild.sh` para regenerar la config de Mango en caliente.
4. Crea enlaces simbólicos en `~/.config`:
   - `mango/scripts`, `waybar`, `vitbar`, `rofi`, `fuzzel`, `mako`, `foot`,
     `startpage`, `gtk/gtk-3.0`, `gtk/gtk-4.0`, `qt/qt5ct`, `qt/qt6ct`,
     `starship/starship.toml`, `btop/themes/catppuccin_mocha.theme`,
     `btop/themes/active.theme`, `btop/btop.conf`, `cava/config`.
   - `~/.bashrc -> bash/bashrc` y `~/.zshrc -> zsh/zshrc`.
5. Prepara `~/Wallpapers/{images,live}` copiando semillas del repo y migrando fondos
   antiguos desde `~/Pictures/Wallpapers` a `images/migradas/` sin borrar originales.
6. Da permisos de ejecución a scripts de Mango, Waybar, vitbar e instaladores.
7. Compila e instala `vitbar` en `~/.local/bin/vitbar`; si no puede compilar, usa el
   binario precompilado del repo.
8. No recarga Mango automáticamente: hay que reiniciar sesión o recargar (`SUPER+r`).

Convención de backups: lo que exista como archivo/directorio real (no symlink) se copia a
`~/.config/backup_pre_dotfiles/` antes de reemplazarlo.

---

## 4.1 Sistema de temas (`themes/` + `theme_apply.sh`)

Tema activo: `themes/active -> dark-pastel-neon.sh`. Ocho temas disponibles:
`dark-pastel-neon`, `catppuccin-mocha` y `tokyo-night` (acentos blue/cyan/green/purple/red
distintos para validar que ningún destino queda con colores fijos), más cinco
derivados de esquemas de terminal (`dark-pastels` de Konsole, `dark-pride` de
kitty-themes, `challenger-deep` y `hardhacker` de Alacritty, y `github-dark-hc`
de github-theme-contrib para alto contraste). Los hexadecimales se extrajeron
de los archivos raw de origen; el mapeo y las excepciones están documentados en
`docs/sdd/01-theme-system-spec.md`. Cada tema es
un `.sh` POSIX con variables `RRGGBB` sin `#`:

- `THEME_NAME`, `THEME_VARIANT`
- `BG`, `BG_ALT`, `SURFACE`, `ALPHA_HEX`, `ALPHA_DEC`
- `FG`, `FG_SUB`, `FG_BRIGHT`
- `ACCENT_PRIMARY`, `ACCENT_SECONDARY`, `ACCENT_OK`, `ACCENT_FOCUS`, `ACCENT_CRIT`

Aplicar un tema:

```sh
~/.config/mango/scripts/theme_apply.sh              # reaplica el activo
~/.config/mango/scripts/theme_apply.sh catppuccin-mocha
~/.config/mango/scripts/theme_apply.sh tokyo-night
~/.config/mango/scripts/theme_apply.sh dark-pastels
~/.config/mango/scripts/theme_apply.sh dark-pride
~/.config/mango/scripts/theme_apply.sh challenger-deep
~/.config/mango/scripts/theme_apply.sh github-dark-hc
~/.config/mango/scripts/theme_apply.sh hardhacker
~/.config/mango/scripts/theme_apply.sh dark-pastel-neon
```

`ALT+t` (`theme_menu.sh`) lista los ocho temas automáticamente.

`theme_apply.sh` valida los hex, actualiza `themes/active`, aplica la paleta a
`fuzzel/fuzzel.ini`, `mako/config`, `foot/foot.ini`,
`mango/config.base.conf`, `rofi/config.rasi`, `rofi/wallpaper.rasi`,
`cava/config`, `btop/themes/active.theme`, `startpage/index.html`,
`starship/starship.toml` (`[palettes.active]`), `fastfetch/config.jsonc`
(`display.color`), `clock-rs/conf.toml` (`general.color`) y `rcal/theme.toml`
(`[themes.catppuccin_mocha]`), y actualiza las claves `color_*`
de `vitbar/config` (recarga en caliente con `pkill -HUP -x vitbar`, sin parchear C
ni recompilar); recarga mako y MangoWC y notifica. `waybar/style.css` y los archivos GTK/Qt conservan su paleta propia como fallback.

---

## 5. Compositor MangoWC

### 5.1 Perfiles

| Ajuste | `shore` (actual) | `high-end` |
| --- | --- | --- |
| `blur` / `blur_layer` | `1` / `1` | `1` / `1` |
| `blur_params_num_passes` | `1` | (perfil alto) |
| `shadows` | `0` | `1` |
| `border_radius` | `6` | `10` |
| `focused_opacity` / `unfocused_opacity` | `1.0` / `1.0` | `0.98` / `0.92` |
| Animación open/close | `slide` / `slide` | `zoom` / `slide` |
| Duraciones | 140–180 ms | 150–350 ms |

> Nota: el perfil `shore` activa blur ligero de 1 pasada (`blur=1`, `blur_layer=1`,
> `blur_optimized=1`, `blur_params_num_passes=1`) para probar el glass de `vitbar` en
> la Canaima (4 GB RAM). En reposo, tras activar blur: `mango` ≈ 27,6 MB RSS y
> `vitbar` ≈ 15,8 MB RSS (2,7 MB anónimos; el resto son librerías/fuentes y SHM).

### 5.2 Ajustes base destacados (`mango/config.base.conf`)

- Layout: scroller con proporción 0.8, master factor 0.55, `new_is_master=1`.
- Huecos: internos 5 px, externos 10 px.
- Teclado latinoamericano: `xkb_rules_layout=latam`.
- Trackpad con tap-to-click, drag lock y desactivación al escribir.
- Cursor `Layan-cursors` (cambio local añadido), tamaño 24.
- Colores de foco: `focus_color=#f5c2e7`, `split_color=#cba6f7`,
  `drop_color=#89dceb`, `maximized_screen_color=#a6e3a1`.
- Autostart: `exec_once=~/.config/mango/scripts/autostart.sh`.
- Reglas de capa: animación `zoom` para `rofi` y `fuzzel`.

### 5.3 Atajos de teclado

Espacios y ventanas:

| Atajo | Acción |
| --- | --- |
| `SUPER + flechas` | Moverse entre ventanas por dirección |
| `SUPER + Tab` | Overview |
| `SUPER + Prior/Next` | Escritorio anterior/siguiente (`viewtoleft`/`viewtoright`) |
| `SUPER + 1..9` | Ir al tag 1..9 |
| `SUPER + SHIFT + flechas` | Intercambiar ventana en el layout |
| `SUPER + SHIFT + 1..9` | Mover ventana al tag 1..9 |
| `SUPER + CTRL + flechas` | Redimensionar ventana (40 px) |
| `SUPER + ALT + flechas` | Mover ventana flotante (40 px) |
| `SUPER + n` | Cambiar layout |
| `SUPER + g` | Alternar gaps |
| `SUPER + plus/minus` | Aumentar/disminuir gaps |
| `SUPER + r` | Reconstruir config y recargar Mango |

Ratón con `SUPER`: arrastrar izquierdo mueve, derecho redimensiona. Botón central sin
modificador maximiza. Rueda con `SUPER` cambia de escritorio ocupado.

Acciones y aplicaciones:

| Atajo | Acción |
| --- | --- |
| `ALT + Tab` | Siguiente ventana en el stack |
| `ALT + q` / `ALT + F4` | Cerrar ventana |
| `ALT + SHIFT + Escape` | Salir de Mango |
| `ALT + Return` | `footclient` |
| `ALT + SHIFT + Return` | `alacritty` |
| `SUPER + ALT + Return` | `kitty` |
| `ALT + d` | **fuzzel** (lanzador por defecto) |
| `ALT + t` | Cambiar tema activo (`theme_menu.sh`) |
| `ALT + h` | Ayuda de atajos (`keybinds_help.sh`) |
| `ALT + b` | Brave con `startpage/index.html` |
| `ALT + e` | `luciole` |
| `ALT + m` | `footclient -e micro` |
| `ALT + w` | Alternar vitbar/waybar (`toggle_waybar.sh`) |
| `ALT + p` | Selector de fondos (`wallpaper_selector.sh`) |
| `ALT + SHIFT + p` | Alternar fondo animado `live:matrix` |
| `ALT + c` | Panel rápido (`scratchpad_hub.sh`) |
| `SUPER + SHIFT + s` | Captura de región |
| `Print` | Captura de pantalla completa |
| `SHIFT + Print` | Captura de ventana |
| `SUPER + Print` | Grabar/detener pantalla completa (`screen_record.sh`, `wf-recorder` / H.264) |
| `ALT + v` | Historial del portapapeles (`clipboard_menu.sh`) |

Estados de ventana: `ALT+Space` flotante, `ALT+f` pantalla completa, `ALT+SHIFT+f`
fake-fullscreen, `ALT+a` maximizado, `ALT+z` scratchpad.

### 5.4 Autostart (`mango/scripts/autostart.sh`)

- Lanza `foot --server` si no está.
- Lanza `mako_watchdog.sh` (mantiene mako vivo cada 5 s).
- Lanza `pipewire`, `wireplumber` y `pipewire-pulse` si faltan.
- Lanza `vitbar` (o `waybar` si vitbar no existe).
- Ejecuta `wallpaperctl restore` para restaurar el fondo guardado (estático, animado o
  rotación).

---

## 6. vitbar (barra principal)

### 6.1 Arquitectura

- C puro sobre `wlr-layer-shell`, `pixman`, `fcft`, `fontconfig` y `wl_shm`.
- Namespace layer-shell: `vitbar`.
- Sin subprocesos por segundo para módulos nativos; los módulos asíncronos usan jobs con
  pipes no bloqueantes.
- Compilación: `make -C vitbar`; instalación: `make -C vitbar install PREFIX="$HOME/.local"`.
- Config por defecto embebida en `vitbar.c`, sobrescrita por `~/.config/vitbar/config`.
- Recarga: `pkill -HUP -x vitbar`; mostrar/ocultar: `pkill -USR1 -x vitbar`.
- Auto-oculta módulos sin hardware/datos (batería, backlight, etc.).

### 6.2 Geometría y estética

Config actual (`vitbar/config`):

- Ancho lógico `170`, márgenes: top 12, right 10, bottom 12, left 12.
- Padding vertical 12; margen de cápsula 10; gap 8.
- Radios: barra 14, cápsula 12, continuo 12.
- `reserve_space = 1`: reserva el ancho de barra en layer-shell; las ventanas empiezan
  desplazadas por `width + margin`.
- Fuente `JetBrainsMono Nerd Font`; tamaños 9/10/32.
- Fondo `rgba(13,14,20,0.85)` (`#0D0E14D9`), pensado para blur del compositor.
- Paleta:
  - Lavender `#CBA6F7`
  - Cyan `#89DCEB`
  - Mint `#A6E3A1`
  - Peach Pink `#F5C2E7`
  - Muted Slate `#313244`
  - Texto `#CDD6F4` / subtexto `#BAC2DE`
  - Off-white `#E8EBF7`

### 6.3 Módulos y orden

| Grupo | Módulos |
| --- | --- |
| Top | `launcher`, `clock`, `workspaces`, `music`, `cava` |
| Center | `cpu`, `ram`, `updates`, `net`, `github` |
| Bottom | `volume`, `backlight`, `battery` |

Detalles:

- **launcher**: icono minimalista; clic abre `fuzzel`; clic derecho abre el
  selector de fondos.
- **clock**: fecha pequeña en lavender y hora grande ultra-fina con halo.
- **workspaces**: fila `1..5` obtenida con `mmsg get all-tags`; tag activo con cápsula y
  glow lavender.
- **music**: marquee propio en C con `playerctl`; `Artista - Título`; clic
  play/pause, clic derecho siguiente, rueda anterior/siguiente.
- **cava**: lanzado con `sh -c` usando `vitbar/cava.conf`; barras simétricas cyan con
  línea guía. El proceso se mata por grupo (`kill(-pid)`) al salir o recargar.
- **cpu / ram**: datos de `/proc`; clic abre `btop` en `footclient`.
- **updates**: `vitbar/scripts/updates.sh count`, multi-distro (xbps, apt, pacman, dnf,
  zypper, apk); clic abre actualización en terminal.
- **net**: RX/TX con sparklines; datos de `/proc/net/dev`.
- **github**: matriz **4×7** (28 días) de contribuciones. Se adapta al rectángulo real del
  módulo (`aw = w - 2*pad_x`, `ah = h - 2*pad_y`), celdas `aw/7` × `ah/4`, punto al 55 %
  de la celda con clamp `3*S..8*S`, y se centra horizontal y verticalmente. Datos desde
  `vitbar/scripts/github_contrib.sh` con caché y TTL.
- **volume / backlight**: `−` + barra + `+`; interacción por clic/rueda. Volumen usa
  `amixer -M` como primera opción, luego `pactl`, luego `wpctl`; brillo escribe directo
  en `/sys/class/backlight` con fallback a `brightnessctl`.
- **battery**: porcentaje y estado de carga; se oculta si no hay batería.

### 6.4 Intervalos y comandos

- `interval_metrics = 1`, `interval_music = 2`, `interval_volume = 2`,
  `interval_updates = 3600`, `interval_workspaces = 1`, `interval_github = 1800`.
- Comandos configurables: `cava_cmd`, `music_cmd`, `volume_cmd`, `updates_cmd`,
  `workspaces_cmd`, `github_cmd`.
- Cava usa `cava -p ~/.config/vitbar/cava.conf` con 14 barras.

### 6.5 Scripts auxiliares

| Script | Función |
| --- | --- |
| `vitbar/scripts/volume.sh` | `{up|down|toggle|mute|get}`; `amixer -M` → `pactl` → `wpctl`; paso configurable con `VOLUME_STEP` (5 %) |
| `vitbar/scripts/brightness.sh` | `{up|down|get}`; `brightnessctl` → sysfs; `BACKLIGHT_STEP` (5 %) |
| `vitbar/scripts/updates.sh` | `[count|list]`; detecta gestor por distro |
| `vitbar/scripts/github_contrib.sh` | 28 niveles 0..4 vía `gh api graphql` + `jq` + `awk`; caché `~/.cache/vitbar/github.txt`; TTL `VITBAR_GITHUB_TTL` (1800 s); usuario `GITHUB_USER` o `gh api user` cacheado en `github_user.txt` |
| `vitbar/scripts/marquee.sh` | Marquee standalone opcional (la barra ya tiene marquee nativo) |

Notas de GitHub: si faltan `gh`/`jq` o falla la consulta, usa la caché previa o 28 ceros.
Los niveles se asignan por conteo: 0→0, 1–2→1, 3–5→2, 6–9→3, ≥10→4.

---

## 7. fuzzel y rofi (lanzadores)

### 7.1 fuzzel (lanzador por defecto)

- Config: `fuzzel/fuzzel.ini`, enlazada a `~/.config/fuzzel`.
- `ALT+d` ejecuta `fuzzel`; `vitbar/config:launcher_click`, `scratchpad_hub.sh`
  y el clic del lanzador de Waybar también usan `fuzzel`.
- Menús `--dmenu`: `theme_menu.sh`, `keybinds_help.sh` y `scratchpad_hub.sh`
  (con fallback a `rofi -dmenu` si `fuzzel` no está instalado).
- `layer_rule` en Mango: animación `zoom` igual que rofi.
- Tema: fondo `0d0e14d9`, texto `cdd6f4`, prompt lavender `cba6f7`, selección peach pink
  `f5c2e7d9`, borde `f5c2e7`, radio 14, radio de selección 8.
- Opciones: fuente JetBrainsMono Nerd Font 11, `width=38`, `lines=8`, iconos Mignon-pastel,
  terminal `foot`, `match-mode=fzf`, `namespace=fuzzel`, `anchor=center`,
  `match-counter=yes`, `exit-on-keyboard-focus-loss=yes`.
- Estado: **instalado** (`fuzzel 1.15.1`) y elegido como lanzador principal
  (Opción A de `P1-2`); se eliminó el atajo duplicado `SUPER+Space`.

### 7.2 rofi (solo selector de fondos)

- `ALT+p` → `wallpaper_selector.sh` con `rofi/wallpaper.rasi`: cuadrícula de dos
  columnas y miniaturas, borde cyan `#89dceb`, radio 16.
- `rofi/config.rasi`: tema pastel con fondo `#1e1e2ed9`, borde peach pink `#f5c2e7`,
  radio 12, selección peach pink, iconos activados, fuente JetBrains Mono/FiraCode Nerd;
  se mantiene únicamente como fallback de los menús `--dmenu`.

---

## 8. Waybar (barra alternativa)

Se activa si vitbar no está disponible o con `ALT+w` (`toggle_waybar.sh`). Mantiene la
estética Catppuccin Mocha original, no el rediseño glassmorphism.

- `waybar/config.jsonc`: barra izquierda de 170 px; grupos top/center/bottom.
- Módulos: `custom/launcher`, `clock`, `cava`, `custom/music`
  (`waybar-module-music`), `custom/cpu`/`custom/ram` (`spark.sh`), `custom/apt`
  (`apt_check.sh`), `custom/net` (`net.sh`), `backlight`, `pulseaudio`, `battery`.
- `waybar/style.css`: cápsulas con gradientes pastel, bordes redondeados y tipografía
  JetBrains Mono.
- `waybar/scripts/apt_check.sh`: cuenta actualizaciones con `apt-get` (heredado de una
  configuración Debian/Ubuntu; en Void no refleja `xbps`, por lo que el módulo APT de
  Waybar no es fiable aquí). Usa caché `/tmp/waybar_apt_cache` y lock
  `/tmp/waybar_apt_update.lock`.
- `spark.sh`: sparkline CPU/RAM/red desde `/proc`; estado en
  `${XDG_RUNTIME_DIR:-/tmp}/waybar-spark-*`.
- `net.sh`: RX/TX con bloques Unicode; estado en `waybar-net-state`.
- En Waybar el clic del lanzador abre `fuzzel`.

---

## 9. Fondos de pantalla (`wallpaperctl` + selector)

### 9.1 Estructura

- `~/Wallpapers/images/`: imágenes por categorías (`catppuccin/`, `migradas/`); admite
  `png`, `jpg`, `jpeg`, `webp`, `svg`, `gif`, `bmp`, `tif`/`tiff`, `avif`, `jxl`,
  `heic` y vídeos `webm`, `mp4`, `mkv`, `mov`, `m4v`, `avi`.
- `~/Wallpapers/live/`: fondos animados con `wallpaper.toml` y `preview.png`
  (`matrix`, `tempest`, `weathr`).
- Semillas en repo: `wallpapers/images/`, `wallpapers/live/`, `wallpapers/svg/`.
- Estado: `~/.local/state/wallpaper/state.json` y `favorites`.
- Caché: `~/.cache/wallpapers/` para SVG convertidos y `~/.cache/current_wallpaper`.

### 9.2 `wallpaperctl` (Python 3, sin dependencias externas)

Subcomandos:

- `set <imagen|live:nombre[:variante]> [--dry-run]`
- `toggle <live:nombre[:variante]>`
- `favorite [id] --add|--remove|--toggle|--list`
- `list --kind images|live|variants|favorites [--name N] [--source CAT] [--format tsv|json]`
- `validate [rutas]`
- `rotate start --source all|favorites|<categoría> --interval 1m|5m|10m|30m|1h --order shuffle|sequential`
- `rotate stop|next|status`
- `stop`, `restore`

Comportamiento:

- Fondos estáticos con `swaybg -i <archivo> -m fill`.
- SVG y formatos no nativos de `swaybg` (p. ej. `webp`) convertidos a PNG en caché
  con `rsvg-convert`, `magick` o `convert`; miniaturas de rofi cacheadas en
  `~/.cache/wallpapers/thumbs/`.
- Vídeos con `mpvpaper` si está en `PATH`; si falta, `ffmpeg` extrae un fotograma
  y se aplica con `swaybg`.
- Fondos animados se ejecutan con `kitty +kitten panel --edge=background
  --class=bg-wallpaper` y `env -u ...` para limpiar variables (p. ej. `NO_COLOR`).
- Rotación mediante proceso demonio `wallpaperctl _rotate_loop`, PID y estado guardados.
- `restore` reanuda rotación, relanza fondo animado o aplica el último estático.
- Manifiesto TOML: `schema=1`, `name`, `runtime` (`kitty-panel|swaybg|command`),
  `command` como argv, `requires`, `unset`, `env`, `preview`/`icon` y `[variants.*]`.

### 9.3 Selector (`wallpaper_selector.sh`, `ALT+p`)

Menú con rofi (`rofi/wallpaper.rasi`) con tema de iconos `Mignon-pastel`
(iconos propios en `rofi/icons/` para acciones que no cubre el tema) y
navegación por categorías:

- Imágenes por categoría (con miniatura en caché).
- Favoritos (marcados con `★ ` en la lista).
- Rotación automática (activar/detener, origen, intervalo, orden).
- Fondos animados y variantes (también con `★ ` si son favoritos).
- Fondo estático.
- `Alt+m` marca/desmarca favoritos sin cerrar el menú.
- `-mesg` en Imágenes/categorías, Favoritos y Fondos animados muestra
  `Enter: aplicar  |  Alt+m: marcar/quitar favorito  |  Esc: volver/salir`.
- Todas las miniaturas se generan bajo demanda con `magick` en
  `~/.cache/wallpapers/thumbs/` (clave por ruta + comprobación de `mtime`,
  se reutilizan si el archivo no cambió); `list` entrega siempre la miniatura
  para imágenes y vídeos, evitando que rofi cargue originales enormes.
- `ALT+SHIFT+p` alterna directamente `live:matrix`.

---

## 10. Notificaciones (`mako`)

Config `mako/config`:

- Fondo `#1e1e2ed9`, texto `#cdd6f4`, borde `#cba6f7`, radio 12.
- Posición arriba a la derecha, margen 12, padding 10; ancho 360, alto 120,
  máximo 5 visibles, iconos 48 px, timeout 4000 ms.
- Urgencias: low cyan, normal lavender, critical rojo `#f38ba8` sin timeout.
- `mako_watchdog.sh` lo relanza si muere.

---

## 11. Terminal (`foot`)

`foot/foot.ini`:

- Fuente Fira Code 10, padding 10×10, `dpi-aware=no`.
- Selección al portapapeles, cursor beam con parpadeo, scrollback 5000 líneas.
- Paleta Catppuccin Mocha: fondo `1e1e2e`, texto `cdd6f4`, selección peach pink.
- `foot --server` se inicia en autostart para `footclient`.

---

## 12. btop y cava

- **btop**: tema activo `btop/themes/active.theme` (enlazado en `~/.config/btop/themes/`,
  derivado de `themes/active`), truecolor, gráficas braille, `update_ms=1500`, proceso
  ordenado por memoria. Ajustes locales: `terminal_sync=false`, cajas `mem net proc cpu`,
  sin medición PCIe NVIDIA.
- **cava**:
  - `cava/config` para uso en terminal: 30 fps, 6 colores degradados desde la paleta
    activa (`#a6e3a1 → #89dceb → #cba6f7 → #f5c2e7 → #f38ba8 → #cba6f7`), entrada PipeWire
    automática.
  - `vitbar/cava.conf`: salida raw ASCII por stdout (`bars=14`, rango 8) para que vitbar
    dibuje las barras con pixman.
  - **Nota de depuración**: `vitbar/config:cava_cmd` apunta explícitamente a
    `/usr/bin/cava` (paquete `cava-1.0.0_1`, compilado con `pipewire`). El binario
    local `~/.local/bin/cava` precede en `PATH` pero fue compilado sin soporte
    `pipewire` y fallaba al arrancar con `Error loading config. cava was built
    without 'pipewire' input support` (stderr descartado por vitbar), dejando las
    barras quietas sin proceso `cava` hijo. Fijar la ruta absoluta resuelve el
    problema sin borrar el binario local.

---

## 13. Página de inicio (`startpage`)

`startpage/index.html` es una página local con estética Catppuccin Mocha: fondo `#1e1e2e`
con degradados radiales, reloj grande, tipografía JetBrains Mono y variables de color
para el resto de la interfaz. Se abre con `ALT+b` en Brave (`brave-origin`) apuntando a
`file:///home/luis/.config/startpage/index.html`.

---

## 14. Utilidades y shortcuts de escritorio

- **Capturas** (`screenshot.sh`): región con `slurp` + `grim` + `wl-copy`; ventana
  completa usando geometría de `mmsg get focusing-client` + `jq`; notifica con
  `notify-send`.
- **Grabación de pantalla completa** (`screen_record.sh`, `SUPER+Print`): prefiere
  `wf-recorder` (`wlr-screencopy` directo, 30 fps reales) con
  `-c libx264 -preset ultrafast -crf 28 -threads 2`; si no está instalado, cae a
  `grim -t jpeg -q 80 -` → `ffmpeg` (`image2pipe` + H.264, 15 fps) en
  `~/Videos/grabaciones/AAAAmmdd-HHMMSS.mp4`. Sin demonio en reposo; detener
  cierra limpiamente el MP4. Overrides: `RECORD_FPS`, `RECORD_SLEEP`,
  `RECORD_JPEG_QUALITY`, `RECORD_CODEC`.

  Medición a 30 fps objetivo en `shore` (1024×600, 2 núcleos, 4 GB RAM,
  `libx264 ultrafast crf=28 threads=2`, 5 s):

  | Backend | FPS reales | CPU grabador | RSS grabador (media/pico) | CPU `mango` | RSS `mango` |
  | --- | --- | --- | --- | --- | --- |
  | `wf-recorder` (`wlr-screencopy`) | **30,0** (219/7,3 s) | 1,94 s (24 % de 1 núcleo) | 57 / 62 MB | 0,11 s | +12 MB |
  | `grim` jpeg + `ffmpeg` | ~15 (129/4,3 s en 8,7 s) | 2,50 s (29 %) | 47 / 71 MB | 0,99 s | +2,3 MB |
  | `grim` ppm + `ffmpeg` | ~17 (148/4,9 s en 8,5 s) | 3,05 s (36 %) | 61 / 63 MB | 1,10 s | ~0 MB |

  `wf-recorder` está instalado (`0.6.0`) y activo por defecto; sin él, el script
  cae automáticamente a `grim`+`ffmpeg`.
- **Historial del portapapeles** (`ALT+v` → `clipboard_menu.sh`, script POSIX):
  `cliphist list | fuzzel --dmenu --prompt='Portapapeles > ' | cliphist decode | wl-copy`
  (fallback `rofi -dmenu`). `autostart.sh` arranca los watchers
  `wl-paste --type text|image --watch cliphist store` con deduplicación por `pgrep`
  si `cliphist` está instalado.
- **Panel rápido** (`scratchpad_hub.sh`): menú fuzzel `--dmenu` (fallback rofi) con btop,
  cava, `luciole`, limpiar notificaciones con `makoctl dismiss -a`.
- **Alternar barra** (`toggle_waybar.sh`): `SIGUSR1` a vitbar/waybar o arranca una.
- **Portapapeles**: `wl-copy` / `wl-clipboard`.
- **Teclado**: layout `latam`.

### 14.1 Coherencia GTK / Qt / iconos / cursores y `starship`

- `gtk/gtk-3.0/settings.ini` y `gtk/gtk-4.0/settings.ini`: tema oscuro
  (`Adwaita-dark`, `gtk-application-prefer-dark-theme=1`), iconos
  `Mignon-pastel`, cursor `Layan-cursors` tamaño 24 y fuente
  `JetBrainsMono Nerd Font 10`.
- `qt/qt5ct/qt5ct.conf` y `qt/qt6ct/qt6ct.conf`: `style=Fusion`, paleta oscura
  derivada de `dark-pastel-neon`, iconos `Mignon-pastel` y la misma fuente.
- `Mignon-pastel` (`~/.local/share/icons/Mignon-pastel`, `Name=Mignon pastel` en
  `index.theme`) proviene de `igorfmoraes/Mignon-icon-theme` y también se aplica
  en `fuzzel/fuzzel.ini` (`icon-theme=Mignon-pastel`). `install.sh` clona el repo
  en `~/.local/share/icons/Mignon-icon-theme` y ejecuta su `install.sh` de forma
  no interactiva si falta el tema, para que la configuración sea reproducible.
- `mango/scripts/autostart.sh` exporta `XCURSOR_THEME=Layan-cursors`,
  `XCURSOR_SIZE=24` y `QT_QPA_PLATFORMTHEME=qt5ct` para apps lanzadas desde el
  autostart; `mango/config.base.conf` mantiene `cursor_theme=Layan-cursors` y
  `cursor_size=24`.
- `starship/starship.toml`: prompt de dos líneas (`┌─` arriba, `└─ ❯` abajo con
  `❯` verde en éxito y rojo en error), `fish_style_pwd_dir_length=1` y
  `read_only=" "` en `[directory]`, `right_format="$time"` (reloj `HH:MM:SS`),
  `hostname` solo en SSH, `git_branch` + `git_status` (staged/modified/untracked/
  stashed/ahead/behind), runtimes `python`/`nodejs`/`golang`/`rust`, `jobs` y
  `cmd_duration` (`min_time=2000`); `aws`, `kubernetes` y `terraform`
  desactivados. Todo referencia `[palettes.active]`, actualizado por
  `theme_apply.sh`, y se mantiene `palette="active"` (`scan_timeout=10`,
  `command_timeout=50`). Activación manual en Bash:
  `eval "$(starship init bash)"`; en Zsh ya la hace `zsh/zshrc` al final
  (`eval "$(starship init zsh)"`).
- `install.sh` enlaza `gtk/gtk-3.0`, `gtk/gtk-4.0`, `qt/qt5ct`, `qt/qt6ct`,
  `starship/starship.toml`, `bash/bashrc`, `bash/bash_profile`, `zsh/zshrc` y
  `zsh/zprofile` en sus rutas de usuario con respaldo en
  `~/.config/backup_pre_dotfiles/`.

### 14.2 Shell: Zsh ligero + Starship, Bash limpio

- `zsh/zshrc` → `~/.zshrc`: sin Oh My Zsh ni frameworks; historial persistente
  (`~/.zsh_history`, `HISTSIZE=5000`, `SAVEHIST=5000`, `share_history`,
  `hist_ignore_dups`, `hist_ignore_space`), `autoload -Uz compinit && compinit`
  con `zstyle ':completion:*' menu select`, `zmodload zsh/complist` y
  `zstyle ':completion:*:default' list-colors ${(s.:.)LS_COLORS}` con
  `LS_COLORS` básico coherente con `ls --color=auto`,
  `PATH="$HOME/.local/bin:$HOME/.opencode/bin:$PATH"`, aliases `ls`/`la`/`grep`,
  carga condicional de `zsh-autosuggestions` (0.7.1) y
  `zsh-syntax-highlighting` (0.8.0) desde `/usr/share/zsh/plugins/`, y
  `eval "$(starship init zsh)"` al final.
- `zsh/zprofile` → `~/.zprofile` y `bash/bash_profile` → `~/.bash_profile`:
  entorno de sesión Wayland heredado (`XDG_RUNTIME_DIR`, D-Bus/AT-SPI2,
  auto-arranque de MangoWC en `tty2`, `WLR_DRM_NO_MODIFIERS=1`), para que
  cambiar el shell por defecto no rompa la sesión ni los portales.
- `bash/bashrc` → `~/.bashrc`: interactivo y usable (`[[ $- != *i* ]] && return`,
  `PATH="$HOME/.local/bin:$HOME/.opencode/bin:$PATH"`, `bash_completion`,
  aliases `ls`/`grep`); se retiraron `ble.sh` y Oh My Bash para no romper
  scripts. Respaldo del original en `~/.bashrc.bak` y
  `~/.config/backup_pre_dotfiles/.bashrc.pre_install`; el `.bash_profile`
  previo está en `~/.bash_profile.bak` y
  `~/.config/backup_pre_dotfiles/.bash_profile.pre_install`.
- Instalados: `starship` 1.28.0, `zsh` 5.9.3, `zsh-autosuggestions` 0.7.1 y
  `zsh-syntax-highlighting` 0.8.0. Shell por defecto: `/usr/bin/zsh`
  (`chsh -s "$(command -v zsh)"` ya aplicado).

### 14.3 `fastfetch` personalizado

- `fastfetch/config.jsonc` → `~/.config/fastfetch/config.jsonc`: estructura
  recortada (`Title`, `OS`, `Kernel`, `Uptime`, `Packages`,
  `Shell`, `WM Theme`, `CPU`, `Memory`, `Swap`, `Disk`,
  `Local IP`, `Locale`, `Break`, `Colors`); excluye `Separator`, `Host`,
  `Theme`, `Icons`, `Font`, `Cursor`, `TerminalFont`, `GPU`, `Display`,
  `Window Manager` y `Terminal`. Título `luis@shore` sin línea debajo, separador ` │ `, `display.key.type="both"` (ligaduras Nerd
  Font + etiqueta, `key.width=21`) y `display.color` sincronizada por
  `theme_apply.sh` con la paleta activa.
- `fastfetch/logo.jpg` → `~/.config/fastfetch/logo.jpg`: copia de respaldo de
  `/home/luis/Pictures/fastshore.jpg` versionada en el repo.
- `fastfetch/fastfetch.sh` → `~/.local/bin/fastfetch`: detecta soporte de
  imágenes por `$TERM`/variables de entorno y usa `--logo-type sixel` (foot),
  `kitty` o `iterm` con `--logo-width 28`; si no hay soporte, cae a
  `fastfetch --logo linux` (Tux ASCII puro). Cualquier argumento pasado a
  `fastfetch` (p. ej. `--logo none`) tiene prioridad sobre el wrapper.
- `┌─~ └─ ❯` no lo imprime `fastfetch`: es el prompt de Starship; para
  copiar/capturar solo la salida, usa `PS1='' fastfetch`.

### 14.4 Reloj y calendario (`clock-rs` + `rcal`)

- `vitbar/config`: `clock_click = footclient -e $HOME/.local/bin/clock-rs` y
  `clock_right = footclient -e $HOME/.local/bin/rcal`. En `vitbar.c`, el módulo `clock` separa
  la zona superior (fecha) de la inferior (hora): clic en la fecha abre
  `rcal`, clic en la hora abre `clock-rs`; clic derecho abre `rcal`. El
  binario se reinstala con `make -C vitbar install PREFIX="$HOME/.local"`.
- `clock-rs/conf.toml` → `~/.config/clock-rs/conf.toml`: reloj centrado, colon
  parpadeante, `fmt = "%A, %d %b %Y"` y `color` sincronizado con
  `ACCENT_PRIMARY` por `theme_apply.sh`.
- `rcal/theme.toml` → `~/.config/rcal/theme.toml`: `active_theme =
  "catppuccin_mocha"` con overrides de `[themes.catppuccin_mocha]`
  sincronizados por `theme_apply.sh`. Los datos de rcal viven en
  `~/.local/share/rcal/rcal.db`.
- `vitbar/config`: `cava_click = footclient -e $HOME/.local/bin/kew` abre
  `kew` (reproductor de música TUI, con MPRIS para `playerctl`) al pulsar las
  barras de sonido del módulo `cava`; el clic en el título/controles de música
  sigue usando `playerctl`.
- Binarios instalados en `~/.local/bin/clock-rs` (`cargo install --locked
  --root "$HOME/.local" clock-rs`) y `~/.local/bin/rcal` (`cargo build
  --release` desde `eeyees/rcal`); ambos compilados para
  `x86_64-unknown-linux-musl`.

---

## 15. Herramientas y dependencias

### 15.1 Compilación / sistema

`base-devel`, `pkg-config`, `git`, `pixman-devel`, `wayland-devel`,
`wayland-protocols`, `fcft-devel`, `fontconfig-devel`.

### 15.2 Runtime de escritorio

| Herramienta | Uso |
| --- | --- |
| `mangowc`, `mmsg` | Compositor y control IPC (tags, recarga, ventana enfocada) |
| `vitbar` (local) | Barra principal |
| `waybar` | Barra alternativa |
| `rofi` | Selector visual de fondos y fallback `--dmenu` |
| `fuzzel` | Lanzador principal (`drun` y menús `--dmenu`) |
| `mako`, `makoctl` | Notificaciones |
| `foot`, `footclient` | Terminal |
| `kitty` | Fondos animados con panel y terminal alternativa |
| `btop`, `cava` | Monitor y visualizador |
| `swaybg` | Fondos estáticos |
| `pipewire`, `wireplumber`, `pipewire-pulse` | Audio |
| `pactl`, `wpctl`, `amixer`, `pavucontrol` | Control de volumen |
| `brightnessctl`, sysfs backlight | Brillo |
| `playerctl`, `mpv`, `mpv-mpris`, `ffmpeg` | Música y MPRIS |
| `grim`, `slurp`, `wl-clipboard`, `wf-recorder` | Capturas, portapapeles y grabación nativa (`wlr-screencopy`) |
| `ImageMagick`/`magick`, `rsvg-convert` | Conversión de imágenes/SVG |
| `jq`, `gh` | GitHub (módulo de contribuciones) |
| `xbps` (`xbps-install -un`, `-Su`) | Actualizaciones en Void |
| `chafa`, `fzf`, `gophertube` | Utilidades opcionales de terminal/música |
| `notify-send`, `libnotify` | Notificaciones de scripts |
| `zip` | Empaquetado (`make_share_zip.sh`) |

### 15.3 Estado de binarios comprobado

Presentes en el sistema: `mango`, `mmsg`, `vitbar`, `waybar`, `rofi`, `fuzzel`,
`mako`, `foot`, `btop`, `cava`, `playerctl`, `swaybg`, `grim`, `slurp`, `wl-copy`,
`gh`, `jq`, `xbps-install`, `pavucontrol`, `brightnessctl`, `amixer`, `pactl`,
`wpctl`, `wf-recorder` (0.6.0, backend por defecto de `screen_record.sh`),
`cliphist` (0.7.0), `qt5ct`/`qt6ct`, `starship` (1.28.0), `zsh` (5.9.3),
`zsh-autosuggestions` (0.7.1) y `zsh-syntax-highlighting` (0.8.0).
Sin pendientes de instalación para el rice principal.

> `DEPENDENCIAS.md` documenta todos los binarios anteriores, incluidos `fuzzel`,
> `kitty`, `rsvg-convert`, `notify-send`/`libnotify`, `zip`, `waybar-module-music`,
> `alacritty`, `brave-origin`, `luciole`, `micro`, `cmatrix` y `wf-recorder`,
> marcando los opcionales y los exclusivos del fallback `waybar`.

---

## 16. Configuración instalada y enlaces

Enlaces en `~/.config` (gestionados por `install.sh`):

- `~/.config/vitbar -> /home/luis/my-config/vitbar`
- `~/.config/mango/scripts -> /home/luis/my-config/mango/scripts`
- `~/.config/waybar -> /home/luis/my-config/waybar`
- `~/.config/rofi -> /home/luis/my-config/rofi`
- `~/.config/fuzzel -> /home/luis/my-config/fuzzel`
- `~/.config/mako -> /home/luis/my-config/mako`
- `~/.config/foot -> /home/luis/my-config/foot`
- `~/.config/startpage -> /home/luis/my-config/startpage`
- `~/.config/starship.toml -> /home/luis/my-config/starship/starship.toml`
- `~/.bashrc -> /home/luis/my-config/bash/bashrc`
- `~/.zshrc -> /home/luis/my-config/zsh/zshrc`
- `~/.config/btop/btop.conf`, `themes/catppuccin_mocha.theme` y `themes/active.theme`
- `~/.config/cava/config`

Archivos generados/estado:

- `~/.config/mango/config.conf`: perfil + base (6.2 KB actualmente).
- `~/.local/bin/vitbar`: binario instalado.
- `~/.dotfiles_rebuild.sh`: regenera config de Mango.
- `~/.local/state/wallpaper/state.json`, `favorites`, `rotation.log`.
- `~/.cache/vitbar/github.txt`, `github_user.txt`.
- `~/.cache/wallpapers/`, `~/.cache/current_wallpaper`.

---

## 17. Verificación rápida

```sh
# Config de Mango y bindings
grep -nE 'bind=.*(rofi|fuzzel)|layer_name:(rofi|fuzzel)' ~/.config/mango/config.conf

# vitbar
pgrep -af vitbar
pkill -HUP -x vitbar        # recargar config
pkill -USR1 -x vitbar       # mostrar/ocultar

# Workspaces y GitHub
mmsg get all-tags
~/.config/vitbar/scripts/github_contrib.sh

# Audio / brillo / actualizaciones
pactl get-sink-volume @DEFAULT_SINK@
wpctl get-volume @DEFAULT_AUDIO_SINK@
~/.config/vitbar/scripts/brightness.sh get
~/.config/vitbar/scripts/updates.sh count

# Fondos
~/.config/mango/scripts/wallpaperctl rotate status
~/.config/mango/scripts/wallpaperctl validate

# Música
playerctl -l
playerctl metadata --format '{{status}}|{{artist}}|{{title}}'

# Fuzzel
fuzzel --version
```

---

## 18. Observaciones y pendientes

1. **Lanzador (P1-2 cerrada)**: `fuzzel` gana como lanzador principal (`ALT+d`,
   `vitbar`, panel rápido y Waybar); `rofi` queda solo en `wallpaper_selector.sh`
   por su cuadrícula de miniaturas y como fallback `--dmenu`. `layer_rule` mantiene
   `zoom` para ambos.
2. **Blur ligero en `shore` (P2-2)**: activado `blur=1`, `blur_layer=1`,
   `blur_optimized=1`, `blur_params_num_passes=1`. En reposo: `mango` ≈ 27,6 MB RSS y
   `vitbar` ≈ 15,8 MB RSS (2,7 MB anónimos).
3. **Waybar desactualizada en un punto**: `apt_check.sh` usa APT (no xbps); el módulo
   de música requiere `waybar-module-music`. El lanzador de Waybar ya abre `fuzzel`.
4. **DEPENDENCIAS.md (P2-1 cerrada)**: documentados `fuzzel`, `kitty`, `rsvg-convert`,
   `libnotify` (`notify-send`), `zip`, `waybar-module-music`, `alacritty`,
   `brave-origin`, `luciole`, `micro` y `cmatrix`, con opcionales marcados.
5. **Historial de commit**: `0f875f5` agrupa SDD, sistema de temas en caliente,
   fuzzel, blur y grabación de pantalla; esta tanda de mejoras queda sin commitear
   para revisión. `vitbar/.rpi/` está en `.gitignore`.
6. **`vitbar/config` y defaults de C**: los valores por defecto de `vitbar.c` coinciden
   con la config actual salvo comandos de volumen/brillo y `launcher_click`, que en config
   apuntan a los scripts y a `fuzzel`, y en los defaults siguen siendo inline. El archivo
   de config manda al cargarse.
7. **`dotfiles_texto.zip`**: es un artefacto generado por `make_share_zip.sh`; conviene
   regenerarlo si se comparte el repo tras los últimos cambios.
8. **SDD**: `docs/sdd/00..04` y los gates reflejan el estado final (`P0`..`P2-2`)
   más el bloque de portapapeles, GTK/Qt, `starship`, `Mignon-pastel` y los
   ocho temas.
   `grep -c '^bind=' mango/config.base.conf` = **69**.
9. **Dependencias instaladas**: `starship` 1.28.0, `cliphist`, `qt5ct`/`qt6ct`,
   `zsh` 5.9.3, `zsh-autosuggestions` y `zsh-syntax-highlighting` están
   instalados; `zsh` es el shell por defecto (`/usr/bin/zsh`) y `bash` queda
   usable con `~/.opencode/bin` en `PATH` y `bash_completion`.
