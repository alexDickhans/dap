################################################################################
#
# es9038q2m — out-of-tree I2S-slave codec. No register program.
#
################################################################################

ES9038Q2M_VERSION = 0.1
ES9038Q2M_SITE = $(BR2_EXTERNAL_DAP_PATH)/package/es9038q2m
ES9038Q2M_SITE_METHOD = local
ES9038Q2M_LICENSE = GPL-2.0

ES9038Q2M_MODULE_SUBDIRS = .

$(eval $(kernel-module))
$(eval $(generic-package))
