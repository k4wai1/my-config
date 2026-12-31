#!/usr/bin/env bash
set -euo pipefail

DOTFILES="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
CONFIG="$HOME/.config"
BACKUP="$CONFIG/backup_pre_dotfiles"
HOST_NAME="$(hostname)"

if [ "$HOST_NAME" = "shore" ]; then
    PROFILE="shore"
else
    PROFILE="high-end"
fi

echo "==> Hostname: $HOST_NAME"
echo "==> Perfil detectado: $PROFILE"

mkdir -p "$BACKUP" "$CONFIG/mango" "$CONFIG/btop/themes" "$CONFIG/cava"

backup_and_remove() {
    local target="$1"
    local name
    name="$(basename "$target")"
    if [ -e "$target" ] && [ ! -L "$target" ]; then
        cp -a "$target" "$BACKUP/${name}.pre_install" 2>/dev/null || true
        rm -rf "$target"
    fi
}

link_path() {
    local source="$1"
    local target="$2"
    backup_and_remove "$target"
    ln -sfn "$source" "$target"
    echo "    enlazado: $target -> $source"
}

install_mtp_automount() {
    echo "==> Compilando mtp_automount"
    if command -v gcc >/dev/null 2>&1 &&
       command -v pkg-config >/dev/null 2>&1 &&
       pkg-config --exists gio-2.0 2>/dev/null; then
        mkdir -p "$HOME/.local/bin"
        gcc -O2 -Wall -Wextra -o "$HOME/.local/bin/mtp_automount" \
            "$DOTFILES/mango/scripts/mtp_automount.c" \
            $(pkg-config --cflags --libs gio-2.0)
        echo "    mtp_automount instalado en $HOME/.local/bin/mtp_automount"
    else
        echo "    aviso: no se pudo compilar mtp_automount (falta gcc o glib-devel)"
    fi
}

install_vitbar() {
    echo "==> Compilando vitbar"
    if command -v pkg-config >/dev/null 2>&1 &&
       pkg-config --exists pixman-1 wayland-client wayland-cursor fcft fontconfig 2>/dev/null &&
       make -C "$DOTFILES/vitbar" >/dev/null 2>&1; then
        make -C "$DOTFILES/vitbar" install PREFIX="$HOME/.local" >/dev/null
        echo "    vitbar instalado en $HOME/.local/bin/vitbar"
    elif [ -x "$DOTFILES/vitbar/vitbar" ]; then
        install -Dm755 "$DOTFILES/vitbar/vitbar" "$HOME/.local/bin/vitbar"
        echo "    usando binario vitbar precompilado en $HOME/.local/bin/vitbar"
    else
        echo "    aviso: no se pudo compilar vitbar."
        echo "    instala: pixman-devel wayland-devel wayland-protocols fcft-devel fontconfig-devel"
    fi
}

generate_config() {
    local profile="$1"
    local output="$2"
    {
        cat "$DOTFILES/mango/profiles/${profile}.conf"
        printf '\n'
        cat "$DOTFILES/mango/config.base.conf"
    } > "$output"
    chmod 644 "$output"
    echo "==> Config generada: $output (perfil $profile)"
}

generate_config "$PROFILE" "$CONFIG/mango/config.conf"

sed "s|@DOTFILES@|$DOTFILES|g" > "$HOME/.dotfiles_rebuild.sh" <<'REBUILD'
#!/usr/bin/env bash
set -euo pipefail
DOTFILES="@DOTFILES@"
if [ "$(hostname)" = "shore" ]; then
    PROFILE="shore"
else
    PROFILE="high-end"
fi
{
    cat "$DOTFILES/mango/profiles/${PROFILE}.conf"
    printf '\n'
    cat "$DOTFILES/mango/config.base.conf"
} > "$HOME/.config/mango/config.conf"
echo "MangoWC rebuild: perfil $PROFILE"
REBUILD
chmod +x "$HOME/.dotfiles_rebuild.sh"

echo "==> Creando enlaces simbólicos"
link_path "$DOTFILES/mango/scripts" "$CONFIG/mango/scripts"
link_path "$DOTFILES/waybar" "$CONFIG/waybar"
link_path "$DOTFILES/vitbar" "$CONFIG/vitbar"
link_path "$DOTFILES/rofi" "$CONFIG/rofi"
link_path "$DOTFILES/fuzzel" "$CONFIG/fuzzel"
link_path "$DOTFILES/mako" "$CONFIG/mako"
link_path "$DOTFILES/foot" "$CONFIG/foot"
link_path "$DOTFILES/kitty" "$CONFIG/kitty"
link_path "$DOTFILES/alacritty" "$CONFIG/alacritty"
link_path "$DOTFILES/startpage" "$CONFIG/startpage"
link_path "$DOTFILES/gtk/gtk-3.0" "$CONFIG/gtk-3.0"
link_path "$DOTFILES/gtk/gtk-4.0" "$CONFIG/gtk-4.0"
link_path "$DOTFILES/qt/qt5ct" "$CONFIG/qt5ct"
link_path "$DOTFILES/qt/qt6ct" "$CONFIG/qt6ct"
link_path "$DOTFILES/starship/starship.toml" "$CONFIG/starship.toml"
mkdir -p "$CONFIG/fastfetch" "$HOME/.local/bin"
link_path "$DOTFILES/fastfetch/config.jsonc" "$CONFIG/fastfetch/config.jsonc"
link_path "$DOTFILES/fastfetch/logo.jpg" "$CONFIG/fastfetch/logo.jpg"
link_path "$DOTFILES/fastfetch/fastfetch.sh" "$HOME/.local/bin/fastfetch"
mkdir -p "$CONFIG/clock-rs" "$CONFIG/rcal"
link_path "$DOTFILES/clock-rs/conf.toml" "$CONFIG/clock-rs/conf.toml"
link_path "$DOTFILES/rcal/theme.toml" "$CONFIG/rcal/theme.toml"
link_path "$DOTFILES/bash/bashrc" "$HOME/.bashrc"
link_path "$DOTFILES/bash/bash_profile" "$HOME/.bash_profile"
link_path "$DOTFILES/zsh/zshrc" "$HOME/.zshrc"
link_path "$DOTFILES/zsh/zprofile" "$HOME/.zprofile"
link_path "$DOTFILES/btop/themes/catppuccin_mocha.theme" "$CONFIG/btop/themes/catppuccin_mocha.theme"
link_path "$DOTFILES/btop/themes/active.theme" "$CONFIG/btop/themes/active.theme"
link_path "$DOTFILES/btop/btop.conf" "$CONFIG/btop/btop.conf"
link_path "$DOTFILES/cava/config" "$CONFIG/cava/config"

seed_wallpapers() {
    local root="$HOME/Wallpapers" repo="$DOTFILES/wallpapers" old="$HOME/Pictures/Wallpapers"
    mkdir -p "$root/images" "$root/live"
    [ -d "$repo/images" ] && cp -rn "$repo/images/." "$root/images/" 2>/dev/null || true
    [ -d "$repo/live" ] && cp -rn "$repo/live/." "$root/live/" 2>/dev/null || true
    if [ -d "$old" ]; then
        mkdir -p "$root/images/migradas"
        while IFS= read -r -d '' src; do
            name="$(basename "$src")"
            dup=0
            while IFS= read -r -d '' dst; do
                if [ "$(basename "$dst")" = "$name" ] && cmp -s "$src" "$dst"; then
                    dup=1
                    break
                fi
            done < <(find "$root/images" -mindepth 2 -type f -print0)
            [ "$dup" = 1 ] && continue
            cp -n "$src" "$root/images/migradas/" 2>/dev/null || true
        done < <(find "$old" -maxdepth 2 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.jfif' -o -iname '*.webp' -o -iname '*.svg' -o -iname '*.gif' -o -iname '*.bmp' -o -iname '*.tif' -o -iname '*.tiff' -o -iname '*.avif' -o -iname '*.jxl' -o -iname '*.heic' -o -iname '*.webm' -o -iname '*.mp4' -o -iname '*.mkv' -o -iname '*.mov' -o -iname '*.m4v' -o -iname '*.avi' \) -print0)
    fi
    echo "==> Fondos preparados en $root"
}

install_mignon_icons() {
    local icons_root="$HOME/.local/share/icons"
    local repo="$icons_root/Mignon-icon-theme"
    mkdir -p "$icons_root"
    if [ -d "$repo/.git" ]; then
        git -C "$repo" pull --ff-only >/dev/null 2>&1 || true
    else
        git clone --depth 1 https://github.com/igorfmoraes/Mignon-icon-theme.git "$repo"
    fi
    if [ ! -f "$icons_root/Mignon-pastel/index.theme" ]; then
        ( cd "$repo" && printf 'n\n' | ./install.sh ) || true
    fi
    echo "==> Iconos Mignon-pastel en $icons_root"
}

install_mignon_icons

seed_wallpapers

echo "==> Ajustando permisos"
chmod +x "$DOTFILES"/mango/scripts/*.sh "$DOTFILES/mango/scripts/wallpaperctl"
chmod +x "$DOTFILES"/waybar/scripts/*.sh
chmod +x "$DOTFILES"/vitbar/scripts/*.sh
chmod +x "$DOTFILES/install.sh" "$DOTFILES/make_share_zip.sh" "$HOME/.dotfiles_rebuild.sh"

install_vitbar
install_mtp_automount

echo "==> Instalación completa. Reinicia MangoWC o pulsa SUPER+r."
