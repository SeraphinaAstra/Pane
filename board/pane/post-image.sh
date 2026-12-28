#!/bin/sh
# Assemble a UEFI disk image: ESP (GRUB + kernel) and the root filesystem.
set -e
HERE="$(dirname "$0")"
UUID=$(dumpe2fs "$BINARIES_DIR/rootfs.ext2" 2>/dev/null | sed -n 's/^Filesystem UUID: *\(.*\)/\1/p')
sed "s/UUID_TMP/$UUID/g" "$HERE/grub.cfg" > "$BINARIES_DIR/efi-part/EFI/BOOT/grub.cfg"
sed "s/UUID_TMP/$UUID/g" "$HERE/genimage.cfg" > "$BINARIES_DIR/genimage.cfg"
support/scripts/genimage.sh -c "$BINARIES_DIR/genimage.cfg"
