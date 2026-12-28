# To fix later

- Command Prompt says "Microsoft Windows". Patch Wine's cmd banner to say Pane.
- File Explorer shows `Z:` and `/`. Remove the `Z:` mapping when the prefix is
  created and check nothing depends on it. Other Unix folder entries need hiding too.
- Root has no password.
- Timezone is hardcoded to America/Toronto.
