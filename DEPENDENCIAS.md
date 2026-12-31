# Dependencias

Lista viva de paquetes y herramientas usadas por este rice en Void Linux
(`x86_64-musl`). Se irá ampliando con todo lo que se vaya incorporando.

## Instalación rápida

```sh
sudo xbps-install -Sy \
  base-devel pkg-config git \
  pixman-devel wayland-devel wayland-protocols fcft-devel fontconfig-devel \
  pipewire wireplumber pulseaudio-utils alsa-utils pavucontrol brightnessctl \
  cava playerctl mpv mpv-mpris ffmpeg \
  fuzzel rofi mako foot btop swaybg \
  grim slurp ImageMagick chafa fzf wl-clipboard gh jq librsvg libnotify zip \
  wf-recorder cliphist starship zsh zsh-autosuggestions zsh-syntax-highlighting
```

`fuzzel` es el lanzador principal (`ALT+d`, clic en `vitbar`, panel rápido y menús
`--dmenu`); `rofi` se conserva para el selector de fondos (`rofi/wallpaper.rasi`) y
como fallback de los menús `--dmenu`. El resto de paquetes de la sección
[Aplicaciones y opcionales](#aplicaciones-y-opcionales) no son necesarios para el
arranque del rice.

## Vitbar (compilación y ejecución)

| Paquete | Uso |
| --- | --- |
| `base-devel`, `pkg-config` | `gcc`, `make` y detección de librerías |
| `pixman-devel` | Dibujo de cápsulas, barras y texto en `vitbar` |
| `wayland-devel`, `wayland-protocols` | Cliente Wayland, `wlr-layer-shell` y `xdg-output` |
| `fcft-devel` | Render de fuentes (arrastra `tllist` y `libutf8proc-devel`) |
| `fontconfig-devel` | Resolución de fuentes del sistema |
| `git` | Gestión del repositorio |

```sh
make -C vitbar
make -C vitbar install PREFIX="$HOME/.local"
```

## Audio, volumen y brillo

| Paquete / binario | Uso |
| --- | --- |
| `pipewire` (`pipewire`, `pipewire-pulse`, `pw-play`, `pw-record`) | Servidor de audio real y utilidades |
| `wireplumber` (`wireplumber`, `wpctl`) | Sesión/gestión de dispositivos PipeWire |
| `pulseaudio-utils` (`pactl`, `parec`) | Control y lectura de volumen vía compatibilidad Pulse |
| `alsa-utils` (`amixer`) | Fallback de volumen por ALSA |
| `pavucontrol` | Clic en el módulo de volumen de `vitbar` |
| `brightnessctl` | Fallback de brillo; `vitbar` escribe directo en `/sys/class/backlight` |
| `cava` | Visualizador de audio (salida raw ASCII hacia `vitbar`; `vitbar/config` fija `/usr/bin/cava` por requerir soporte `pipewire`) |

El usuario debe pertenecer al grupo `video` para escribir el brillo por sysfs:

```sh
sudo usermod -aG video "$USER"
```

`mango/scripts/autostart.sh` arranca `pipewire`, `wireplumber` y
`pipewire-pulse` si no están corriendo.

## Música y reproducción

| Paquete / binario | Uso |
| --- | --- |
| `playerctl` | Lectura de estado/metadatos MPRIS para el módulo de música |
| `mpv` | Reproductor usado por `gophertube` |
| `mpv-mpris` | Plugin que expone `mpv` por MPRIS |
| `ffmpeg` | Fallback de grabación (`screen_record.sh`), pruebas de audio (`sine`) y miniaturas/pósteres de vídeos en `wallpaperctl` |
| `gophertube` (`/usr/local/bin/gophertube`) | Front-end de YouTube sobre `mpv` + `fzf` + `chafa` |

`mpv` necesita el plugin MPRIS enlazado en su configuración de usuario
(por ejemplo para que `gophertube` aparezca en `vitbar`):

```sh
mkdir -p "$HOME/.config/mpv/scripts"
ln -sf /usr/lib/mpv-mpris/mpris.so "$HOME/.config/mpv/scripts/mpris.so"
```

Comprobar la sesión:

```sh
playerctl -l
playerctl metadata --format '{{status}}|{{artist}}|{{title}}'
```

## Workspaces y GitHub (vitbar)

| Paquete / binario | Uso |
| --- | --- |
| `mmsg` (MangoWC) | `mmsg get all-tags` para el módulo de workspaces |
| `gh` | Consulta GraphQL de contribuciones y login del usuario |
| `jq` | Procesado del JSON de contribuciones en `scripts/github_contrib.sh` |

Los scripts auxiliares viven en `vitbar/scripts/` (`marquee.sh`,
`volume.sh`, `brightness.sh`, `updates.sh`, `github_contrib.sh`). La
caché de GitHub queda en `~/.cache/vitbar/github.txt` (TTL por defecto
1800 s, configurable con `VITBAR_GITHUB_TTL`).

## Escritorio y utilidades

| Paquete / binario | Uso |
| --- | --- |
| `mangowc` (`mango`, `mmsg`) | Compositor Wayland y control IPC |
| `waybar` | Barra alternativa; `toggle_waybar.sh` alterna con `vitbar` |
| `rofi` | Selector visual de fondos (`wallpaper_selector.sh` + `rofi/wallpaper.rasi`) y fallback `--dmenu` |
| `fuzzel` | Lanzador principal (`ALT+d`, `vitbar/config:launcher_click`, `scratchpad_hub.sh`, menús `--dmenu`) |
| `mako` (`makoctl`) | Notificaciones y control de éstas |
| `foot` (`footclient`) | Terminal (`foot --server` en autostart) |
| `btop` | Monitor de recursos con tema `active.theme` |
| `swaybg` | Fondos de pantalla (vía scripts de Mango) |
| `wl-clipboard` (`wl-copy`, `wl-paste`) | Portapapeles Wayland y watchers de historial |
| `cliphist` | Historial del portapapeles (`ALT+v` → `clipboard_menu.sh`, watchers en `autostart.sh`) |
| `starship` | Prompt de 2 líneas (`┌─`/`└─ ❯`) con `[palettes.active]` sincronizada por `theme_apply.sh`, reloj en `right_format` y módulos git/runtimes nativos |
| `fastfetch` | Info del sistema con `fastfetch/config.jsonc` (13.º destino de `theme_apply.sh`) y `fastfetch/fastfetch.sh` (logo `logo.jpg` por sixel/kitty; fallback `--logo linux`) |
| `clock-rs` | Reloj grande en terminal (`~/.local/bin/clock-rs`, instalado con `cargo install --locked --root "$HOME/.local" clock-rs`); se abre al pulsar la hora del reloj de `vitbar` y su color se sincroniza en `clock-rs/conf.toml` (14.º destino) |
| `rcal` | Calendario TUI en Rust (`~/.local/bin/rcal`, compilado con `cargo build --release` desde `eeyees/rcal`); se abre al pulsar la fecha del reloj de `vitbar` o con clic derecho; su tema está en `rcal/theme.toml` (15.º destino) |
| `kew` | Reproductor de música TUI en C (`~/.local/bin/kew`, compilado con `make PREFIX="$HOME/.local"` desde `ravachol/kew`; deps `chafa-devel fftw-devel opus-devel opusfile-devel libvorbis-devel libogg-devel taglib-devel gdk-pixbuf-devel faad2-devel`); se abre al pulsar las barras de sonido (`cava`) de `vitbar`; implementa MPRIS para `playerctl`/título |
| `zsh` | Shell interactivo ligero (`zsh/zshrc`, sin Oh My Zsh) |
| `zsh-autosuggestions` | Sugerencias de historial en Zsh (`/usr/share/zsh/plugins/zsh-autosuggestions/`) |
| `zsh-syntax-highlighting` | Resaltado de sintaxis en Zsh (`/usr/share/zsh/plugins/zsh-syntax-highlighting/`) |
| `xorg-server-xwayland` | Compatibilidad con apps X11 |
| `xbps` (`xbps-install`, `xbps-install -un`) | Gestor de paquetes y módulo de actualizaciones |

## Captura, previsualización y diagnóstico

| Paquete / binario | Uso |
| --- | --- |
| `grim`, `slurp` | Capturas y selección de región; `grim` también hace de fallback de grabación |
| `wf-recorder` | Grabación nativa de pantalla por `wlr-screencopy` (preferida por `screen_record.sh`) |
| `ImageMagick` (`magick`) | Recortar/escalar capturas de prueba, convertir fondos (`webp`/SVG) y miniaturas de rofi en `wallpaperctl` |
| `chafa` | Previsualización de miniaturas en `gophertube`/terminal |
| `fzf` | Búsqueda interactiva en `gophertube` |
| `xbps` (`xbps-install -un`) | Módulo de actualizaciones y `xbps-install -Su` |

## Shell (Zsh + Starship, Bash limpio)

- `zsh/zshrc` → `~/.zshrc`: historial persistente, `compinit` con `menu select`,
  `zmodload zsh/complist` + `zstyle ':completion:*:default' list-colors` con
  `LS_COLORS` coherente, PATH (`~/.local/bin` + `~/.opencode/bin`), aliases
  básicos, plugins y `eval "$(starship init zsh)"`.
- `zsh/zprofile` → `~/.zprofile` y `bash/bash_profile` → `~/.bash_profile`:
  entorno de sesión Wayland (`XDG_RUNTIME_DIR`, D-Bus/AT-SPI2, arranque de
  MangoWC en `tty2`, `WLR_DRM_NO_MODIFIERS=1`), versionado con respaldo en
  `~/.config/backup_pre_dotfiles/`.
- `bash/bashrc` → `~/.bashrc`: mínimo e interactivo, sin Oh My Bash ni `ble.sh`,
  para no romper scripts heredados. Respaldo previo en `~/.bashrc.bak` y en
  `~/.config/backup_pre_dotfiles/`.
- `starship/starship.toml` → `~/.config/starship.toml` (paleta activa del tema).
- `fastfetch/config.jsonc` → `~/.config/fastfetch/config.jsonc`,
  `fastfetch/logo.jpg` → `~/.config/fastfetch/logo.jpg` (respaldo del logo) y
  `fastfetch/fastfetch.sh` → `~/.local/bin/fastfetch`: usa `logo.jpg` por
  sixel (foot) / kitty (kitty, wezterm) / iTerm cuando la terminal soporta
  imágenes, y `--logo linux` puro en caso contrario.

Instalación de Zsh y plugins (ya instalados en el sistema):

```sh
sudo xbps-install -Sy zsh zsh-autosuggestions zsh-syntax-highlighting
```

## GTK / Qt / iconos y cursores

| Paquete / recurso | Uso |
| --- | --- |
| `adwaita-icon-theme` (`Adwaita-dark`) | Tema GTK oscuro y fallback de iconos |
| `Mignon-pastel` (`~/.local/share/icons/Mignon-pastel`, desde `igorfmoraes/Mignon-icon-theme`) | Iconos pastel aplicados en `gtk/gtk-3.0/settings.ini`, `gtk/gtk-4.0/settings.ini`, `qt/qt5ct/qt5ct.conf`, `qt/qt6ct/qt6ct.conf`, `fuzzel/fuzzel.ini` y el selector de fondos (`rofi -icon-theme Mignon-pastel`); `install.sh` clona e instala el tema automáticamente |
| `Layan-cursors` (`~/.icons/Layan-cursors`) | Cursor Wayland/XWayland y GTK; `XCURSOR_THEME=Layan-cursors`, `XCURSOR_SIZE=24` exportados en `autostart.sh` |
| `JetBrainsMono Nerd Font` | Fuente de GTK, Qt y `vitbar` |
| `font-firacode` (`Fira Code`) | Fuente por defecto de las terminales gráficas (`foot/foot.ini`, `kitty/kitty.conf` y `alacritty/alacritty.toml`) |
| `qt5ct`, `qt6ct` | Opcionales: herramientas de tema Qt; `QT_QPA_PLATFORMTHEME=qt5ct` se exporta en `autostart.sh` y se leen `qt/qt5ct/qt5ct.conf` / `qt/qt6ct/qt6ct.conf` |

`install.sh` enlaza `gtk/gtk-3.0`, `gtk/gtk-4.0`, `qt/qt5ct`, `qt/qt6ct` y
`starship/starship.toml` en `~/.config` con respaldo en
`~/.config/backup_pre_dotfiles/`.

## Aplicaciones y opcionales

| Paquete / binario | Estado | Uso |
| --- | --- | --- |
| `kitty` | Opcional (fondos animados) | `kitty +kitten panel` para fondos `live:*` en `wallpaperctl` y terminal alternativa (`SUPER+ALT+Return`) |
| `mpvpaper` | Opcional (fondos de vídeo) | Reproduce `webm`/`mp4`/`mkv` de `~/Wallpapers/images` como fondo animado; si falta, `wallpaperctl` usa un fotograma fijo con `swaybg` (extrae el fotograma con `ffmpeg`) |
| `librsvg` (`rsvg-convert`) | Opcional (fondos SVG) | Convierte SVG a PNG en `mango/scripts/wallpaperctl` (fallback `magick`/`convert`) |
| `libnotify` (`notify-send`) | Opcional | Notificaciones de `screenshot.sh`, `theme_apply.sh` y `wallpaperctl`; tolera ausencia |
| `zip` | Opcional | Empaquetado de `make_share_zip.sh` (`dotfiles_texto.zip`) |
| `waybar-module-music` | Solo fallback `waybar` | Módulo `custom/music` de `waybar/config.jsonc` |
| `alacritty` | Opcional | Terminal alternativa (`ALT+SHIFT+Return`) |
| `brave-origin` | Opcional | Navegador de `ALT+b` con `startpage/index.html` |
| `luciole` | Opcional | Gestor de archivos (`ALT+e` y `scratchpad_hub.sh`) |
| `micro` | Opcional | Editor en `footclient -e micro` (`ALT+m`) |
| `cmatrix` | Opcional (fondo `live:matrix`) | Animación del fondo `live:matrix` (`wallpapers/live/matrix/wallpaper.toml`) |
| `weathr`, `tempest` | Opcional (fondos `live:*`) | Animaciones de `wallpapers/live/weathr` y `wallpapers/live/tempest` |

## Verificación rápida

```sh
pactl get-sink-volume @DEFAULT_SINK@
wpctl get-volume @DEFAULT_AUDIO_SINK@
cat /sys/class/backlight/intel_backlight/brightness
xbps-install -un | wc -l
~/.local/bin/vitbar &
```
