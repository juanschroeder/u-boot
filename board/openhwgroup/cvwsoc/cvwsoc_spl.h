/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef __CVWSOC_SPL_H
#define __CVWSOC_SPL_H

#include <linux/const.h>
#ifndef __ASSEMBLY__
#include <linux/compiler.h>
#endif

#define CVWSOC_OPENSBI_LOAD_ADDR    _AC(0x80000000, UL)
#define CVWSOC_CLINT_BASE          (CONFIG_CVWSOC_SPL_TIMER_COUNTER - 0xbff8)
#define CVWSOC_OPENSBI_SIZE         0x00100000UL
#define CVWSOC_UBOOT_LOAD_ADDR      0x80200000UL
#define CVWSOC_UBOOT_SIZE           0x00200000UL
#define CVWSOC_KERNEL_LOAD_ADDR     0x80400000UL
#define CVWSOC_KERNEL_SIZE          0x03000000UL
#define CVWSOC_DTB_LOAD_ADDR        ((unsigned long)CONFIG_CVWSOC_SPL_DTB_LOAD_ADDR)
#define CVWSOC_DTB_SIZE             0x00010000UL

#define CVWSOC_OPENSBI_PARTITION    "opensbi"
#define CVWSOC_UBOOT_PARTITION      "u-boot"
#define CVWSOC_DTB_PARTITION        "fdt"
#define CVWSOC_OPENSBI_FILENAME     "fw_jump.bin"
#define CVWSOC_UBOOT_FILENAME       "u-boot.bin"
#define CVWSOC_KERNEL_FILENAME      "linux.bin"
#define CVWSOC_DTB_FILENAME         "cvwsoc.dtb"

#ifndef __ASSEMBLY__
int cvwsoc_spl_init_regions(void);
void __noreturn cvwsoc_spl_jump(void);
void cvwsoc_spl_net(void);
void cvwsoc_spl_sd(void);
#endif

#endif
