################################################################################
#
# bq25601 — USB500 until the UDC is configured, then 2 A.
#
################################################################################

BQ25601_SITE = $(BR2_EXTERNAL_DAP_PATH)/package/bq25601
BQ25601_SITE_METHOD = local
BQ25601_LICENSE = GPL-2.0

define BQ25601_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS) -Wall -Wextra -Isrc"
endef

define BQ25601_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/bq25601 $(TARGET_DIR)/usr/sbin/bq25601
endef

$(eval $(generic-package))
