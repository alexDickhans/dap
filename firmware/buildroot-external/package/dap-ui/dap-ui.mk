################################################################################
#
# dap-ui - 640x480 player. DRM/KMS, no X.
#
################################################################################

DAP_UI_SITE = $(BR2_EXTERNAL_DAP_PATH)/package/dap-ui
DAP_UI_SITE_METHOD = local
DAP_UI_LICENSE = GPL-2.0
DAP_UI_DEPENDENCIES = libdrm

define DAP_UI_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" \
		CFLAGS="$(TARGET_CFLAGS) -Wall -Wextra -Isrc" \
		DRM_INCLUDE="-I$(STAGING_DIR)/usr/include/libdrm" \
		LDFLAGS="$(TARGET_LDFLAGS)"
endef

define DAP_UI_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dap-ui $(TARGET_DIR)/usr/bin/dap-ui
	$(INSTALL) -D -m 0644 $(@D)/demo-cover.jpg \
		$(TARGET_DIR)/usr/share/dap-ui/demo-cover.jpg
endef

$(eval $(generic-package))
