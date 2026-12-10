#ifndef SYS_ARCH_H
#define SYS_ARCH_H

#if defined(STM32H7xx)
#include "stm32h7xx_hal.h"
#elif defined(STM32F4xx)
#include "stm32f4xx_hal.h"
#endif

/* Returns the current time in mS. This is needed for the LWIP timers */
uint32_t sys_now (void)
{
    return uwTick;
}

#endif
