#ifndef __KEY_H
#define __KEY_H

#define KEY1 1
#define KEY2 2
#define KEY3 3
#define KEY4 4

void     Key_Init(void);
uint8_t  Key_GetNum(void);
void     Key_Tick(void);
uint8_t  Key_GetState(void);

void     Key_ResetIdle(void);
uint32_t Key_GetIdleSeconds(void);

#endif
