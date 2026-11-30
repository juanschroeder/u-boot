// SPDX-License-Identifier: GPL-2.0+

#include <env.h>
#include <hang.h>
#include <image.h>
#include <linux/string.h>
#include <net.h>
#include <stdio.h>

#include "cvwsoc_spl.h"

static int load_file(ulong address, const char *filename)
{
	image_load_addr = address;
	strlcpy(net_boot_file_name, filename, sizeof(net_boot_file_name));
	return net_loop(TFTPGET);
}

void cvwsoc_spl_net(void)
{
	int ret;

	if (env_init()) {
		puts("CVWSoC SPL: environment init failed\n");
		return;
	}
	/* The nowhere backend skips hash import in SPL. DHCP/TFTP mutates it. */
	env_set_default(NULL, 0);

	/* DHCP configures the network; the board selects each raw download. */
	if (env_set("autoload", "no")) {
		puts("CVWSoC SPL: cannot set autoload\n");
		return;
	}
	if (cvwsoc_spl_init_regions())
		return;

	if (eth_initialize() <= 0) {
		puts("CVWSoC SPL: no usable LiteEth device\n");
		return;
	}

	/* With CMD_DHCP, the legacy BOOTP path sends DHCPDISCOVER. */
	ret = net_loop(BOOTP);
	if (ret < 0) {
		printf("CVWSoC SPL: network download failed (%d)\n", ret);
		hang();
	}

	/* Preserve the network boot order: DTB, OpenSBI, then Linux. */
	if (load_file(CVWSOC_DTB_LOAD_ADDR, CVWSOC_DTB_FILENAME) < 0 ||
	    load_file(CVWSOC_OPENSBI_LOAD_ADDR, CVWSOC_OPENSBI_FILENAME) < 0 ||
	    load_file(CVWSOC_KERNEL_LOAD_ADDR, CVWSOC_KERNEL_FILENAME) < 0)
		return;

	cvwsoc_spl_jump();
}
