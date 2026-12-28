# Pane

A joke OS that wants to be daily drivable: a from-source Linux (Buildroot, no
base distro) with OpenRC, dash as `/bin/sh`, labwc and Wine.

    ./build.sh      # first build takes a long time
    ./run-vm.sh     # boot it in QEMU

## Status

Milestone 2: a UEFI disk image (`output/images/disk.img`) that boots itself, with NVMe, USB, Intel network and Intel audio drivers.
A taskbar with a Start menu, a window list, a clock and the activation watermark.

`tools/vmtest.py` boots the image headless, clicks and takes screenshots.
