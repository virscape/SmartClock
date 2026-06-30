#include "stm32f10x.h"
#include "power_manager.h"
#include "Timer.h"
#include "Key.h"

#define IDLE_TIMEOUT_SECONDS  300    // 5 分钟空闲后进入待机

static uint8_t standby_wake = 0;     // 标记：是否从待机中醒来

/**
  * @brief  待机唤醒检测 + 快速 Key1 轮询
  *         在 main() 早期（外设尚未完全初始化）时调用
  *         如果是从待机唤醒且 Key1 未按下 → 立即重新进入待机
  *         如果 Key1 按下 → 继续正常启动
  */
void Power_Init(void)
{
	// 检测待机唤醒
	standby_wake = RTC_WasStandbyWakeup();

	if (standby_wake)
	{
		RTC_ClearStandbyFlag();

		// 最小化初始化 GPIOB 以读取 Key1 (PB11)
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
		GPIO_InitTypeDef GPIO_InitStructure;
		GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_11;
		GPIO_Init(GPIOB, &GPIO_InitStructure);

		// 快速去抖：采样 3 次，每次间隔 ~1ms
		uint8_t pressed = 0;
		uint8_t i;
		for (i = 0; i < 3; i++)
		{
			if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
				pressed++;
			// 简单忙等 ~1ms (72MHz → 72000 周期)
			volatile uint32_t d = 72000;
			while (d--) __NOP();
		}

		if (pressed < 2)
		{
			// Key1 未确认按下 → 立即回到待机
			RTC_EnterStandby();
			// 不会到达这里
		}

		// Key1 确认按下 → 标记待机唤醒，继续正常启动
		// standby_wake 已置 1，其他模块可通过 Power_WasStandbyWakeup() 查询
	}
}

/**
  * @brief  检查是否是从待机模式唤醒
  * @retval 1 = 从待机唤醒, 0 = 正常上电
  */
uint8_t Power_WasStandbyWakeup(void)
{
	return standby_wake;
}

/**
  * @brief  检查空闲超时是否达到
  *         由 PowerTask 周期性调用
  * @retval 1 = 空闲超时（应进入待机）, 0 = 未超时
  */
uint8_t Power_CheckIdle(void)
{
	return (Key_GetIdleSeconds() >= IDLE_TIMEOUT_SECONDS) ? 1 : 0;
}

/**
  * @brief  进入待机低功耗模式
  *         保存空闲时间戳到 BKP，设置 RTC 闹钟唤醒，进入 STANDBY
  *         该函数不会返回（待机唤醒等同于复位）
  */
void Power_EnterStandby(void)
{
	RTC_EnterStandby();
	// 不会到达这里
	while (1);
}
