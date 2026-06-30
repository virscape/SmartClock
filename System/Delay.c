#include "stm32f10x.h"

/* ——— DWT (Data Watchpoint and Trace) 寄存器定义 ———
 * FreeRTOS 占用 SysTick 后，改用 Cortex-M3 内建的 DWT 周期计数器
 * 实现 µs 级忙等延时。计数器以 CPU 主频递增（72 MHz → 1 tick = 1/72 µs）。
 */
#define DWT_CTRL    ( *(volatile uint32_t *)0xE0001000 )
#define DWT_CYCCNT  ( *(volatile uint32_t *)0xE0001004 )
#define DEMCR       ( *(volatile uint32_t *)0xE000EDFC )
#define DEMCR_TRCENA  (1UL << 24)

static uint32_t us_ratio;   // 1 µs 对应多少个 CPU 周期 (SystemCoreClock / 1e6)

/**
  * @brief  启用 DWT 周期计数器
  */
void Delay_Init(void)
{
	DEMCR    |= DEMCR_TRCENA;          // 使能 DWT 调试单元
	DWT_CTRL &= ~1;                     // 先关闭计数器
	DWT_CYCCNT = 0;                     // 清零
	DWT_CTRL |= 1;                      // 使能周期计数器

	us_ratio  = SystemCoreClock / 1000000;   // e.g. 72
}

/**
  * @brief  微秒级忙等延时（基于 DWT 周期计数器）
  */
void Delay_us(uint32_t us)
{
	uint32_t start = DWT_CYCCNT;
	uint32_t ticks = us * us_ratio;                    // 目标周期数
	while ((DWT_CYCCNT - start) < ticks) { __NOP(); }
}

/**
  * @brief  毫秒级延时
  */
void Delay_ms(uint32_t ms)
{
	while (ms--)
	{
		Delay_us(1000);
	}
}

/**
  * @brief  秒级延时
  */
void Delay_s(uint32_t s)
{
	while (s--)
	{
		Delay_ms(1000);
	}
}
