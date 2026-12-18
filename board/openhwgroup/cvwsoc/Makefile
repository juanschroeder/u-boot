# SPDX-License-Identifier: GPL-2.0+
#
# Copyright (C) 2026, Juan Schroeder <jcschroeder@gmail.com>

ifdef CONFIG_XPL_BUILD
obj-$(CONFIG_CVWSOC_SPL) += cvwsoc_spl.o spl_harts.o
obj-$(CONFIG_CVWSOC_SPL_NET) += cvwsoc_spl_net.o
obj-$(CONFIG_CVWSOC_SPL_SD) += cvwsoc_spl_sd.o
else
obj-y += cvwsoc_generic.o
endif
