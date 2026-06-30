#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

extern uint8_t DHT11_Temp;   // 温度整数部分
extern uint8_t DHT11_Humi;   // 湿度整数部分

void    DHT11_Init(void);
uint8_t DHT11_Read(void);    // 返回 0=成功

#endif
