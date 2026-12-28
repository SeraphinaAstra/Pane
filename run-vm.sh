#!/bin/sh
# Boot the built image in QEMU.
cd "$(dirname "$0")/output/images" || exit 1
exec qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 2G \
	-kernel bzImage -append "root=/dev/vda rw console=ttyS0 quiet" \
	-drive file=rootfs.ext4,if=virtio,format=raw \
	-device virtio-vga-gl -display gtk,gl=on \
	-device virtio-keyboard-pci -device virtio-tablet-pci \
	-nic user -serial mon:stdio
