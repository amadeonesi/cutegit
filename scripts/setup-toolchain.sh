#!/usr/bin/env bash
# Builds and installs cutefish-toolkit, the only Cutefish component an
# application needs to compile against. Debian 13 (trixie) is the tested
# platform; other distributions need the equivalents of these packages
# (see https://cutefish.org/docs/building).
#
# Usage: scripts/setup-toolchain.sh [workspace]   (default: ~/cutefish)
set -Eeuo pipefail

workspace="${1:-$HOME/cutefish}"

sudo apt update
sudo apt install -y git cmake ninja-build pkg-config clang python3 gettext curl minisign \
    libwayland-dev libwayland-bin wayland-protocols \
    libegl-dev libgles-dev libgbm-dev libdrm-dev \
    libxkbcommon-dev libinput-dev libseat-dev libudev-dev libsystemd-dev libpam0g-dev \
    libfontconfig-dev libfreetype-dev libharfbuzz-dev libicu-dev libexpat1-dev \
    libpng-dev libjpeg-dev zlib1g-dev libwebp-dev libtiff-dev libheif-dev libjxl-dev \
    liblcms2-dev libopenjp2-7-dev libhwy-dev libabsl-dev \
    libpipewire-0.3-dev libspa-0.2-dev \
    libavcodec-dev libavformat-dev libavutil-dev libswscale-dev libva-dev \
    libxcb1-dev libxcb-composite0-dev libxcb-xfixes0-dev libxcb-shape0-dev libxcb-sync-dev \
    libarchive-dev libfuse3-dev libmtp-dev libsmbclient-dev libssh-dev libzip-dev \
    libcrypt-dev libxcursor-dev libpcre2-dev gtk-update-icon-cache

mkdir -p "$workspace"
cd "$workspace"

[[ -d cutefish-toolkit ]] || git clone https://github.com/cutefishos/cutefish-toolkit.git
git -C cutefish-toolkit pull --ff-only

# Downloads a pinned Skia; the longest step of the build follows from it.
cutefish-toolkit/scripts/fetch-skia.sh

# Everything installs into /usr: the session and the compositor trust their
# programs by their /usr/bin paths, and other prefixes do not work.
cmake -S cutefish-toolkit -B build/cutefish-toolkit -DCMAKE_INSTALL_PREFIX=/usr \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/cutefish-toolkit --parallel "$(nproc)"
sudo cmake --install build/cutefish-toolkit

echo "cutefish-toolkit is installed. Build the app with scripts/build.sh."
