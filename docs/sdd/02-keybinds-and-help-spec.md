# 02 - Especificación de atajos y ayuda interactiva

## 1. Convención de comentarios en `mango/config.base.conf`

Cada `bind=` llevará **en la línea inmediatamente anterior** un comentario de
categoría con este formato exacto:

```text
# @cat:<Categoría> | <Descripción corta en español>
bind=<MOD>,<TECLA>,<ACCIÓN>[,<ARGUMENTOS>]
```

Reglas verificables:

- La línea de comentario debe empezar por `# @cat:` (sin espacios antes de `#`).
- `<Categoría>` pertenece a un conjunto cerrado: `Espacios`, `Ventanas`,
  `Terminales`, `Lanzadores`, `Fondos`, `Capturas`, `Estados`, `Sistema`.
- `<Descripción>` usa ` | ` como separador y no contiene `bind=`.
- Un `bind=` sin `@cat:` precedente es válido para Mango, pero el parser de
  ayuda debe mostrarlo bajo `Otros` derivando la descripción de `<ACCIÓN>`.
- `mousebind=` y `axisbind=` no se anotan con `@cat:` (no son atajos de teclado).

Ejemplo concreto para la línea actual 169:

```text
# @cat:Lanzadores | Abrir fuzzel (lanzador por defecto)
bind=ALT,d,spawn,fuzzel
```

El parser lee **`~/.config/mango/config.conf`** (generado por `install.sh` /
`~/.dotfiles_rebuild.sh` a partir de `mango/profiles/<perfil>.conf` +
`mango/config.base.conf`), no un listado hardcodeado. Así la ayuda se
actualiza sola al editar la config y recargar Mango (`SUPER+r`).

## 2. Especificación de `mango/scripts/keybinds_help.sh`

| Campo | Especificación |
| --- | --- |
| Ruta | `mango/scripts/keybinds_help.sh` (enlazada vía `~/.config/mango/scripts`) |
| Shebang | `#!/usr/bin/env bash` o `#!/bin/sh` sin arrays bash; preferir `#!/bin/sh` + `awk` |
| Atajo | `ALT+h`: `bind=ALT,h,spawn,~/.config/mango/scripts/keybinds_help.sh` con su `# @cat:Sistema | Muestra esta ayuda de atajos` |
| Entrada | `$HOME/.config/mango/config.conf`; si no existe, `$HOME/.config/mango/config.base.conf` |
| Parser | Leer línea a línea: si coincide `^# @cat:([^|]+) \| (.*)$`, guardar categoría y descripción; la siguiente línea `^bind=` emite `<Categoría> · <MOD>+<TECLA> · <Descripción>` |
| Formato de tecla | Convertir `SUPER,space` -> `SUPER+Space`, `ALT,d` -> `ALT+d`, `NONE,Print` -> `Print`, `SHIFT,Print` -> `SHIFT+Print`; conservar `Prior`/`Next` o traducir a `RePág`/`AvPág` |
| Presentación | Se abre dentro de `footclient --app-id=keybinds-help --title=keybinds-help` (flotante y centrada por `window_rule=is_floating:1,width:740,height:470,app_id:keybinds-help`); cheatsheet agrupado por categoría, columnas alineadas (`MOD+Tecla` / `Descripción`) y colores ANSI leídos de `themes/active` (sin hex fijos) |
| Filtrado | `fzf --ansi --no-sort` dentro de la terminal si está disponible: filtro en vivo con encabezado de categorías y cierre con `Esc`, `Enter` o `q`; fallback `less -R` cerrable con `q`, o salida simple si faltan ambos |
| Estado en reposo | **0 RAM**: no hay demonio, ni archivo generado, ni caché; al cerrar la ventana no queda ningún proceso vivo |
| Salida | `Esc`/`q`/cerrar termina el script sin lanzar nada; no ejecuta el comando del bind (es documentación, no lanzador) |
| Verificación | Con `ALT+h` deben aparecer los 69 `bind=`, agrupados por categoría, alineados y sin truncamientos |

Contrato del parser en `awk` (equivalente a lo que debe implementar el script):

```text
/^# @cat:[^|]+\|/ -> extrae categoria y descripcion
/^bind=/          -> divide por "," en mod, key, action, args
                     -> imprime "categoria | MOD+KEY | descripcion"
/^$/              -> no resetea (por si hay lineas en blanco entre comment y bind)
```

## 3. Inventario actual de atajos (66 `bind=` + 5 `mouse/axisbind`)

**Ninguno usa `ALT+h` / `ALT+H`**, por lo que `ALT + H` está libre sin
necesidad de reasignar ningún atajo.

### Espacios y tags (SUPER)

| Línea | Bind | Acción |
| --- | --- | --- |
| 93–96 | `SUPER,Up|Down|Left|Right` | `focusdir` |
| 97 | `SUPER,Tab` | `toggleoverview` |
| 100–101 | `SUPER,Prior|Next` | `viewtoleft,0` / `viewtoright,0` |
| 102–110 | `SUPER,1..9` | `view,<n>,0` |
| 113–116 | `SUPER+SHIFT,Up|Down|Left|Right` | `exchange_client` |
| 119–127 | `SUPER+SHIFT,1..9` | `tag,<n>,0` |
| 130–133 | `SUPER+CTRL,Up|Down|Left|Right` | `resizewin` (±40) |
| 136–139 | `SUPER+ALT,Up|Down|Left|Right` | `movewin` (±40) |
| 142 | `SUPER,n` | `switch_layout` |
| 143 | `SUPER,g` | `togglegaps` |
| 144–145 | `SUPER,plus` / `SUPER,minus` | `incgaps,1` / `incgaps,-1` |
| 146 | `SUPER,r` | `sh -c '~/.dotfiles_rebuild.sh && mmsg dispatch reload_config'` |

### Ratón espacial

| Línea | Bind | Acción |
| --- | --- | --- |
| 148–150 | `mousebind=SUPER,btn_left` / `btn_right` / `NONE,btn_middle` | `moveresize,curmove` / `curresize` / `togglemaximizescreen,0` |
| 151–152 | `axisbind=SUPER,UP|DOWN` | `viewtoleft_have_client` / `viewtoright_have_client` |

### Ventanas y estados (ALT)

| Línea | Bind | Acción |
| --- | --- | --- |
| 158 | `ALT,Tab` | `focusstack,next` |
| 159 | `ALT,q` | `killclient` |
| 160 | `ALT,F4` | `killclient` |
| 161 | `ALT+SHIFT,Escape` | `quit` |
| 183 | `ALT,space` | `togglefloating` |
| 184 | `ALT,f` | `togglefullscreen` |
| 185 | `ALT+SHIFT,f` | `togglefakefullscreen` |
| 186 | `ALT,a` | `togglemaximizescreen` |
| 187 | `ALT,z` | `toggle_scratchpad` |

### Terminales y aplicaciones

| Línea | Bind | Acción |
| --- | --- | --- |
| 164 | `ALT,Return` | `footclient` |
| 165 | `ALT+SHIFT,Return` | `alacritty` |
| 166 | `SUPER+ALT,Return` | `kitty` |
| 172 | `ALT,e` | `luciole` |
| 173 | `ALT,m` | `footclient -e micro` |
| 171 | `ALT,b` | `~/.local/bin/brave-origin --new-window file:///home/luis/.config/startpage/index.html` |

### Lanzadores, fondos y herramientas

| Línea | Bind | Acción |
| --- | --- | --- |
| 169 | `ALT,d` | `fuzzel` (por defecto) |
| 174 | `ALT,w` | `~/.config/mango/scripts/toggle_waybar.sh` |
| 175 | `ALT,p` | `~/.config/mango/scripts/wallpaper_selector.sh` |
| 176 | `ALT+SHIFT,p` | `~/.config/mango/scripts/wallpaperctl toggle matrix` |
| 177 | `ALT,c` | `~/.config/mango/scripts/scratchpad_hub.sh` |

### Capturas

| Línea | Bind | Acción |
| --- | --- | --- |
| 178 | `SUPER+SHIFT,s` | `~/.config/mango/scripts/screenshot.sh region` |
| 179 | `NONE,Print` | `~/.config/mango/scripts/screenshot.sh full` |
| 180 | `SHIFT,Print` | `~/.config/mango/scripts/screenshot.sh window` |

Verificación de ausencia de conflicto:

```sh
cd ~/my-config
grep -nE '^bind=.*(ALT,h|ALT,H)' mango/config.base.conf || echo 'ALT+h libre'
grep -c '^bind=' mango/config.base.conf   # 66 hoy, 67 tras añadir ALT+h
```
