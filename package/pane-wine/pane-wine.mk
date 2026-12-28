PANE_WINE_VERSION = 11.0
PANE_WINE_SOURCE = wine-$(PANE_WINE_VERSION).tar.xz
PANE_WINE_SITE = https://dl.winehq.org/wine/source/11.0
PANE_WINE_LICENSE = LGPL-2.1+
PANE_WINE_LICENSE_FILES = COPYING.LIB LICENSE

# Prebuilt cross compiler for the Windows (PE) half of Wine
PANE_WINE_MINGW = llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64
PANE_WINE_EXTRA_DOWNLOADS = https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/$(PANE_WINE_MINGW).tar.xz
PANE_WINE_MINGW_PATH = $(BR_PATH):$(@D)/$(PANE_WINE_MINGW)/bin

PANE_WINE_DEPENDENCIES = host-bison host-flex host-wine freetype fontconfig \
	alsa-lib gnutls xlib_libX11 xlib_libXcomposite xlib_libXcursor \
	xlib_libXext xlib_libXfixes xlib_libXi xlib_libXrandr xlib_libXrender

define PANE_WINE_EXTRACT_MINGW
	$(TAR) -C $(@D) -xf $(PANE_WINE_DL_DIR)/$(PANE_WINE_MINGW).tar.xz
endef
PANE_WINE_POST_EXTRACT_HOOKS += PANE_WINE_EXTRACT_MINGW

PANE_WINE_CONF_ENV = PATH="$(PANE_WINE_MINGW_PATH)"
PANE_WINE_MAKE_ENV = PATH="$(PANE_WINE_MINGW_PATH)"
PANE_WINE_INSTALL_TARGET_OPTS = DESTDIR=$(TARGET_DIR) install-lib

PANE_WINE_CONF_OPTS = \
	--with-wine-tools=$(BUILD_DIR)/host-wine-$(WINE_VERSION) \
	--enable-archs=i386,x86_64 \
	--with-mingw --with-x --disable-tests --enable-nls \
	--without-wayland --without-vulkan --without-opengl \
	--without-capi --without-coreaudio --without-gettext \
	--without-gphoto --without-opencl --without-oss

# Cross builds with --with-wine-tools do not install the launcher
define PANE_WINE_INSTALL_LAUNCHER
	ln -sf ../lib/wine/x86_64-unix/wine $(TARGET_DIR)/usr/bin/wine
endef
PANE_WINE_POST_INSTALL_TARGET_HOOKS += PANE_WINE_INSTALL_LAUNCHER

$(eval $(autotools-package))
