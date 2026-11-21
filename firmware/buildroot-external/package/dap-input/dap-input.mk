################################################################################
#
# dap-input — USB keyboard stand-in for the click wheel.
#
################################################################################

DAP_INPUT_SITE = $(BR2_EXTERNAL_DAP_PATH)/package/dap-input
DAP_INPUT_SITE_METHOD = local
DAP_INPUT_LICENSE = GPL-2.0

define DAP_INPUT_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS) -Wall -Wextra -Isrc"
endef

define DAP_INPUT_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dap-input $(TARGET_DIR)/usr/bin/dap-input
endef

$(eval $(generic-package))
