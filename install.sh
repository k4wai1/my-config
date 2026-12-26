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
link_path "$DOTFILES/mako" "$CONFIG/mako"
link_path "$DOTFILES/foot" "$CONFIG/foot"
link_path "$DOTFILES/startpage" "$CONFIG/startpage"
link_path "$DOTFILES/btop/themes/catppuccin_mocha.theme" "$CONFIG/btop/themes/catppuccin_mocha.theme"
link_path "$DOTFILES/btop/btop.conf" "$CONFIG/btop/btop.conf"
link_path "$DOTFILES/cava/config" "$CONFIG/cava/config"

echo "==> Ajustando permisos"
chmod +x "$DOTFILES"/mango/scripts/*.sh
chmod +x "$DOTFILES"/waybar/scripts/*.sh
chmod +x "$DOTFILES/install.sh" "$DOTFILES/make_share_zip.sh" "$HOME/.dotfiles_rebuild.sh"

install_vitbar

echo "==> Instalación completa. Reinicia MangoWC o pulsa SUPER+r."
