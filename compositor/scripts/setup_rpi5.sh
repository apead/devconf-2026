#!/usr/bin/env bash
# setup_rpi5.sh — Install pyramid-compositor build dependencies on Raspberry Pi OS Bookworm
set -euo pipefail

echo "==> Updating package lists..."
sudo apt-get update

echo "==> Installing build tools..."
sudo apt-get install -y \
    build-essential \
    meson \
    ninja-build \
    pkg-config \
    libwayland-bin \
    wayland-protocols

echo "==> Installing compositor libraries..."
sudo apt-get install -y \
    libwlroots-dev \
    libwayland-dev \
    libxkbcommon-dev \
    libpixman-1-dev \
    libinput-dev \
    libvulkan-dev

echo "==> Installing OpenGL ES / EGL..."
sudo apt-get install -y \
    libgles2-mesa-dev \
    libegl1-mesa-dev

echo "==> Installing optional runtime tools..."
sudo apt-get install -y \
    foot \
    mpv \
    glmark2-es2-wayland

echo "==> Adding $USER to video, render, input and tty groups..."
sudo usermod -aG video,render,input,tty "$USER"
echo "    Group membership updated. You may need to log out and back in for"
echo "    manual runs. The display manager session handles this automatically."

# ── Session wrapper ──────────────────────────────────────────────────────────
# The wrapper sets RPi5-specific env vars before execing the compositor.
WRAPPER_SRC="$(dirname "$0")/pyramid-compositor-session"
WRAPPER_DST="/usr/local/bin/pyramid-compositor-session"
if [ -f "$WRAPPER_SRC" ]; then
    echo "==> Installing session wrapper to $WRAPPER_DST..."
    sudo install -m 0755 "$WRAPPER_SRC" "$WRAPPER_DST"
else
    echo "WARNING: $WRAPPER_SRC not found — auto-login session may not work."
fi

# ── Wayland session .desktop file ────────────────────────────────────────────
SESSION_DIR="/usr/share/wayland-sessions"
DESKTOP_FILE="$SESSION_DIR/pyramid-compositor.desktop"

echo "==> Registering Wayland session..."
sudo mkdir -p "$SESSION_DIR"
sudo tee "$DESKTOP_FILE" > /dev/null <<'EOF'
[Desktop Entry]
Name=Pyramid Hologram
Comment=Hologram pyramid Wayland compositor
Exec=/usr/local/bin/pyramid-compositor-session
Type=Application
DesktopNames=pyramid-compositor
EOF
echo "    Session registered at $DESKTOP_FILE"

# ── lightdm auto-login ───────────────────────────────────────────────────────
read -r -p "==> Configure lightdm to auto-login as $USER into the pyramid session? [y/N] " AUTOLOGIN
if [[ "$AUTOLOGIN" =~ ^[Yy]$ ]]; then
    LIGHTDM_CONF="/etc/lightdm/lightdm.conf.d/50-pyramid-autologin.conf"
    sudo mkdir -p /etc/lightdm/lightdm.conf.d
    sudo tee "$LIGHTDM_CONF" > /dev/null <<EOF
[Seat:*]
autologin-user=$USER
autologin-session=pyramid-compositor
autologin-user-timeout=0
EOF
    echo "    Auto-login configured. Reboot to activate."
else
    echo "    Skipped. You can select 'Pyramid Hologram' from the login screen session list."
fi

echo ""
echo "==> Done. Build with:"
echo "    meson setup build && ninja -C build"
echo "    sudo ninja -C build install"
echo ""
echo "    Then reboot (if auto-login was configured), or select 'Pyramid Hologram'"
echo "    at the login screen."
