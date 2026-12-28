LABWC_VERSION = 0.20.3
LABWC_SITE = https://github.com/labwc/labwc/archive/$(LABWC_VERSION)
LABWC_LICENSE = GPL-2.0
LABWC_LICENSE_FILES = LICENSE
LABWC_DEPENDENCIES = host-pkgconf wlroots cairo pango libglib2 libpng libxml2 xcb-util-wm
LABWC_CONF_OPTS = -Dxwayland=enabled -Dicon=disabled -Dsvg=disabled \
	-Dnls=disabled -Dman-pages=disabled -Dtest=disabled

$(eval $(meson-package))
