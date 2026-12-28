PKG = wayland-client pangocairo
CFLAGS += -Wall -Wextra
SCANNER ?= wayland-scanner
PKG_CONFIG ?= pkg-config
XDG ?= $(shell $(PKG_CONFIG) --variable=pkgdatadir wayland-protocols)/stable/xdg-shell/xdg-shell.xml

pane-shell: pane-shell.c layer.h layer.c foreign.h foreign.c xdg.c
	$(CC) $(CFLAGS) -o $@ pane-shell.c layer.c foreign.c xdg.c $(LDFLAGS) `$(PKG_CONFIG) --cflags --libs $(PKG)`
layer.h:
	$(SCANNER) client-header wlr-layer-shell-unstable-v1.xml $@
layer.c:
	$(SCANNER) private-code wlr-layer-shell-unstable-v1.xml $@
foreign.h:
	$(SCANNER) client-header wlr-foreign-toplevel-management-unstable-v1.xml $@
foreign.c:
	$(SCANNER) private-code wlr-foreign-toplevel-management-unstable-v1.xml $@
xdg.c:
	$(SCANNER) private-code $(XDG) $@

pane-splash: pane-splash.c
	$(CC) $(CFLAGS) -o $@ pane-splash.c $(LDFLAGS) `$(PKG_CONFIG) --cflags --libs cairo`

all: pane-shell pane-splash
.DEFAULT_GOAL := all
