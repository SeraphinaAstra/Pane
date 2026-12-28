#!/bin/sh
# Boot the disk image in QEMU the way a PC would: UEFI, NVMe, USB, Intel NIC and audio.
cd "$(dirname "$0")/output/images" || exit 1
CODE=${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}
[ -f efi-vars.fd ] || cp "${OVMF_VARS:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}" efi-vars.fd
exec qemu-system-x86_64 -machine q35 -enable-kvm -cpu host -smp 4 -m 4G \
	-drive if=pflash,format=raw,readonly=on,file="$CODE" \
	-drive if=pflash,format=raw,file=efi-vars.fd \
	-drive file=disk.img,if=none,id=disk,format=raw -device nvme,drive=disk,serial=pane \
	-device virtio-vga-gl -display gtk,gl=on \
	-device qemu-xhci -device usb-kbd -device usb-tablet \
	-nic user,model=e1000e \
	-audiodev "${AUDIO:-pipewire},id=snd" -device ich9-intel-hda -device hda-duplex,audiodev=snd \
	-serial mon:stdio
