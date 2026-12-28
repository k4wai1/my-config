# 04 - Roadmap de implementación

Tareas atómicas para llevar `my-config` desde el estado actual al objetivo:
**tema cambiables en caliente desde menú, sin recompilar C, con ayuda de atajos
auto-actualizable y documentación de dependencias al día**.

Orden seguido: `P0-1` → `P0-2` → `P0-3` → `P0-4` → `P0-5` → `P1-1` →
`P1-2` → `P2-1` → `P2-2`. Cada tarea termina con
`docs/sdd/03-verification-gates.md`.

**Estado: `P0-1`..`P0-5`, `P1-1`, `P1-2` (Opción A), `P2-1` y `P2-2` COMPLETADAS.**
Queda `P2-3` como limpieza opcional del fallback Waybar.

---

## P0 - Completar consumo de `themes/active` y menú

### P0-1 - Unificar `cava/config` con el tema activo

- **Estado**: COMPLETADA.

- **Archivos**: `mango/scripts/theme_apply.sh`, `cava/config`.
- **Cambio**: en el bloque de `cava`, reemplazar los 6 `gradient_color_N` por
  una secuencia derivada de la paleta, conservando `[general]`, `[input]` y
  `[output]` intactos. Mapeo concreto:
  - `gradient_color_1 = '#'${ACCENT_OK}`
  - `gradient_color_2 = '#'${ACCENT_SECONDARY}`
  - `gradient_color_3 = '#'${ACCENT_PRIMARY}`
  - `gradient_color_4 = '#'${ACCENT_FOCUS}`
  - `gradient_color_5 = '#'${ACCENT_CRIT}`
  - `gradient_color_6 = '#'${ACCENT_PRIMARY}`
  - `vitbar/cava.conf` no requiere cambios (salida ASCII sin color).
- **Aceptación**: tras `theme_apply.sh catppuccin-mocha` y volver a
  `dark-pastel-neon`, los 6 colores cambian y `cava` sigue emitiendo 14 barras
  en vitbar sin huérfanos.

### P0-2 - Unificar `btop` sin perder ajustes locales

- **Estado**: COMPLETADA (`btop/themes/active.theme` enlazado por `install.sh`).

- **Archivos**: `mango/scripts/theme_apply.sh`, `btop/themes/`,
  `btop/btop.conf`.
- **Cambio**: generar/sobrescribir `btop/themes/active.theme` con las claves
  de la paleta (`#main_bkcolor`, `#main_fg_color`, `#title_fg_color`,
  `#proc_misc_color`, `#cpu_*`, `#mem_*`, `#net_*`, `#gradient_color_1..4`),
  y cambiar **solo** la línea `^color_theme =` de `btop/btop.conf` a
  `color_theme = "active"`.
- **Restricción**: conservar los cambios locales del usuario en `btop.conf`:
  `terminal_sync = false`, `shown_boxes = "mem net proc cpu"`,
  `nvml_measure_pcie_speeds = false`.
- **Aceptación**: `grep '^color_theme' btop/btop.conf` = `"active"` y el diff
  de `btop.conf` respecto al estado actual no añade ni elimina otras claves.

### P0-3 - Unificar `startpage/index.html`

- **Estado**: COMPLETADA.

- **Archivos**: `mango/scripts/theme_apply.sh`, `startpage/index.html`.
- **Cambio**: mapear las variables CSS `:root` existentes a la paleta:
  `--base: #BG_ALT`, `--mantle: #BG`, `--crust: #BG`,
  `--surface0: #SURFACE`, `--surface1: #FG_SUB`,
  `--overlay0: #FG_SUB`, `--text: #FG`, `--subtext0: #FG_SUB`,
  `--pink: #ACCENT_FOCUS`, `--mauve: #ACCENT_PRIMARY`,
  `--blue: #ACCENT_PRIMARY`, `--sky: #ACCENT_SECONDARY`,
  `--green: #ACCENT_OK`, `--peach: #FG_BRIGHT`, `--red: #ACCENT_CRIT`.
  Usar `sed` sobre `^([[:space:]]*)--<var>: #[0-9a-fA-F]{3,8};`,
  sin tocar el resto del HTML/CSS/JS.
- **Aceptación**: al cambiar de tema cambian las variables `:root` y la
  página mantiene reloj y enlaces funcionando.

### P0-4 - Crear `theme_menu.sh`

- **Estado**: COMPLETADA (`ALT+t`).

- **Archivos**: `mango/scripts/theme_menu.sh` (nuevo),
  `mango/config.base.conf` (nuevo `bind=` + `# @cat:Sistema`),
  `install.sh` (chmod ya cubierto por `mango/scripts/*.sh`).
- **Comportamiento**: listar `themes/*.sh` sin `.sh` y sin `active`, mostrar
  con `fuzzel --dmenu --prompt='Tema > '` (fallback `rofi -dmenu`), pasar la
  selección a `~/.config/mango/scripts/theme_apply.sh "<nombre>"`. Sin archivos
  de estado ni demonios.
- **Atajo propuesto**: `ALT+t` (`# @cat:Sistema | Cambiar tema activo`), sin
  conflicto con los 66 binds actuales ni con `ALT+h` (P0-5).
- **Aceptación**: `ALT+t` muestra `dark-pastel-neon` y `catppuccin-mocha`;
  elegir uno actualiza `themes/active` y notifica; `ESC` no cambia nada.

### P0-5 - Implementar `keybinds_help.sh` (`ALT+h`)

- **Estado**: COMPLETADA (68 binds anotados y listados).

- **Archivos**: `mango/scripts/keybinds_help.sh` (nuevo),
  `mango/config.base.conf` (añadir `# @cat:` a los 66 `bind=` actuales +
  nuevo `bind=ALT,h,...`).
- **Especificación**: ver `docs/sdd/02-keybinds-and-help-spec.md` al pie de
  la letra (parser sobre `~/.config/mango/config.conf`, `fuzzel --dmenu`,
  0 RAM en reposo, fuzzy por categoría/descripción/tecla).
- **Aceptación**: `ALT+h` muestra los 67 atajos; filtrar `captura` devuelve
  las 3 entradas de `screenshot.sh`; `grep -c '^bind='` = 67; no existe
  `keybinds_help.sh` en `pgrep` tras cerrar el menú.

---

## P1 - Recarga instantánea y decisión de lanzador

### P1-1 - Mover colores de `vitbar.c` a `vitbar/config`

- **Estado**: COMPLETADA (verificada por hash/mtime en Gate 3 y pixel en SIGHUP).

- **Archivos**: `vitbar/vitbar.c`, `vitbar/config`,
  `mango/scripts/theme_apply.sh`, `vitbar/README.md`.
- **Cambio**:
  1. Añadir a `Config` un bloque de colores (`color_bg`, `color_bg_alpha`,
     `color_surface`, `color_text`, `color_subtext`, `color_bright`,
     `color_primary`, `color_secondary`, `color_ok`, `color_focus`,
     `color_crit`) con defaults iguales a `dark-pastel-neon`.
  2. Extender `handle_config_line()` para parsear `RRGGBB` / `RRGGBBAA` y
     `color_bg_alpha` como float; `config_load()` ya corre en arranque y
     `SIGHUP` (`reload_config()`), por lo que no hace falta nuevo señal.
  3. Sustituir los 9 `col_*()` y los literales inline de `draw_*` por valores
     de `g_cfg` (o helpers que los lean).
  4. Cambiar `theme_apply.sh`: en lugar de parchear `vitbar.c` + `make` +
     `make install`, editar `vitbar/config` y ejecutar `pkill -HUP -x vitbar`.
- **Aceptación**: tras `theme_apply.sh catppuccin-mocha`,
  `stat -c %Y vitbar/vitbar.c` y `~/.local/bin/vitbar` no cambian, y
  `vitbar` muestra `col_bg` = `1e1e2e` con alpha `0.90` al instante.

### P1-2 - Decidir `fuzzel` vs `rofi` como lanzador principal

- **Estado**: COMPLETADA — **Opción A aplicada** (`fuzzel` gana).

- **Decisión**: `ALT+d` → `fuzzel`, `vitbar/config:launcher_click` → `fuzzel`,
  `scratchpad_hub.sh` → `fuzzel --dmenu` (fallback `rofi`), clic del lanzador de
  Waybar → `fuzzel`. Se eliminó `bind=SUPER,space,spawn,fuzzel` (duplicado).
  `rofi` queda exclusivamente en `wallpaper_selector.sh`
  (`rofi/wallpaper.rasi`) y como fallback `--dmenu`. `layer_rule` conserva
  `zoom` para `fuzzel` y `rofi`.

- **Aceptación**: `grep -c '^bind=' mango/config.base.conf` = **67**, un único
  lanzador `drun` por defecto sin duplicados.

---

## P2 - Documentación y ajustes de rendimiento

### P2-1 - Actualizar `DEPENDENCIAS.md`

- **Estado**: COMPLETADA (Gate 5 sin desfase; opcionales marcados).

- **Archivos**: `DEPENDENCIAS.md`, bloque "Instalación rápida".
- **Añadir**: `fuzzel`, `kitty`, `rsvg-convert`, `libnotify` (`notify-send`),
  `zip`, `waybar-module-music`, `alacritty`, `brave-origin`, `luciole`,
  `micro`, `cmatrix` (fondo `live:matrix`).
- **Aceptación**: el gate 5 de `03-verification-gates.md` no reporta binarios
  usados sin documentar (o lista explícitamente los opcionales).

### P2-2 - Evaluar `blur_layer=1` en `shore.conf`

- **Estado**: COMPLETADA — blur de 1 pasada activado y validado en `shore`.

- **Resultado**: `blur=1`, `blur_layer=1`, `blur_optimized=1`,
  `blur_params_num_passes=1` en `mango/profiles/shore.conf`; regenerada
  `~/.config/mango/config.conf` y recargado Mango (`{"success":true}`).
  RSS en reposo: `mango` ≈ 27,6 MB, `vitbar` ≈ 15,8 MB (2,7 MB anónimos). Sin degradación
  observable ni pérdida de legibilidad del glass.

- **Archivos**: `mango/profiles/shore.conf` (solo si la medición es aceptable),
  `INFORME.md`.
- **Procedimiento**: con 4 GB RAM y perfil `shore`, medir consumo en reposo y
  al abrir `fuzzel`/`rofi` con `blur=1`, `blur_layer=1`, `blur_optimized=1`,
  `blur_params_num_passes=1` antes vs después; comparar latencia de
  `SUPER+Tab` y `SUPER+r`.
- **Aceptación**: decisión documentada con cifras; si se activa, el blur no
  debe elevar el consumo en reposo de forma medible ni romper la legibilidad
  del glass de `vitbar`.

### P2-3 - Limpieza de Waybar fallback (opcional, pendiente)

- **Archivos**: `waybar/scripts/apt_check.sh`, `waybar/style.css`,
  `waybar/config.jsonc`.
- **Tareas**: sustituir `apt-get` por `xbps-install -un` (o desactivar el
  módulo `custom/apt` en Void), y alinear `waybar/style.css` con
  `themes/active` si Waybar sigue manteniéndose como fallback.
- **Aceptación**: `custom/apt` deja de mostrar `OK` falso en Void, y el
  selector `ALT+w` no rompe la apariencia del tema activo.

## P3 - Mejoras posteriores al cierre (completadas)

- **P3-1 Historial de portapapeles**: `cliphist` + `fuzzel --dmenu` en
  `mango/scripts/clipboard_menu.sh` (`ALT+v`, `# @cat:Sistema`), watchers
  `wl-paste --type text|image --watch cliphist store` con dedup por `pgrep` en
  `autostart.sh`, fallback `rofi -dmenu`. Pendiente instalar `cliphist`.
- **P3-2 Coherencia GTK/Qt/iconos/cursores**: `gtk/gtk-3.0/settings.ini`,
  `gtk/gtk-4.0/settings.ini`, `qt/qt5ct/qt5ct.conf`, `qt/qt6ct/qt6ct.conf`
  (tema oscuro, `Adwaita`, `Layan-cursors` 24, `JetBrainsMono Nerd Font 10`),
  exports `XCURSOR_THEME`, `XCURSOR_SIZE`, `QT_QPA_PLATFORMTHEME=qt5ct` en
  `autostart.sh` y enlaces en `install.sh`. Pendiente instalar `qt5ct`/`qt6ct`.
- **P3-3 Prompt `starship`**: `starship/starship.toml` minimalista con
  `palette = "active"` + `[palettes.active]` actualizado por `theme_apply.sh` y
  enlazado por `install.sh`. Pendiente instalar `starship`.
- **P3-4 Tercer tema**: `themes/tokyo-night.sh` con acentos distintos para
  validar todo el pipeline; Gate 3 recorre los 3 temas y deja
  `themes/active -> dark-pastel-neon.sh`.

---

## Definition of Done del objetivo SDD

1. `docs/sdd/00..04` reflejan el estado real y se actualizan cuando el código
   diverga.
2. `theme_apply.sh` + `theme_menu.sh` cambian toda la estética desde
   `themes/active` sin recompilar `vitbar`.
3. `ALT+h` documenta los 69 atajos leyendo la config generada.
4. `03-verification-gates.md` pasa completo en los 3 temas y deja
   `themes/active -> dark-pastel-neon.sh`.
