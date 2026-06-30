#ifndef __POWER_MANAGER_H
#define __POWER_MANAGER_H

#include "stm32f10x.h"

void     Power_Init(void);
uint8_t  Power_WasStandbyWakeup(void);
uint8_t  Power_CheckIdle(void);
void     Power_EnterStandby(void);

#endif
