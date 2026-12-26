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
  rofi mako foot btop swaybg \
  grim slurp ImageMagick chafa fzf wl-clipboard
```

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
| `cava` | Visualizador de audio (salida raw ASCII hacia `vitbar`) |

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
| `ffmpeg` | Pruebas de audio y generación de tonos (`sine`) |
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

## Escritorio y utilidades

| Paquete / binario | Uso |
| --- | --- |
| `mangowc` | Compositor Wayland (build local) |
| `waybar` | Barra alternativa; `toggle_waybar.sh` alterna con `vitbar` |
| `rofi` | Lanzador y selector de fondos |
| `mako` | Notificaciones |
| `foot` | Terminal (`foot --server` en autostart) |
| `btop` | Monitor de recursos con tema Catppuccin Mocha |
| `swaybg` | Fondos de pantalla (vía scripts de Mango) |
| `wl-clipboard` | Portapapeles Wayland |
| `xorg-server-xwayland` | Compatibilidad con apps X11 |

## Captura, previsualización y diagnóstico

| Paquete / binario | Uso |
| --- | --- |
| `grim`, `slurp` | Capturas y selección de región |
| `ImageMagick` (`magick`) | Recortar/escalar capturas de prueba |
| `chafa` | Previsualización de miniaturas en `gophertube`/terminal |
| `fzf` | Búsqueda interactiva en `gophertube` |
| `xbps` (`xbps-install -un`) | Módulo de actualizaciones y `xbps-install -Su` |

## Verificación rápida

```sh
pactl get-sink-volume @DEFAULT_SINK@
wpctl get-volume @DEFAULT_AUDIO_SINK@
cat /sys/class/backlight/intel_backlight/brightness
xbps-install -un | wc -l
~/.local/bin/vitbar &
```
