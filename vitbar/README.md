# vitbar

Barra Wayland ligera escrita en C, inspirada en la arquitectura de
[`dwlb`](https://github.com/kolunmi/dwlb): `wlr-layer-shell` + `pixman` +
`fcft` + `wl_shm`, sin scripts por segundo para los módulos nativos.

Reemplaza la configuración vertical de Waybar con una estética
Hyper-Minimalist Neon Pastel Glassmorphism: barra izquierda de 170 px,
fondo translúcido `rgba(13,14,20,0.85)` con blur del compositor, acentos
pastel neón (lavender, cyan, mint, peach pink), tipografía ultra-fina y
módulos sueltos sin cápsulas pesadas. El blur se activa en el perfil de
Mango (`blur_layer = 1`) para el namespace `vitbar`.

## Módulos

- **Nativos (C)**: `launcher`, `clock`, `cava`, `cpu`, `ram`, `net`,
  `backlight`, `battery`. CPU/RAM/red salen de `/proc`; brillo y batería
  de `/sys`. Si no hay batería o backlight el módulo se oculta solo.
- **Asíncronos (jobs con pipe no bloqueante)**: `music` (`playerctl`),
  `volume` (`amixer -M`/`pactl`/`wpctl`), `updates` (script multi-distro),
  `workspaces` (`mmsg get all-tags` de MangoWC) y `github` (contribuciones
  en caché, matriz 4x7 de puntos pastel).
- **Reloj**: fecha pequeña en lavender y hora grande ultra-thin con halo
  suave; launcher minimalista arriba. Clic en la fecha (arriba) abre `rcal`
  (calendario) y clic en la hora (abajo) abre `clock-rs` (reloj grande);
  clic derecho abre `rcal` (`clock_click` / `clock_right` en `config`).
- **Workspaces**: fila `1 2 3 4 5`; el tag activo va en cápsula con borde
  y glow lavender, el resto tenue.
- **Música**: cápsula fina con icono `♫` y marquee continuo de
  `Artista - Título`; sin música queda sólo el icono tenue.
- **Cava**: histograma simétrico de barras redondeadas cyan con línea
  guía inferior; en reposo quedan barras mínimas sobre la guía.
- **CPU / RAM / Actualizaciones / Red**: etiqueta + valor, barras
  ultra-finas (cyan/mint), pastilla rosa `Al día` o número, y RX/TX con
  mini sparklines cyan/lavender.
- **Controles**: `volume` y `backlight` muestran `−` + barra fina con
  indicador circular + `+`, además de rueda del ratón. El brillo escribe
  directo en sysfs con fallback a `brightnessctl`; el volumen usa
  PipeWire/PulseAudio con fallback a `amixer -M`.
- **UI**: dibujo directo con pixman, hover sutil y cursor de mano.

## Scripts auxiliares (`vitbar/scripts/`)

- `marquee.sh`: marquee standalone con `playerctl` (ancho y paso
  configurables; vacío si no hay reproducción).
- `volume.sh {up|down|toggle|get}`: `amixer -M set Master 5%+/-` con
  fallback a `pactl`/`wpctl`.
- `brightness.sh {up|down|get}`: `brightnessctl set 5%+/-` con fallback
  a `/sys/class/backlight`.
- `updates.sh [count|list]`: cuenta actualizaciones en Void (`xbps`),
  apt, pacman, dnf, zypper o apk.
- `github_contrib.sh`: descarga contribuciones con `gh` + `jq` y cachea
  el resultado en `~/.cache/vitbar/github.txt` (TTL configurable con
  `VITBAR_GITHUB_TTL`; usuario con `GITHUB_USER`).

## Dependencias (Void Linux)

Listado completo y comandos de configuración en
[`../DEPENDENCIAS.md`](../DEPENDENCIAS.md). Resumen mínimo para compilar:

```sh
sudo xbps-install -S pixman-devel wayland-devel wayland-protocols \
    fcft-devel fontconfig-devel
```

Runtime opcional según módulos: `cava`, `playerctl`, `pipewire`,
`wireplumber`, `pipewire-pulse` (`pactl`, `wpctl`), `alsa-utils`
(`amixer`), `brightnessctl`, `rofi`, `foot`, `btop`, `xbps`,
`pavucontrol`, `gh`, `jq`, `mmsg` (MangoWC) para workspaces/GitHub,
`clock-rs` (reloj grande al pulsar la hora), `rcal` (calendario al pulsar
la fecha) y `kew` (reproductor de música al pulsar las barras de cava).

## Compilar e instalar

```sh
cd ~/my-config/vitbar
make
make install            # instala ~/.local/bin/vitbar
```

El `install.sh` del repo también enlaza `~/.config/vitbar -> vitbar/` e
intenta compilar/instalar el binario automáticamente. El `autostart.sh`
de Mango arranca `pipewire`, `wireplumber` y `pipewire-pulse` si no
están corriendo, para que volumen y cava funcionen con el dispositivo
real.

## Configuración

- `~/.config/vitbar/config`: geometría, fuente, grupos de módulos
  (`modules_top`, `modules_center`, `modules_bottom`), acciones
  (`<modulo>_click`, `_right`, `_scroll_up`, `_scroll_down`), comandos de
  datos (`workspaces_cmd`, `github_cmd`, `updates_cmd`, …) e intervalos.
- `~/.config/vitbar/cava.conf`: salida raw ASCII por stdout para que
  `vitbar` dibuje las barras con pixman.
- `~/.config/vitbar/scripts/`: scripts auxiliares de música, volumen,
  brillo, actualizaciones y contribuciones GitHub.

Recarga en caliente:

```sh
pkill -HUP -x vitbar     # recargar config
pkill -USR1 -x vitbar    # mostrar/ocultar barra
```

`reserve_space = 1` reserva sólo el ancho de la barra (`width`); los
márgenes de layer-shell se suman aparte, así que con `width=170` y
`margin_left=12` las ventanas empiezan en 182 px (más el gap del
compositor), igual que con Waybar.
