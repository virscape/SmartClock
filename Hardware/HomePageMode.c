#include "stm32f10x.h"
#include "OLED.h"
#include "Timer.h"
#include "Key.h"
#include "DHT11.h"
#include <stddef.h>
/* ——— 编辑模式状态 ———
 * edit_field: 0=正常显示, 1=年, 2=月, 3=日, 4=时, 5=分, 6=秒
 */
static uint8_t edit_field = 0;
static uint8_t blink_toggle = 0;   // 光标闪烁状态（0=显示, 1=隐藏）

/* ——— 编辑时的本地副本 ——— */
static uint16_t edit_year;
static uint8_t  edit_month, edit_day;
static uint8_t  edit_hour, edit_min, edit_sec;

/**
  * @brief  进入时间编辑模式，从当前 RTC 时间复制副本
  */
static void EditBegin(void)
{
	edit_year  = RTC_Year;
	edit_month = RTC_Month;
	edit_day   = RTC_Day;
	edit_hour  = RTC_Hour;
	edit_min   = RTC_Min;
	edit_sec   = RTC_Sec;
	edit_field = 1;      // 从「年」开始编辑
	blink_toggle = 0;
}

/**
  * @brief  保存编辑结果到 RTC 并退出编辑模式
  */
static void EditSave(void)
{
	RTC_SetTime(edit_year, edit_month, edit_day,
	            edit_hour, edit_min, edit_sec);
	edit_field = 0;
}

/**
  * @brief  退出编辑模式（不保存）
  */
static void EditCancel(void)
{
	edit_field = 0;
}

/**
  * @brief  根据字段索引获取字段的上下限
  */
static uint16_t FieldMax(uint8_t field)
{
	switch (field)
	{
	case 1: return 2099;    // 年
	case 2: return 12;      // 月
	case 3:                 // 日（依赖年月）
	{
		static const uint8_t dim[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
		uint8_t d = dim[edit_month - 1];
		if (edit_month == 2 && (edit_year % 4 == 0 && (edit_year % 100 != 0 || edit_year % 400 == 0)))
			d = 29;
		return d;
	}
	case 4: return 23;      // 时
	case 5: return 59;      // 分
	case 6: return 59;      // 秒
	default: return 0;
	}
}

static uint16_t FieldMin(uint8_t field)
{
	return (field == 3 || field >= 1) ? 1 : 0;  // 日/月从 1 开始，时分秒从 0 开始
}

/**
  * @brief  对当前编辑字段 +1
  */
static void EditIncrement(void)
{
	uint16_t *ptr = NULL;
	uint16_t max;

	switch (edit_field)
	{
	case 1: ptr = &edit_year;  break;
	case 2: ptr = (uint16_t *)&edit_month; break;
	case 3: ptr = (uint16_t *)&edit_day;   break;
	case 4: ptr = (uint16_t *)&edit_hour;  break;
	case 5: ptr = (uint16_t *)&edit_min;   break;
	case 6: ptr = (uint16_t *)&edit_sec;   break;
	}
	if (ptr == NULL) return;

	max = FieldMax(edit_field);
	if (*ptr >= max) *ptr = FieldMin(edit_field);
	else (*ptr)++;
}

/**
  * @brief  对当前编辑字段 -1
  */
static void EditDecrement(void)
{
	uint16_t *ptr = NULL;
	uint16_t min = FieldMin(edit_field);

	switch (edit_field)
	{
	case 1: ptr = &edit_year;  break;
	case 2: ptr = (uint16_t *)&edit_month; break;
	case 3: ptr = (uint16_t *)&edit_day;   break;
	case 4: ptr = (uint16_t *)&edit_hour;  break;
	case 5: ptr = (uint16_t *)&edit_min;   break;
	case 6: ptr = (uint16_t *)&edit_sec;   break;
	}
	if (ptr == NULL) return;

	if (*ptr <= min) *ptr = FieldMax(edit_field);
	else (*ptr)--;
}

/**
  * @brief  主页模式按键处理
  * @param  key: Key_GetNum() 返回的按键值
  * @retval 0 = 保持主页, 1 = 切换到闹钟模式
  */
uint8_t HomePageMode_Process(uint8_t key)
{
	if (edit_field == 0)
	{
		// ——— 正常显示模式 ———
		switch (key)
		{
		case KEY1:
			return 1;               // 切换到闹钟模式

		case KEY2:
			EditBegin();            // 进入时间编辑模式
			break;

		default:
			break;
		}
	}
	else
	{
		// ——— 编辑模式 ———
		switch (key)
		{
		case KEY1:
			EditSave();             // 保存并退出编辑
			break;

		case KEY2:
			edit_field++;           // 切换编辑字段
			if (edit_field > 6)
			{
				EditSave();         // 所有字段编辑完 → 保存退出
			}
			break;

		case KEY3:
			EditIncrement();
			break;

		case KEY4:
			EditDecrement();
			break;

		default:
			break;
		}
	}

	return 0;
}

/**
  * @brief  主页模式显示
  *         正常：第1行 YYYY-MM-DD, 第2行 HH:MM:SS, 第4行提示
  *         编辑：当前编辑字段闪烁
  */
void HomePageMode_Display(void)
{
	uint16_t yr;
	uint8_t  mo, dy, hr, mn, sc;

	if (edit_field == 0)
	{
		// 正常显示：直接读取 RTC
		yr = RTC_Year;
		mo = RTC_Month;
		dy = RTC_Day;
		hr = RTC_Hour;
		mn = RTC_Min;
		sc = RTC_Sec;
	}
	else
	{
		// 编辑中：使用本地副本
		yr = edit_year;
		mo = edit_month;
		dy = edit_day;
		hr = edit_hour;
		mn = edit_min;
		sc = edit_sec;
	}

	// 闪烁翻转（每 5 次调用翻转一次 → 250ms×2 = 500ms 周期）
	{
		static uint8_t blink_cnt = 0;
		if (++blink_cnt >= 5)
		{
			blink_cnt = 0;
			blink_toggle = !blink_toggle;
		}
	}

	// ——— 第1行: YYYY-MM-DD ———
	// 年（编辑字段 1 闪烁）
	if (edit_field == 1 && blink_toggle)
		OLED_ShowString(1, 1, "    ");
	else
		OLED_ShowNum(1, 1, yr, 4);

	OLED_ShowChar(1, 5, '-');

	// 月（编辑字段 2 闪烁）
	if (edit_field == 2 && blink_toggle)
		OLED_ShowString(1, 6, "  ");
	else
		OLED_ShowNum(1, 6, mo, 2);

	OLED_ShowChar(1, 8, '-');

	// 日（编辑字段 3 闪烁）
	if (edit_field == 3 && blink_toggle)
		OLED_ShowString(1, 9, "  ");
	else
		OLED_ShowNum(1, 9, dy, 2);

	// ——— 第2行: HH:MM:SS ———
	// 时（编辑字段 4 闪烁）
	if (edit_field == 4 && blink_toggle)
		OLED_ShowString(2, 1, "  ");
	else
		OLED_ShowNum(2, 1, hr, 2);

	OLED_ShowChar(2, 3, ':');

	// 分（编辑字段 5 闪烁）
	if (edit_field == 5 && blink_toggle)
		OLED_ShowString(2, 4, "  ");
	else
		OLED_ShowNum(2, 4, mn, 2);

	OLED_ShowChar(2, 6, ':');

	// 秒（编辑字段 6 闪烁）
	if (edit_field == 6 && blink_toggle)
		OLED_ShowString(2, 7, "  ");
	else
		OLED_ShowNum(2, 7, sc, 2);

	// ——— 第4行: 温湿度 (T:xxC H:xx%) ———
	{
		char buf[17];
		uint8_t i;
		buf[0] = 'T'; buf[1] = ':';
		buf[2] = '0' + (DHT11_Temp / 10);
		buf[3] = '0' + (DHT11_Temp % 10);
		buf[4] = 'C'; buf[5] = ' ';
		buf[6] = 'H'; buf[7] = ':';
		buf[8] = '0' + (DHT11_Humi / 10);
		buf[9] = '0' + (DHT11_Humi % 10);
		buf[10] = '%';
		for (i = 11; i < 16; i++) buf[i] = ' ';
		buf[16] = '\0';
		OLED_ShowString(4, 1, buf);
	}
}
