# SPDX-License-Identifier: GPL-2.0+

ifeq ($(CONFIG_CVWSOC_SPL),y)
ifdef CONFIG_XPL_BUILD
ifeq ($(CONFIG_CVWSOC_SPL_LITEDRAM),y)
ifeq ($(CVWSOC_LITEDRAM),)
$(error CONFIG_CVWSOC_SPL_LITEDRAM requires the generated header directory in CVWSOC_LITEDRAM)
endif
PLATFORM_LIBS += $(abspath $(objtree)/litedram/liblitedram.a)
$(obj)/u-boot-spl: $(abspath $(objtree)/litedram/liblitedram.a)
$(abspath $(objtree)/litedram/liblitedram.a): FORCE
	$(Q)mkdir -p $(objtree)/litedram
	$(Q)$(MAKE) -C $(objtree)/litedram -f $(CVWSOC_LITEDRAM)/../liblitedram.mk clean
	$(Q)$(MAKE) -C $(objtree)/litedram -f $(CVWSOC_LITEDRAM)/../liblitedram.mk \
	  CC="$(CC)" AR="$(AR)" MARCH="$(ARCH_FLAGS)" MABI= \
	  CFLAGS="-Os -g -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -fstack-usage" \
	  EXT_MEM_BASE=0x80000000UL LITEDRAM_BASE=0x100f0000UL \
	  LIBLITEDRAM_DIRECTORY=$(CVWSOC_LITEDRAM)/../../../litex/litex/soc/software/liblitedram \
	  LITEDRAM_CONFIG=$(notdir $(CVWSOC_LITEDRAM))
endif
# The linker script uses SPL-specific generated global-data offsets.
$(obj)/u-boot-spl.lds: | prepare
else
# Build the ROM firmware without the normal DT target's U-Boot proper link.
.PHONY: cvwsoc-spl
cvwsoc-spl: prepare tools
ifeq ($(CONFIG_SPL_OF_CONTROL),y)
	$(Q)$(MAKE) $(build)=dts dtbs
endif
	$(Q)$(MAKE) obj=spl -f $(srctree)/scripts/Makefile.xpl all
	$(SPL_SIZE_CHECK)
endif
endif
