#ifndef __OPENHWGROUP_CVWSOC_CONFIG_H
#define __OPENHWGROUP_CVWSOC_CONFIG_H

#include "openhwgroup_cvwsoc_common.h"

#if defined(CONFIG_SPL_BUILD) && defined(CONFIG_CVWSOC_SPL)
#ifndef __ASSEMBLY__
unsigned long cvwsoc_spl_uart_clock(void);
unsigned long cvwsoc_spl_timer_rate(void);
#endif
#define CFG_SYS_NS16550_COM1             CONFIG_CVWSOC_SPL_UART_BASE
#define CFG_SYS_NS16550_CLK              cvwsoc_spl_uart_clock()
#define CFG_SYS_TIMER_RATE              cvwsoc_spl_timer_rate()
#define CFG_SYS_TIMER_COUNTER		((void __iomem *)CONFIG_CVWSOC_SPL_TIMER_COUNTER)
#endif

#endif
