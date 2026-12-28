# Plan

1. Volume and network controls in the panel, very loud startup sound
2. Installer (virtual USB stick to virtual disk)
3. Opening things by double-click, never a terminal:
   `.exe`/`.msi` through Wine, AppImages and ELF binaries made executable
   automatically. AppImages also need FUSE and common desktop libraries.
4. Settings app
5. PowerShell
6. Flatpak as "the store". There is no other package manager.
7. Firefox, DXVK, games, remaining jokes

# To fix later

- Command Prompt says "Microsoft Windows". Patch Wine's cmd banner to say Pane.
- File Explorer shows `Z:` and `/`. Remove the `Z:` mapping and hide Unix folders.
- Root has no password.
- Timezone is hardcoded to America/Toronto.
