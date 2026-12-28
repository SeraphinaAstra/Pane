#!/bin/sh
# Build the Pane disk image. Usage: ./build.sh [make target]
set -e
cd "$(dirname "$0")"
[ -d buildroot ] || git clone --depth 1 -b 2026.11 https://gitlab.com/buildroot.org/buildroot.git
export BR2_DL_DIR="$PWD/dl" BR2_CCACHE_DIR="$PWD/.ccache"
[ -f output/.config ] || make -C buildroot O="$PWD/output" BR2_EXTERNAL="$PWD" pane_defconfig
exec make -C output BR2_JLEVEL="${JOBS:-$(nproc)}" "$@"
