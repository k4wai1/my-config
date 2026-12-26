# vitbar

Barra Wayland ligera escrita en C, inspirada en la arquitectura de
[`dwlb`](https://github.com/kolunmi/dwlb): `wlr-layer-shell` + `pixman` +
`fcft` + `wl_shm`, sin scripts por segundo para los módulos nativos.

Reemplaza la configuración vertical de Waybar con la misma estética
Catppuccin Mocha: barra izquierda de 170 px, márgenes de 12 px, cápsulas
con gradientes, bordes redondeados y Nerd Font.

## Módulos

- **Nativos (C)**: `launcher`, `clock`, `cava`, `cpu`, `ram`, `net`,
  `backlight`, `battery`. CPU/RAM/red salen de `/proc`; brillo y batería
  de `/sys`. Si no hay batería o backlight el módulo se oculta solo.
- **Asíncronos (jobs con pipe no bloqueante)**: `music` (`playerctl`),
  `volume` (`pactl`/`wpctl`/`amixer`), `updates` (`xbps-install -un`).
- **Cava**: proceso hijo leyendo frames ASCII raw por stdout. Las barras
  de capacidad quedan siempre visibles en reposo y se animan con el
  audio real; el módulo `music` muestra el título o barras en reposo
  cuando no hay reproducción.
- **Controles**: `volume` y `backlight` muestran barra de progreso y
  botones minimalistas `−`/`+` a cada lado (clic izquierdo) además de
  rueda del ratón. El brillo se escribe directamente en sysfs (con
  fallback a `brightnessctl`); el volumen usa PipeWire/PulseAudio real
  con fallback a ALSA.
- **Actualizaciones**: neutro y enlazado a Void con `xbps-install -un`;
  clic abre una terminal para `xbps-install -Su`.
- **UI**: barras redondeadas dibujadas con pixman en lugar de iconos
  Unicode; hover con realce y cursor de mano.

## Dependencias (Void Linux)

Listado completo y comandos de configuración en
[`../DEPENDENCIAS.md`](../DEPENDENCIAS.md). Resumen mínimo para compilar:

```sh
sudo xbps-install -S pixman-devel wayland-devel wayland-protocols \
    fcft-devel fontconfig-devel
```

Runtime opcional según módulos: `cava`, `playerctl`, `pipewire`,
`wireplumber`, `pipewire-pulse` (`pactl`, `wpctl`), `alsa-utils`
(`amixer`), `brightnessctl`, `rofi`, `foot`, `btop`, `xbps`, `pavucontrol`.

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
  datos e intervalos.
- `~/.config/vitbar/cava.conf`: salida raw ASCII por stdout para que
  `vitbar` dibuje las barras con pixman.

Recarga en caliente:

```sh
pkill -HUP -x vitbar     # recargar config
pkill -USR1 -x vitbar    # mostrar/ocultar barra
```

`reserve_space = 1` reserva sólo el ancho de la barra (`width`); los
márgenes de layer-shell se suman aparte, así que con `width=170` y
`margin_left=12` las ventanas empiezan en 182 px (más el gap del
compositor), igual que con Waybar.
