/* SPDX-License-Identifier: GPL-2.0+ */
#include <config.h>
#include <linux/linkage.h>
#include "cvwsoc_spl.h"

/* No stack or shared writable state is used by a parked secondary hart. */
ENTRY(cvwsoc_spl_secondary_wait)
	csrw	mie, zero
	mv	t3, a0
	li	t0, CVWSOC_CLINT_BASE
	slli	t1, a0, 2
	add	t0, t0, t1
1:
	lw	t1, 0(t0)
	beqz	t1, 1b
	fence	iorw, iorw
	sw	zero, 0(t0)
	fence.i
	mv	a0, t3
	li	a1, CONFIG_CVWSOC_SPL_DTB_LOAD_ADDR
	li	t0, CVWSOC_OPENSBI_LOAD_ADDR
	jr	t0
ENDPROC(cvwsoc_spl_secondary_wait)
