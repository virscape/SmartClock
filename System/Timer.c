#include "stm32f10x.h"                  // Device header

// ——— 全局变量 ———

// RTC 日历时间
uint16_t RTC_Year;
uint8_t  RTC_Month, RTC_Day;
uint8_t  RTC_Hour, RTC_Min, RTC_Sec;

// 闹钟设定
uint8_t  Alarm_Hour = 7, Alarm_Min = 0;
uint8_t  Alarm_On   = 1;    // 默认启用

// ——— BKP 寄存器分配 ———
// BKP_DR1 : RTC 已配置标记 (0xA5A5)
// BKP_DR2 : 待机模式标记     (0x5A5A = 从待机唤醒)
// BKP_DR3 : 空闲起始时间戳   (Unix timestamp)
// BKP_DR4 : 空闲累计秒数

#define RTC_FLAG       0xA5A5
#define STANDBY_FLAG   0x5A5A

// ——— 内部辅助：判断闰年 ———
static uint8_t IsLeapYear(uint16_t year)
{
	return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// ——— 内部辅助：每月天数 ———
static const uint8_t DaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// ——— 内部辅助：Unix 时间戳 → 日历 ———
static void UnixToCalendar(uint32_t timestamp,
                           uint16_t *year, uint8_t *month, uint8_t *day,
                           uint8_t *hour, uint8_t *min, uint8_t *sec)
{
	*sec  = timestamp % 60;  timestamp /= 60;
	*min  = timestamp % 60;  timestamp /= 60;
	*hour = timestamp % 24;
	uint32_t days = timestamp / 24;

	*year = 1970;
	while (1)
	{
		uint16_t days_in_year = IsLeapYear(*year) ? 366 : 365;
		if (days < days_in_year) break;
		days -= days_in_year;
		(*year)++;
	}

	uint8_t m;
	for (m = 0; m < 12; m++)
	{
		uint8_t dim = DaysInMonth[m];
		if (m == 1 && IsLeapYear(*year)) dim = 29;
		if (days < dim) break;
		days -= dim;
	}
	*month = m + 1;
	*day   = days + 1;
}

// ——— 内部辅助：日历 → Unix 时间戳 ———
static uint32_t CalendarToUnix(uint16_t year, uint8_t month, uint8_t day,
                               uint8_t hour, uint8_t min, uint8_t sec)
{
	uint32_t days = 0;
	uint16_t y;
	for (y = 1970; y < year; y++)
	{
		days += IsLeapYear(y) ? 366 : 365;
	}
	uint8_t m;
	for (m = 0; m < month - 1; m++)
	{
		days += DaysInMonth[m];
		if (m == 1 && IsLeapYear(year)) days += 1;
	}
	days += day - 1;

	return sec + min * 60 + hour * 3600 + days * 86400;
}

// ——————————————————————————————————————————————
//  RTC 初始化（LSE优先，LSI回退）
//  在待机唤醒后跳过完整初始化，仅重新同步
// ——————————————————————————————————————————————
void RTC_Init(void)
{
	// 1. 使能 PWR / BKP 时钟，解锁备份域
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
	PWR_BackupAccessCmd(ENABLE);

	// 2. 检查是否已配置过（BKP_DR1 存标记）
	if (BKP_ReadBackupRegister(BKP_DR1) != RTC_FLAG)
	{
		// 首次配置：复位备份域
		BKP_DeInit();

		// 3. 尝试启用 LSE（32.768kHz）
		RCC_LSEConfig(RCC_LSE_ON);
		uint32_t timeout = 0xFFFFF;
		while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET && timeout--);

		if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) != RESET)
		{
			// LSE 就绪
			RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
			RCC_RTCCLKCmd(ENABLE);
			RTC_WaitForSynchro();
			RTC_WaitForLastTask();
			RTC_SetPrescaler(32767);    // 32768Hz → 1Hz
			RTC_WaitForLastTask();
		}
		else
		{
			// LSE 失败 → 回退到 LSI（~40kHz）
			RCC_LSICmd(ENABLE);
			while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);
			RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
			RCC_RTCCLKCmd(ENABLE);
			RTC_WaitForSynchro();
			RTC_WaitForLastTask();
			RTC_SetPrescaler(39999);    // ~40kHz → ~1Hz
			RTC_WaitForLastTask();
		}

		// 设置初始时间 2024-01-01 00:00:00
		uint32_t ts = CalendarToUnix(2024, 1, 1, 0, 0, 0);
		RTC_SetCounter(ts);
		RTC_WaitForLastTask();

		// 写入配置完成标记
		BKP_WriteBackupRegister(BKP_DR1, RTC_FLAG);
	}
	else
	{
		// 已经配置过：等待 RTC 同步（待机唤醒后也要做）
		if (RCC_GetFlagStatus(RCC_FLAG_PORRST) != RESET)
		{
			RCC_ClearFlag();
		}
		if (RCC_GetFlagStatus(RCC_FLAG_PINRST) != RESET)
		{
			RCC_ClearFlag();
		}
		RTC_WaitForSynchro();
	}
}

// ——————————————————————————————————————————————
//  读取 RTC 并转换为日历时间
// ——————————————————————————————————————————————
void RTC_ReadTime(void)
{
	uint32_t ts = RTC_GetCounter();
	UnixToCalendar(ts, &RTC_Year, &RTC_Month, &RTC_Day,
	                    &RTC_Hour, &RTC_Min,  &RTC_Sec);
}

// ——————————————————————————————————————————————
//  设置 RTC 时间
// ——————————————————————————————————————————————
void RTC_SetTime(uint16_t year, uint8_t month, uint8_t day,
                 uint8_t hour, uint8_t min, uint8_t sec)
{
	uint32_t ts = CalendarToUnix(year, month, day, hour, min, sec);

	PWR_BackupAccessCmd(ENABLE);
	RTC_WaitForLastTask();
	RTC_SetCounter(ts);
	RTC_WaitForLastTask();
}

// ——————————————————————————————————————————————
//  闹钟时间匹配检测
// ——————————————————————————————————————————————
uint8_t Alarm_Check(void)
{
	if (!Alarm_On) return 0;
	if (RTC_Hour == Alarm_Hour && RTC_Min == Alarm_Min) return 1;
	return 0;
}

// ============================================================
//  待机模式管理（BKP 备份寄存器保存状态）
// ============================================================

/**
  * @brief  设置 RTC 闹钟（seconds 秒后触发），用于待机唤醒
  * @param  seconds: 多少秒后触发闹钟
  * @retval 无
  */
static void RTC_SetAlarm(uint32_t seconds)
{
	uint32_t now = RTC_GetCounter();
	uint32_t alarm = now + seconds;

	PWR_BackupAccessCmd(ENABLE);
	RTC_WaitForLastTask();
	RTC_SetAlarm(alarm);
	RTC_WaitForLastTask();
}

/**
  * @brief  进入 STM32 待机模式
  *         保存当前 RTC 时间戳到 BKP_DR3/DR4，设置闹钟周期性唤醒轮询 Key1
  *         待机期间仅备份域供电，BKP 寄存器保持，RAM 丢失
  * @param  无
  * @retval 无（该函数不会返回，待机唤醒后等同于复位）
  */
void RTC_EnterStandby(void)
{
	// 1. 保存当前空闲时间戳到 BKP
	uint32_t now = RTC_GetCounter();
	BKP_WriteBackupRegister(BKP_DR3, now & 0xFFFF);       // 低 16 位
	BKP_WriteBackupRegister(BKP_DR4, (now >> 16) & 0xFFFF); // 高 16 位

	// 2. 写入待机标记
	BKP_WriteBackupRegister(BKP_DR2, STANDBY_FLAG);

	// 3. 设置 RTC 闹钟为 ~1 秒后（用于周期性唤醒轮询按键）
	RTC_SetAlarm(1);

	// 4. 清除待机/唤醒标志
	PWR_ClearFlag(PWR_FLAG_WU);
	PWR_ClearFlag(PWR_FLAG_SB);

	// 5. 使能 WKUP 引脚（PA0）唤醒能力（即使不用也要防误触发）
	PWR_WakeUpPinCmd(ENABLE);

	// 6. 进入待机模式
	PWR_EnterSTANDBYMode();
}

/**
  * @brief  检测是否从待机模式唤醒
  *         通过读取 BKP_DR2 中的 STANDBY_FLAG 判断
  * @param  无
  * @retval 1 = 从待机唤醒, 0 = 正常上电/复位
  */
uint8_t RTC_WasStandbyWakeup(void)
{
	return (BKP_ReadBackupRegister(BKP_DR2) == STANDBY_FLAG) ? 1 : 0;
}

/**
  * @brief  清除待机标记（正常恢复后调用）
  * @param  无
  * @retval 无
  */
void RTC_ClearStandbyFlag(void)
{
	BKP_WriteBackupRegister(BKP_DR2, 0x0000);
}

/**
  * @brief  获取待机前保存的空闲时间戳
  * @param  无
  * @retval 待机前的 Unix 时间戳
  */
uint32_t RTC_GetStandbyTimestamp(void)
{
	uint32_t lo = BKP_ReadBackupRegister(BKP_DR3);
	uint32_t hi = BKP_ReadBackupRegister(BKP_DR4);
	return lo | (hi << 16);
}
