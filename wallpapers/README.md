# Wallpapers

Estándar unificado de fondos para MangoWC: imágenes organizadas por
categorías, favoritos, rotación automática y fondos animados basados en
scripts con variantes y vista previa. Todo se gestiona con
`~/.config/mango/scripts/wallpaperctl` (Python 3 + `tomllib`, sin
dependencias externas).

## Estructura

```
~/Wallpapers/
├── images/
│   ├── catppuccin/
│   │   ├── mocha_orbit.png
│   │   └── mocha_peaks.png
│   └── naturaleza/
│       └── ...
└── live/
    ├── matrix/
    │   ├── wallpaper.toml
    │   └── preview.png
    ├── weathr/
    │   ├── wallpaper.toml
    │   └── preview.png
    └── tempest/
        ├── wallpaper.toml
        └── preview.png
```

- `~/Wallpapers/images/`: cada subcarpeta de primer nivel es una categoría.
  Se aceptan imágenes `png`, `jpg`/`jpeg`, `webp`, `svg`, `gif`, `bmp`,
  `tif`/`tiff`, `avif`, `jxl` y `heic`, además de vídeos `webm`, `mp4`,
  `mkv`, `mov`, `m4v` y `avi`. Los SVG y los formatos que `swaybg` no lee
  (p. ej. `webp`) se convierten a PNG en caché con `rsvg-convert`, `magick`
  o `convert`; las miniaturas de rofi también se cachean (webp/vídeo).
  Los vídeos usan `mpvpaper` si está instalado; si falta, se muestra un
  fotograma fijo con `swaybg`.
- `~/Wallpapers/live/`: cada subcarpeta define un fondo animado mediante
  `wallpaper.toml` y, opcionalmente, `preview.png`.
- Semillas del repo: `wallpapers/images/`, `wallpapers/svg/` y
  `wallpapers/live/`. `install.sh` las copia a `~/Wallpapers` si la carpeta
  está vacía y migra los archivos antiguos de `~/Pictures/Wallpapers` a
  `~/Wallpapers/images/migradas/` sin borrar los originales.
- Estado: `~/.local/state/wallpaper/state.json` (modo activo, selección,
  rotación y PID) y `~/.local/state/wallpaper/favorites` (ids marcados).
- Caché: `~/.cache/wallpapers/` para miniaturas de rofi (`thumbs/`),
  conversiones y pósteres de vídeo, y `~/.cache/current_wallpaper` para la
  última imagen estática.

## Imágenes y favoritos

Los ids de imágenes son rutas relativas a `~/Wallpapers/`, por ejemplo
`images/catppuccin/mocha_peaks.png`. Los ids de fondos animados son
`live:<nombre>` o `live:<nombre>:<variante>`.

El menú `ALT+p` permite:

- **Imágenes**: navegar por categorías (subcarpetas) y seleccionar una
  imagen o vídeo concreto; el icono es la miniatura real (se generan y
  cachean PNG para formatos como `webp` y vídeos). El selector usa el tema
  de iconos `Mignon-pastel` si está instalado y aporta iconos SVG propios
  en `rofi/icons/` para favoritos, rotación, orden, etc.
- **Favoritos**: lista filtrada de imágenes y fondos animados marcados.
  `Alt+m` marca o desmarca el elemento resaltado sin cerrar el menú.
- **Rotación automática**: activar/detener y configurar origen
  (`Todo`, una categoría o `Favoritos`), intervalo (`1m`, `5m`, `10m`,
  `30m`, `1h`) y orden (`aleatorio` o `secuencial`). Solo rota imágenes
  estáticas; no interrumpe ni reemplaza fondos animados.
- **Fondos animados**: lista de `live/*/wallpaper.toml` con `preview.png`
  y submenú de variantes. Elegir el mismo fondo activo lo detiene y
  restaura el último fondo estático.
- **Fondo estático**: detiene animación/rotación y aplica la última imagen.

Atajo directo: `ALT+SHIFT,p` alterna el fondo `live:matrix`.

`autostart.sh` llama a `wallpaperctl restore` al iniciar sesión: reanuda la
rotación si estaba activa, relanza el fondo animado o aplica el estático.

## Manifiesto `wallpaper.toml`

```toml
schema = 1
name = "Matrix Animada"
description = "Lluvia de código estilo Matrix"
icon = "utilities-terminal"
preview = "preview.png"
runtime = "kitty-panel"
command = ["cmatrix", "-b", "-u", "7", "-C", "magenta"]
requires = ["cmatrix", "kitty"]
unset = ["NO_COLOR"]
env = { COLORTERM = "truecolor" }

[variants.verde]
label = "Matrix Verde"
command = ["cmatrix", "-b", "-u", "7", "-C", "green"]
```

| Clave | Obligatoria | Significado |
| --- | --- | --- |
| `schema` | sí | Debe ser `1`. |
| `name` | sí | Nombre mostrado en el menú. |
| `description` | no | Texto auxiliar y documentación. |
| `icon` | no | Icono de rofi si no hay `preview` (por defecto `utilities-terminal`). |
| `preview` | no | Imagen `png`/`svg`/`gif` junto al TOML, usada como icono en la cuadrícula. |
| `runtime` | sí | `kitty-panel` (panel Wayland en segundo plano), `swaybg` o `command`. |
| `command` | sí | Lista argv (sin shell), p. ej. `["weathr", "--hide-hud", "--metric"]`. |
| `requires` | no | Binarios que deben existir en `PATH` antes de lanzar. |
| `unset` | no | Variables a limpiar del entorno (típicamente `NO_COLOR`). |
| `env` | no | Variables a fijar para el proceso (típicamente `COLORTERM = "truecolor"`). |

`[variants.<id>]`: cada variante hereda `runtime`, `requires`, `unset`,
`env`, `icon` y `preview`, y puede sobrescribir `label`, `command`,
`description`, `preview` o `icon`. Los ids de variante solo aceptan
`[a-z0-9_-]`. Si un manifiesto no declara variantes, se lanza directamente.

El comando se ejecuta siempre con `argv` (sin `sh -c`) para evitar problemas
de comillas. Para `runtime = "kitty-panel"` el motor lanza:

```
kitty +kitten panel --edge=background --class="bg-wallpaper" \
    -o background_opacity=1.0 -o background=#1e1e2e -o font_size=10 \
    env -u <unset...> <env...> <command...>
```

### Vista previa `preview.png`

Imagen opcional de ≈320×180 (16:9) colocada junto a `wallpaper.toml`; se
muestra como icono en el menú de rofi. Si falta, se usa `icon` y, en su
defecto, `utilities-terminal`. No es necesaria para el funcionamiento.

## CLI `wallpaperctl`

```sh
~/.config/mango/scripts/wallpaperctl validate
~/.config/mango/scripts/wallpaperctl list --kind variants --name matrix
~/.config/mango/scripts/wallpaperctl set images/catppuccin/mocha_peaks.png
~/.config/mango/scripts/wallpaperctl toggle matrix:verde
~/.config/mango/scripts/wallpaperctl favorite --toggle live:weathr
~/.config/mango/scripts/wallpaperctl rotate start --source favorites --interval 10m --order shuffle
~/.config/mango/scripts/wallpaperctl rotate stop
~/.config/mango/scripts/wallpaperctl rotate next
~/.config/mango/scripts/wallpaperctl rotate status
~/.config/mango/scripts/wallpaperctl stop
~/.config/mango/scripts/wallpaperctl restore
```

`--format tsv` devuelve `id<TAB>label<TAB>icon_or_preview` para que el
selector de rofi construya el menú. `--kind variants --name <nombre>` lista
las variantes de un manifiesto. `--dry-run` imprime la acción sin modificar
nada (útil con `set`, `toggle` y `rotate start`).

## Solución de problemas

- **Fondos animados en blanco y negro**: el lanzador heredaba `NO_COLOR=1`.
  Los manifiestos declaran `unset = ["NO_COLOR"]` y
  `env = { COLORTERM = "truecolor" }`; comprueba `env | grep NO_COLOR`.
- **Script animado no arranca**: verifica `requires` y que `kitty` y
  `cmatrix`/`weathr`/`tempest` estén en `PATH`; el motor notifica y
  restaura el fondo estático si falta alguna dependencia.
- **`tempest` sin lluvia**: `-d` indica cantidad absoluta de gotas (valor
  por defecto 100), no un multiplicador; el manifiesto usa `-d 50`.
- **Rotación que no avanza**: comprueba `rotate status` y el PID en
  `state.json`; detén con `rotate stop` antes de cambiar de modo.
- **Caché de miniaturas**: borra `~/.cache/wallpapers/` para regenerarlas.

## Migración desde el esquema anterior

Los scripts `bg_terminal.sh`, `bg_matrix.sh`, `bg_weathr.sh`,
`bg_tempest.sh` y `wallpaper_common.sh` se eliminan. Sus fondos pasan a
`wallpapers/live/{matrix,weathr,tempest}/wallpaper.toml`, y el atajo
`ALT+SHIFT,p` apunta a `wallpaperctl toggle matrix`. Para añadir un fondo
animado nuevo solo hace falta crear una subcarpeta en `~/Wallpapers/live/`
con su `wallpaper.toml` (y opcionalmente `preview.png`); no hay que tocar
ningún script.
