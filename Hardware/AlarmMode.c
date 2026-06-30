#include "stm32f10x.h"
#include "OLED.h"
#include "Timer.h"
#include "Key.h"

static uint8_t edit_field = 0;   // 0=Hour, 1=Minute, 2=ON/OFF

/**
  * @brief  进入闹钟模式（初始化编辑光标）
  * @param  无
  * @retval 无
  */
void AlarmMode_Enter(void)
{
	edit_field = 0;              // 默认编辑「时」
}

/**
  * @brief  处理闹钟模式按键
  * @param  key: 按键编号（KEY1~KEY4）
  * @retval 1=退出闹钟模式, 0=继续编辑
  */
uint8_t AlarmMode_Process(uint8_t key)
{
	switch (key)
	{
	case 1:
		// 保存并退出闹钟模式
		return 1;

	case 2:
		// 切换编辑字段：时 → 分 → ON/OFF → 时
		edit_field = (edit_field + 1) % 3;
		break;

	case 3:
		// 增加 / 翻转
		if (edit_field == 0)
		{
			Alarm_Hour = (Alarm_Hour + 1) % 24;
		}
		else if (edit_field == 1)
		{
			Alarm_Min = (Alarm_Min + 1) % 60;
		}
		else  // edit_field == 2
		{
			Alarm_On = !Alarm_On;
		}
		break;

	case 4:
		// 减小 / 翻转
		if (edit_field == 0)
		{
			Alarm_Hour = (Alarm_Hour + 23) % 24;   // -1 防溢出
		}
		else if (edit_field == 1)
		{
			Alarm_Min = (Alarm_Min + 59) % 60;     // -1 防溢出
		}
		else  // edit_field == 2
		{
			Alarm_On = !Alarm_On;
		}
		break;

	default:
		break;
	}
	return 0;
}

/**
  * @brief  闹钟模式界面显示
  *         布局:
  *          Line1: "   SET ALARM    "
  *          Line2: "                "
  *          Line3: "  [HH]:MM  ON   "  (当前编辑字段加方括号)
  *          Line4: "K2:Sel K3:+ K4:-"
  * @param  无
  * @retval 无
  */
void AlarmMode_Display(void)
{
	// ——— Line1: 标题 ———
	OLED_ShowString(1, 1, "   SET ALARM    ");

	// ——— Line3: 三段信息 ———
	// 绘制分隔符和状态文字
	OLED_ShowChar(3, 6, ':');     // 时:分之间的冒号

	// 清空 Line3 上动态区域（列 2-5, 7-10, 12-16）
	uint8_t i;
	for (i = 2; i <= 16; i++)
	{
		if (i != 6) OLED_ShowChar(3, i, ' ');  // 保留冒号
	}

	// 显示小时值
	OLED_ShowNum(3, 3, Alarm_Hour, 2);

	// 显示分钟值
	OLED_ShowNum(3, 8, Alarm_Min, 2);

	// 显示 ON/OFF 状态
	if (Alarm_On)
		OLED_ShowString(3, 13, "ON ");
	else
		OLED_ShowString(3, 13, "OFF");

	// 在编辑字段两侧加方括号
	if (edit_field == 0)
	{
		OLED_ShowChar(3, 2, '[');
		OLED_ShowChar(3, 5, ']');
	}
	else if (edit_field == 1)
	{
		OLED_ShowChar(3, 7, '[');
		OLED_ShowChar(3, 10, ']');
	}
	else  // edit_field == 2
	{
		OLED_ShowChar(3, 12, '[');
		if (Alarm_On)
			OLED_ShowChar(3, 15, ']');
		else
			OLED_ShowChar(3, 16, ']');
	}

	// ——— Line4: 按键提示 ———
	OLED_ShowString(4, 1, "K2:Sel K3:+ K4:-");
}
