# 01 - Especificación del sistema de temas

## 1. Contrato de `themes/*.sh`

Cada tema es un fragmento POSIX `sh` de **solo asignaciones**, pensado para
cargarse con `. "$THEME_FILE"` desde `mango/scripts/theme_apply.sh`. No lleva
shebang ni ejecuta comandos.

### Variables obligatorias

| Variable | Formato | Uso semántico |
| --- | --- | --- |
| `THEME_NAME` | Texto libre | Nombre mostrado en `notify-send` |
| `THEME_VARIANT` | Texto (`dark` / `light`) | Metadata; hoy no altera el comportamiento |
| `BG` | `RRGGBB` sin `#` | Fondo base de `vitbar` y `fuzzel` |
| `BG_ALT` | `RRGGBB` sin `#` | Fondo de ventanas/cápsulas: `mako`, `rofi`, `foot` |
| `SURFACE` | `RRGGBB` sin `#` | Bordes inactivos, barras vacías, `inputbar` |
| `ALPHA_HEX` | 2 dígitos hex | Opacidad para fondos glass (`d9` = 85 %, `e6` = 90 %) |
| `ALPHA_DEC` | Decimal `0.xx` | Opacidad para `col_bg()` en `vitbar.c` (`0.85`, `0.90`) |
| `FG` | `RRGGBB` sin `#` | Texto principal |
| `FG_SUB` | `RRGGBB` sin `#` | Texto secundario, mensajes y placeholders |
| `FG_BRIGHT` | `RRGGBB` sin `#` | Énfasis, off-white / reloj / input |
| `ACCENT_PRIMARY` | `RRGGBB` sin `#` | Lavender / mauve: prompt, split, iconos |
| `ACCENT_SECONDARY` | `RRGGBB` sin `#` | Cyan / sky: red, drop, selector de fondos |
| `ACCENT_OK` | `RRGGBB` sin `#` | Mint / green: batería, maximizado, éxito |
| `ACCENT_FOCUS` | `RRGGBB` sin `#` | Peach / pink: foco de ventana, selección |
| `ACCENT_CRIT` | `RRGGBB` sin `#` | Rose / red: batería crítica, urgencia |

Reglas validadas por `theme_apply.sh` (`is_hex6`, `is_hex2`):

- Las 11 variables de color deben coincidir con
  `[0-9a-fA-F][0-9a-fA-F]` × 6, **sin `#`**.
- `ALPHA_HEX` debe ser exactamente 2 dígitos hexadecimales.
- `ALPHA_DEC` debe existir y ser consistente con `ALPHA_HEX`
  (`d9` ↔ `0.85`, `e6` ↔ `0.90`).
- `themes/active` es un **symlink relativo** al archivo activo, p. ej.
  `active -> dark-pastel-neon.sh`.

### Valores actuales verificados

| Variable | `dark-pastel-neon.sh` (activo) | `catppuccin-mocha.sh` | `tokyo-night.sh` |
| --- | --- | --- | --- |
| `BG` | `0d0e14` | `1e1e2e` | `1a1b26` |
| `BG_ALT` | `1e1e2e` | `181825` | `24283b` |
| `SURFACE` | `313244` | `313244` | `414868` |
| `ALPHA_HEX` / `ALPHA_DEC` | `d9` / `0.85` | `e6` / `0.90` | `d9` / `0.85` |
| `FG` / `FG_SUB` / `FG_BRIGHT` | `cdd6f4` / `bac2de` / `e8ebf7` | `cdd6f4` / `bac2de` / `f5e0dc` | `c0caf5` / `a9b1d6` / `d5d6db` |
| `ACCENT_PRIMARY` | `cba6f7` | `cba6f7` | `7aa2f7` |
| `ACCENT_SECONDARY` | `89dceb` | `89dceb` | `7dcfff` |
| `ACCENT_OK` | `a6e3a1` | `a6e3a1` | `9ece6a` |
| `ACCENT_FOCUS` | `f5c2e7` | `f5c2e7` | `bb9af7` |
| `ACCENT_CRIT` | `f38ba8` | `f38ba8` | `f7768e` |

> `dark-pastel-neon` y `catppuccin-mocha` comparten acentos; `tokyo-night`
> cambia fondos y los 5 acentos para validar que ningún destino tiene colores
> fijos. `theme_menu.sh` (`ALT+t`) lista automáticamente los ocho temas de
> `themes/*.sh`.

### Temas derivados de esquemas de terminal (5 adicionales)

Todos los hexadecimales se extrajeron de los archivos raw de origen, sin
interpolarlos a ojo; el mapeo base es `BG`=background, `BG_ALT`=color0/black,
`SURFACE`=color8/bright black, `FG`=foreground, `FG_SUB`=color7/white o su
variante faint, `FG_BRIGHT`=color15/bright white, y acentos semánticos
`ACCENT_PRIMARY`=magenta, `ACCENT_SECONDARY`=cyan, `ACCENT_OK`=green,
`ACCENT_FOCUS`=yellow, `ACCENT_CRIT`=red.

| Tema | Origen raw | Excepción de mapeo |
| --- | --- | --- |
| `dark-pastels.sh` | Konsole `DarkPastels.colorscheme` | `FG_SUB` = `Color7Faint`; acentos desde `*Intense` |
| `dark-pride.sh` | kitty-themes `dark_pride.conf` | `SURFACE` = `selection_background` (`color8` es magenta saturado); sin verde en la paleta, `ACCENT_OK` = `color15` |
| `challenger-deep.sh` | `challenger-deep-theme/alacritty` `challenger-deep.yml` | Acentos desde la paleta `bright` |
| `github-dark-hc.sh` | `projekt0n/github-theme-contrib` `github_dark_high_contrast.yml` | `BG_ALT` = `background` (`color0` es más claro que el texto); `SURFACE` = `color0`; `ALPHA_HEX`/`ALPHA_DEC` = `e6`/`0.90` para exteriores |
| `hardhacker.sh` | `hardhackerlabs/theme-alacritty` `hardhacker.yml` | `BG_ALT` = `background` (= `color0`); `FG_SUB` = `FG` (paleta monocroma) |

## 2. Qué aplica hoy `theme_apply.sh`

Invocación:

```sh
~/.config/mango/scripts/theme_apply.sh                  # reaplica themes/active
~/.config/mango/scripts/theme_apply.sh catppuccin-mocha # cambia symlink y aplica
```

Resolución del repo: usa `$DOTFILES_DIR` si está definido; si no, sube dos
niveles desde el propio script (`mango/scripts/theme_apply.sh` -> raíz del repo)
y cae a `$HOME/my-config` si no encuentra `themes/`.

| # | Destino | Mecanismo | Claves / reglas concretas |
| --- | --- | --- | --- |
| 1 | `fuzzel/fuzzel.ini` | `sed` anclado a `=[0-9a-fA-F]\{6,8\}$` | `background=BG+ALPHA_HEX`, `text=FGff`, `message=FG_SUBff`, `prompt=ACCENT_PRIMARYff`, `placeholder=FG_SUB80`, `input=FG_BRIGHTff`, `match=ACCENT_FOCUSff`, `selection=ACCENT_FOCUS+ALPHA_HEX`, `selection-text=selection-match=BGff`, `counter=FG_SUB80`, `border=ACCENT_FOCUSff`. El anclado evita pisar `[main] prompt="  "` y `placeholder="Buscar..."`. |
| 2 | `mako/config` | `sed` + rangos `[urgency=*]` | `background-color=#BG_ALT+ALPHA_HEX`, `text-color=#FG`, `progress-color=over #SURFACEff`, borde base `ACCENT_PRIMARY`, low `ACCENT_SECONDARY`, normal `ACCENT_PRIMARY`, critical `ACCENT_CRIT`; recarga con `makoctl reload`. |
| 3 | `foot/foot.ini` | `sed` sobre `[colors-dark]` | `background=BG_ALT`, `foreground=FG`, `regular0=SURFACE`, `regular1=ACCENT_CRIT`, `regular2=ACCENT_OK`, `regular3=FG_BRIGHT`, `regular4=ACCENT_PRIMARY`, `regular5=ACCENT_FOCUS`, `regular6=ACCENT_SECONDARY`, `regular7=FG_SUB`, `bright0=FG_SUB`, `bright1=ACCENT_CRIT`, `bright2=ACCENT_OK`, `bright3=FG_BRIGHT`, `bright4=ACCENT_PRIMARY`, `bright5=ACCENT_FOCUS`, `bright6=ACCENT_SECONDARY`, `bright7=FG_BRIGHT`, `selection-foreground=BG_ALT`, `selection-background=ACCENT_FOCUS`. |
| 4 | `mango/config.base.conf` | `sed` sobre `*_color=0x...` | `root_color=0xBG_ALTff`, `border_color=0xSURFACEff`, `focus_color=0xACCENT_FOCUSff`, `split_color=0xACCENT_PRIMARYff`, `drop_color=0xACCENT_SECONDARYff`, `maximized_screen_color=0xACCENT_OKff`, `urgent_color=0xACCENT_CRITff`, `scratchpad_color=0xACCENT_PRIMARYff`, `global_color=0xACCENT_FOCUSff`, `overlay_color=0xACCENT_SECONDARYff`. |
| 5 | `rofi/config.rasi`, `rofi/wallpaper.rasi` | `awk` por bloque selector | `window`/`*`: `#BG_ALT+ALPHA_HEX`; `element`: `transparent`; `inputbar`/`message`/`button`: `#SURFACE`; `border-color`: focus (config) o secondary (wallpaper); `prompt`: igual que borde; `placeholder`: `#FG_SUB99`; `element-icon`: `#ACCENT_PRIMARY`; `element-text urgent`: `#ACCENT_CRIT`; selección config: bg focus / texto `BG_ALT`; selección wallpaper: bg surface / texto focus. |
| 6 | `vitbar/config` | `sed` sobre `color_*` + `pkill -HUP -x vitbar` | 11 claves `color_bg`, `color_bg_alpha`, `color_surface`, `color_text`, `color_subtext`, `color_bright`, `color_primary`, `color_secondary`, `color_ok`, `color_focus`, `color_crit`; recarga en caliente sin tocar C ni recompilar |
| 7 | Recarga | `~/.dotfiles_rebuild.sh` + `mmsg dispatch reload_config` | Regenera `~/.config/mango/config.conf` y recarga Mango en caliente. |
| 8 | Aviso | `notify-send "Tema aplicado" "$THEME_NAME"` | Opcional, tolera ausencia de `libnotify`. |
| 9 | `cava/config` | `sed` sobre `gradient_color_1..6` | `ACCENT_OK`, `ACCENT_SECONDARY`, `ACCENT_PRIMARY`, `ACCENT_FOCUS`, `ACCENT_CRIT`, `ACCENT_PRIMARY`. |
| 10 | `btop/themes/active.theme`, `btop/btop.conf` | Heredoc generado + `sed ^color_theme` | Paleta completa derivada; `btop.conf` solo cambia `color_theme = "active"` preservando ajustes locales. |
| 11 | `startpage/index.html` | `sed` sobre 15 variables `:root` | `--base`, `--mantle`, `--crust`, `--surface0`, `--surface1`, `--overlay0`, `--text`, `--subtext0`, `--pink`, `--mauve`, `--blue`, `--sky`, `--green`, `--peach`, `--red`. |
| 12 | `starship/starship.toml` | `sed` anclado sobre `[palettes.active]` | `bg=BG_ALT`, `surface=SURFACE`, `text=FG`, `subtext=FG_SUB`, `bright=FG_BRIGHT`, `primary=ACCENT_PRIMARY`, `secondary=ACCENT_SECONDARY`, `ok=ACCENT_OK`, `focus=ACCENT_FOCUS`, `crit=ACCENT_CRIT`. |
| 13 | `fastfetch/config.jsonc` | `sed` anclado sobre `display.color` | `keys=ACCENT_PRIMARY`, `separator=ACCENT_SECONDARY`, `title=ACCENT_FOCUS`, `output=FG`; `display.key.type="both"` (ligaduras Nerd Font) y `separator=" │ "` se conservan. |
| 14 | `clock-rs/conf.toml` | `sed` anclado sobre `[general]` | `color=ACCENT_PRIMARY`. |
| 15 | `rcal/theme.toml` | `sed` anclado sobre `[themes.catppuccin_mocha]` | `bg=BG_ALT`, `panel_bg=BG`, `border/border_focused`, `primary/secondary/accent/danger`, `text_*`, `today_bg`, `selected_bg`, `tab_*`, `button_*` derivados de la paleta activa. |

No toca `.git`, no hace commits y no escribe archivos de estado propios.

## 3. Estado de las brechas iniciales

Todas las brechas detectadas en el diseño inicial están cerradas:

1. **`vitbar` sin recompilación**: los colores viven en `vitbar/config` y se
   recargan por `SIGHUP`; `vitbar.c` y `~/.local/bin/vitbar` no cambian de
   hash ni mtime al cambiar de tema.
2. **`cava/config`**, **`btop/themes/active.theme`**, **`startpage/index.html`**
   y **`starship/starship.toml`** consumen `themes/active`.
3. **Menú de temas**: `theme_menu.sh` (`ALT+t`) lista automáticamente los ocho
   temas de `themes/*.sh`.
4. **`waybar/style.css`** y los archivos GTK/Qt (`gtk/`, `qt/`) siguen con su
   estética propia al ser fallback; no forman parte del pipeline de temas.

## 4. Criterios de aceptación para "sistema de temas completo"

Se considera completo cuando **todas** estas condiciones se verifican sin
tocar código C ni recompilar:

- [x] `themes/active` puede cambiarse desde un menú (`theme_menu.sh` con
      `fuzzel --dmenu` o fallback `rofi -dmenu`) enlazado a `ALT+t`.
- [x] `vitbar` lee colores desde `vitbar/config` (11 claves `color_*`),
      `theme_apply.sh` edita ese archivo y `pkill -HUP -x vitbar` aplica la
      paleta al instante; `vitbar.c` y `~/.local/bin/vitbar` no cambian de
      mtime al cambiar de tema.
- [x] `cava/config`, `btop` (tema activo generado/derivado),
      `startpage/index.html` y `starship/starship.toml` reflejan `themes/active`.
- [x] Los ocho temas (`dark-pastel-neon`, `catppuccin-mocha`, `tokyo-night`,
      `dark-pastels`, `dark-pride`, `challenger-deep`, `github-dark-hc` y
      `hardhacker`) pasan el gate de `docs/sdd/03-verification-gates.md` ida y
      vuelta, dejando `active` en `dark-pastel-neon.sh`.
- [x] Los cambios locales de `btop/btop.conf` (`terminal_sync=false`,
      `shown_boxes`, `nvml_measure_pcie_speeds=false`) sobreviven a cada tema.
- [x] Cero dependencias nuevas en el pipeline: solo `sh`, `sed`, `awk`, `cmp`
      y utilidades ya presentes.
