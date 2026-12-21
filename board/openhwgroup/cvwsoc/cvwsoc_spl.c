// SPDX-License-Identifier: GPL-2.0+

#include <hang.h>
#include <fdtdec.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <init.h>
#include <linux/string.h>
#include <lmb.h>
#include <spl.h>
#include <stdio.h>

#include "cvwsoc_spl.h"

#if IS_ENABLED(CONFIG_CVWSOC_SPL_LITEDRAM)
int sdram_init(void);
#endif

DECLARE_GLOBAL_DATA_PTR;

/* Keep the small legacy console/timer, with independently described DT rates. */
unsigned long cvwsoc_spl_uart_clock(void)
{
	static unsigned long rate;
	int node;
	const fdt32_t *clocks;

	if (rate)
		return rate;
	node = fdt_path_offset(gd->fdt_blob, "/soc/uart@10000000");
	rate = fdtdec_get_int(gd->fdt_blob, node, "clock-frequency", 0);
	if (!rate) {
		clocks = fdt_getprop(gd->fdt_blob, node, "clocks", NULL);
		if (clocks) {
			node = fdt_node_offset_by_phandle(gd->fdt_blob,
						fdt32_to_cpu(*clocks));
			rate = fdtdec_get_int(gd->fdt_blob, node, "clock-frequency", 0);
		}
	}
	if (!rate)
		panic("SPL: missing UART clock in DT\n");
	return rate;
}

unsigned long cvwsoc_spl_timer_rate(void)
{
	static unsigned long rate;
	int node;

	if (rate)
		return rate;
	node = fdt_path_offset(gd->fdt_blob, "/cpus");
	rate = fdtdec_get_int(gd->fdt_blob, node, "timebase-frequency", 0);
	if (!rate)
		panic("SPL: missing CLINT timebase in DT\n");
	return rate;
}

extern char __data_start[], __data_end[], __data_load[];

void board_init_f(ulong dummy)
{
	memcpy(__data_start, __data_load, __data_end - __data_start);
}

u32 spl_boot_device(void)
{
	return BOOT_DEVICE_NONE;
}

static void __noreturn noinline cvwsoc_spl_idle(void)
{
	for (;;)
		asm volatile ("nop");
}

#if defined(CONFIG_CVWSOC_SPL_NET) || defined(CONFIG_CVWSOC_SPL_SD)
int cvwsoc_spl_init_regions(void)
{
	if (lmb_add(CVWSOC_OPENSBI_LOAD_ADDR, CVWSOC_OPENSBI_SIZE) ||
	    lmb_add(CVWSOC_DTB_LOAD_ADDR, CVWSOC_DTB_SIZE) ||
	    lmb_add(IS_ENABLED(CONFIG_CVWSOC_SPL_NET) ? CVWSOC_KERNEL_LOAD_ADDR : CVWSOC_UBOOT_LOAD_ADDR,
                    IS_ENABLED(CONFIG_CVWSOC_SPL_NET) ? CVWSOC_KERNEL_SIZE : CVWSOC_UBOOT_SIZE)) {
		puts("CVWSoC SPL: cannot register load regions\n");
		return -1;
	}

	return 0;
}

/* The embedded SPL DT describes the harts physically present on this board. */
static void cvwsoc_spl_release_harts(void)
{
	int cpus = fdt_path_offset(gd->fdt_blob, "/cpus");
	int node;
	ulong clint = CVWSOC_CLINT_BASE;

	/* Publish the loaded OpenSBI image and DTB before sending any wakeup. */
	asm volatile("fence iorw, iorw" ::: "memory");
	fdt_for_each_subnode(node, gd->fdt_blob, cpus) {
		const char *type = fdt_getprop(gd->fdt_blob, node, "device_type", NULL);
		int hart;

		if (!type || strcmp(type, "cpu"))
			continue;
		hart = fdtdec_get_int(gd->fdt_blob, node, "reg", -1);
		if (hart > 0)
			writel(1, (void __iomem *)(clint + 4UL * hart));
	}
}

void __noreturn cvwsoc_spl_jump(void)
{
	typedef void (*opensbi_entry_t)(ulong hartid, void *fdt);
	opensbi_entry_t entry = (opensbi_entry_t)CVWSOC_OPENSBI_LOAD_ADDR;

	printf("Jumping to OpenSBI at 0x%08lx\n", CVWSOC_OPENSBI_LOAD_ADDR);
	/* Make freshly loaded instructions visible before transferring control. */
	asm volatile("fence.i" ::: "memory");
	cvwsoc_spl_release_harts();
	entry(0, (void *)CVWSOC_DTB_LOAD_ADDR);

	puts("Failure jumping to OpenSBI. STOPPING.\n");
	hang();
}
#endif

void spl_board_init(void)
{
	preloader_console_init();
#if IS_ENABLED(CONFIG_CVWSOC_SPL_LITEDRAM)
	if (!sdram_init()) {
		puts("CVWSoC SPL: LiteDRAM initialization failed\n");
		hang();
	}
#endif
	if (IS_ENABLED(CONFIG_CVWSOC_SPL_NET))
		cvwsoc_spl_net();
	if (IS_ENABLED(CONFIG_CVWSOC_SPL_SD))
		cvwsoc_spl_sd();
	cvwsoc_spl_idle();
}
