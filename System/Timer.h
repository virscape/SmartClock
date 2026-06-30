#ifndef __TIMER_H
#define __TIMER_H

// ——— RTC 日历时间 ———
extern uint16_t RTC_Year;
extern uint8_t  RTC_Month, RTC_Day;
extern uint8_t  RTC_Hour, RTC_Min, RTC_Sec;

// ——— 闹钟设定 ———
extern uint8_t  Alarm_Hour, Alarm_Min;
extern uint8_t  Alarm_On;     // 0=关闭, 1=启用

// ——— RTC 函数声明 ———
void RTC_Init(void);
void RTC_ReadTime(void);
void RTC_SetTime(uint16_t year, uint8_t month, uint8_t day,
                 uint8_t hour, uint8_t min, uint8_t sec);
uint8_t Alarm_Check(void);

// ——— 待机模式管理 ———
void     RTC_EnterStandby(void);
uint8_t  RTC_WasStandbyWakeup(void);
void     RTC_ClearStandbyFlag(void);
uint32_t RTC_GetStandbyTimestamp(void);

#endif
