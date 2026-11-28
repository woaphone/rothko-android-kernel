# SPDX-License-Identifier: GPL-2.0
obj-$(CONFIG_MTK_UARTHUB) += uarthub_drv.o
uarthub_drv-y := common/uarthub_drv_core.o common/uarthub_drv_debug.o 		 common/uarthub_drv_ut_test.o common/uarthub_drv_export.o 		 common/platform/6989/mt6989.o common/platform/6989/mt6989_debug.o
ccflags-y += -I$(src)/common
ccflags-y += -I$(srctree)/drivers/gpu/drm/mediatek/mt6989/mediatek_v2
