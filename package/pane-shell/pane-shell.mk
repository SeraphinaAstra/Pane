PANE_SHELL_VERSION = 1
PANE_SHELL_SITE = $(BR2_EXTERNAL_PANE_PATH)/src/pane-shell
PANE_SHELL_SITE_METHOD = local
PANE_SHELL_DEPENDENCIES = host-pkgconf host-wayland wayland wayland-protocols pango cairo

define PANE_SHELL_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) all $(TARGET_CONFIGURE_OPTS) \
		SCANNER=$(HOST_DIR)/bin/wayland-scanner \
		PKG_CONFIG="$(PKG_CONFIG_HOST_BINARY)" \
		XDG=$(STAGING_DIR)/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml
endef
define PANE_SHELL_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/pane-shell $(TARGET_DIR)/usr/bin/pane-shell
	$(INSTALL) -D -m 0755 $(@D)/pane-splash $(TARGET_DIR)/usr/bin/pane-splash
endef

$(eval $(generic-package))
