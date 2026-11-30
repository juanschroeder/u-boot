/* SPDX-License-Identifier: GPL-2.0+ */

#include <generated/generic-asm-offsets.h>

OUTPUT_ARCH("riscv")
ENTRY(_start)

MEMORY {
	rom (rx) : ORIGIN = IMAGE_TEXT_BASE, LENGTH = IMAGE_MAX_SIZE
	ram (rw) : ORIGIN = CONFIG_SPL_BSS_START_ADDR, LENGTH = CONFIG_SPL_BSS_MAX_SIZE
}

PHDRS {
	xip PT_LOAD FLAGS(5);
	data PT_LOAD FLAGS(6);
}

SECTIONS
{
	.text : {
		__image_copy_start = .;
		arch/riscv/cpu/start.o (.text)
		*(.text*)
	} > rom :xip

	.rodata : ALIGN(4) {
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.rodata*)))
		*(.srodata*)
	} > rom :xip

#if defined(CONFIG_SPL_OF_CONTROL) && defined(CONFIG_OF_EMBED)
	.dtb.init.rodata : {
		*(.dtb.init.rodata)
	} > rom :xip
#endif

	/* Keep only the linker lists used by this SPL. */
	__u_boot_list : ALIGN(4) {
#ifdef CONFIG_SPL_DM
		KEEP(*(SORT(__u_boot_list_2_driver_*)))
		KEEP(*(SORT(__u_boot_list_2_env_driver_*)))
		KEEP(*(SORT(__u_boot_list_2_uclass_*)))
#else
		KEEP(*(SORT(__u_boot_list_2_spl_image_loader*)))
#endif
	} > rom :xip

	/* RISC-V PIC startup uses the GOT before SRAM .data is copied. */
	.got (READONLY) : ALIGN(4) {
		*(.got .got.plt)
	} > rom :xip

	.data : ALIGN(4) {
		__data_start = .;
		*(.data* .sdata*)
		__data_end = .;
	} > ram AT > rom :data
	__data_load = LOADADDR(.data);
	_image_binary_end = __data_load + SIZEOF(.data);
	__image_copy_end = _image_binary_end;
	_end = _image_binary_end;

	.bss (NOLOAD) : ALIGN(4) {
		__bss_start = .;
		*(.bss* .sbss* COMMON)
		. = ALIGN(8);
		__bss_end = .;
	} > ram :data

	/* RISC-V start.S reserves GD below the entire initial stack. */
	__spl_stack_top = CONFIG_SPL_STACK;
	__spl_stack_bottom = __spl_stack_top - (1 << CONFIG_STACK_SIZE_SHIFT);
#ifdef CONFIG_SPL_SYS_MALLOC_F
	__spl_early_malloc_size = CONFIG_SPL_SYS_MALLOC_F_LEN;
#else
	__spl_early_malloc_size = 0;
#endif
	__spl_gd_bottom = __spl_stack_bottom - __spl_early_malloc_size -
		ALIGN(GENERATED_GBL_DATA_SIZE, 16);
	ASSERT(ORIGIN(ram) + LENGTH(ram) <= __spl_gd_bottom,
	       "SPL RAM overlaps stack or GD")
#ifdef CONFIG_SPL_SYS_MALLOC
	/* Keep the fixed SRAM heap separate from static data, stack and GD. */
	__spl_heap_start = CONFIG_SPL_CUSTOM_SYS_MALLOC_ADDR;
	ASSERT(ORIGIN(ram) + LENGTH(ram) <= __spl_heap_start,
	       "SPL static RAM overlaps malloc")
	__spl_heap_end = __spl_heap_start + CONFIG_SPL_SYS_MALLOC_SIZE;
	ASSERT(__spl_heap_end <= __spl_gd_bottom,
	       "SPL malloc overlaps stack or GD")
#endif
	ASSERT(_image_binary_end <= ORIGIN(rom) + LENGTH(rom), "SPL exceeds ROM")
}
