#!/usr/bin/env bash
set -euo pipefail

REPO="iwillbemicrosoftceo/PrismDeck"
API_URL="https://api.github.com/repos/${REPO}/releases/latest"

echo "==> Installing PrismDeck..."

ARCH="$(uname -m)"
case "$ARCH" in
  x86_64|amd64)
    DEB_ARCH="amd64"
    RPM_ARCH="x86_64"
    APPIMAGE_ARCH="x86_64"
    ;;
  aarch64|arm64)
    DEB_ARCH="arm64"
    RPM_ARCH="aarch64"
    APPIMAGE_ARCH="aarch64"
    ;;
  *)
    echo "Unsupported architecture: $ARCH"
    exit 1
    ;;
esac

if [ -f /etc/os-release ]; then
  . /etc/os-release
  DISTRO_ID="${ID:-unknown}"
  DISTRO_LIKE="${ID_LIKE:-}"
else
  DISTRO_ID="unknown"
  DISTRO_LIKE=""
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

fetch_asset_url() {
  local pattern="$1"
  curl -fsSL "$API_URL" \
    | grep -Eo '"browser_download_url":[[:space:]]*"[^"]+"' \
    | cut -d'"' -f4 \
    | grep -E "$pattern" \
    | head -n 1 || true
}

install_appimage() {
  local url
  url="$(fetch_asset_url ".*${APPIMAGE_ARCH}\.AppImage$")"
  if [ -z "$url" ]; then
    echo "Could not find an AppImage release asset for ${APPIMAGE_ARCH}."
    exit 1
  fi
  mkdir -p "$HOME/.local/bin" "$HOME/.local/share/applications"
  local target="$HOME/.local/bin/prismdeck"
  echo "==> Downloading AppImage from $url"
  curl -fL "$url" -o "$target"
  chmod +x "$target"

  cat > "$HOME/.local/share/applications/prismdeck.desktop" << EOF
[Desktop Entry]
Name=PrismDeck
Comment=Steam-integrated & controller-first Minecraft launcher
Exec=${target} %U
Terminal=false
Type=Application
Categories=Game;
EOF
  echo "==> Installed PrismDeck AppImage to $target"
}

if command -v nix >/dev/null 2>&1 && [[ "$DISTRO_ID" == "nixos" ]]; then
  echo "==> Detected NixOS; installing via nix profile..."
  nix profile install "github:${REPO}"
  exit 0
fi

if command -v apt-get >/dev/null 2>&1 && { [[ "$DISTRO_ID" =~ ^(debian|ubuntu|linuxmint|pop|neon)$ ]] || [[ "$DISTRO_LIKE" =~ debian|ubuntu ]]; }; then
  url="$(fetch_asset_url "prismdeck_.*_${DEB_ARCH}\.deb$")"
  if [ -n "$url" ]; then
    curl -fL "$url" -o "$TMP_DIR/prismdeck.deb"
    sudo apt-get update
    sudo apt-get install -y "$TMP_DIR/prismdeck.deb"
    echo "==> Installed PrismDeck via apt!"
    exit 0
  fi
elif command -v dnf >/dev/null 2>&1 && { [[ "$DISTRO_ID" =~ ^(fedora|rhel|centos|rocky|almalinux|nobara)$ ]] || [[ "$DISTRO_LIKE" =~ fedora|rhel ]]; }; then
  url="$(fetch_asset_url "prismdeck-.*${RPM_ARCH}\.rpm$")"
  if [ -n "$url" ]; then
    curl -fL "$url" -o "$TMP_DIR/prismdeck.rpm"
    sudo dnf install -y "$TMP_DIR/prismdeck.rpm"
    echo "==> Installed PrismDeck via dnf!"
    exit 0
  fi
elif command -v pacman >/dev/null 2>&1 && { [[ "$DISTRO_ID" =~ ^(arch|manjaro|endeavouros|steamos|cachyos)$ ]] || [[ "$DISTRO_LIKE" =~ arch ]]; }; then
  url="$(fetch_asset_url "prismdeck-.*${APPIMAGE_ARCH}\.pkg\.tar\.zst$")"
  if [ -n "$url" ]; then
    curl -fL "$url" -o "$TMP_DIR/prismdeck.pkg.tar.zst"
    sudo pacman -U --noconfirm "$TMP_DIR/prismdeck.pkg.tar.zst"
    echo "==> Installed PrismDeck via pacman!"
    exit 0
  fi
elif command -v apk >/dev/null 2>&1 && [[ "$DISTRO_ID" == "alpine" ]]; then
  url="$(fetch_asset_url "prismdeck-.*${APPIMAGE_ARCH}\.apk$")"
  if [ -n "$url" ]; then
    curl -fL "$url" -o "$TMP_DIR/prismdeck.apk"
    sudo apk add --allow-untrusted "$TMP_DIR/prismdeck.apk"
    echo "==> Installed PrismDeck via apk!"
    exit 0
  fi
fi

install_appimage
