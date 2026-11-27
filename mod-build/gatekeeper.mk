######################################
#
# gatekeeper
#
######################################

# Buildroot recipe for mod-plugin-builder and the MOD Cloud Builder
# (builder.mod.audio/buildroot). Upload this file as is: the builder takes the
# bundle name from the file name. `make release` bumps the tag below.

GATEKEEPER_VERSION = v0.1.1
GATEKEEPER_SITE = https://github.com/stefdoerr/gatekeeper.git
GATEKEEPER_SITE_METHOD = git
GATEKEEPER_GIT_SUBMODULES = y
GATEKEEPER_BUNDLES = gatekeeper.lv2

# needed for submodules support (dpf)
GATEKEEPER_PRE_DOWNLOAD_HOOKS += MOD_PLUGIN_BUILDER_DOWNLOAD_WITH_SUBMODULES

GATEKEEPER_TARGET_MAKE = $(TARGET_MAKE_ENV) $(TARGET_CONFIGURE_OPTS) $(MAKE) -C $(@D) PLUGIN_FORMATS=lv2

define GATEKEEPER_BUILD_CMDS
	$(GATEKEEPER_TARGET_MAKE)
endef

define GATEKEEPER_INSTALL_TARGET_CMDS
	install -d $(TARGET_DIR)/usr/lib/lv2
	cp -rL $(@D)/bin/gatekeeper.lv2 $(TARGET_DIR)/usr/lib/lv2/
endef

$(eval $(generic-package))
