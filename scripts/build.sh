#!/usr/bin/env bash
# Configures, builds and installs CuteGit into /usr.
set -Eeuo pipefail

cd "$(dirname "$0")/.."

cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel "$(nproc)"
sudo cmake --install build
