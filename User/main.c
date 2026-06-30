#include "stm32f10x.h"
#include <stddef.h>
#include "FreeRTOS.h"
#include "task.h"

#include "Delay.h"
#include "OLED.h"
#include "LED.h"
#include "Key.h"
#include "Timer.h"
#include "Buzzer.h"
#include "HomePageMode.h"
#include "AlarmMode.h"
#include "power_manager.h"
#include "DHT11.h"

/* ——— 全局模式 ——— */
static uint8_t mode = 0;          // 0=主页, 1=闹钟
static uint8_t clear_pending = 0; // 1=DisplayTask 需在绘制前清屏

/* ——— 任务句柄 ——— */
static TaskHandle_t xKeyTaskHandle     = NULL;
static TaskHandle_t xDisplayTaskHandle = NULL;
static TaskHandle_t xPowerTaskHandle   = NULL;

/* ——————————————————————————————————————————————
 *  KeyTask — 优先级 3
 *  每 1ms 调用 Key_Tick() 消抖；检测到按键后分发给
 *  HomePageMode_Process / AlarmMode_Process
 * —————————————————————————————————————————————— */
static void vKeyTask(void *pvParameters)
{
	TickType_t xLastWakeTime = xTaskGetTickCount();

	for (;;)
	{
		vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1));

		Key_Tick();                       // 消抖扫描（每 1ms）

		uint8_t key = Key_GetNum();
		if (key)
		{
			Key_ResetIdle();              // 任何按键都复位空闲计时

			if (mode == 0)
			{
				if (HomePageMode_Process(key))
				{
					mode = 1;
					clear_pending = 1;
					AlarmMode_Enter();
				}
			}
			else
			{
				if (AlarmMode_Process(key))
				{
					mode = 0;
					clear_pending = 1;
				}
			}

			Buzzer_OFF();                  // 任意键关蜂鸣器
		}
	}
}

/* ——————————————————————————————————————————————
 *  DisplayTask — 优先级 2
 *  每 50ms 读取 RTC、刷新 OLED、检测闹钟触发
 * —————————————————————————————————————————————— */
static void vDisplayTask(void *pvParameters)
{
	TickType_t xLastWakeTime = xTaskGetTickCount();
	uint16_t dht11_tick = 0;   // DHT11 读取周期计数器

	for (;;)
	{
		vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(50));

		RTC_ReadTime();

		// 每 2 秒读一次 DHT11 (40 × 50ms = 2000ms)
		if (++dht11_tick >= 40)
		{
			dht11_tick = 0;
			DHT11_Read();
		}

		// ——— 模式切换后首次绘制前清屏 ———
		if (clear_pending)
		{
			clear_pending = 0;
			OLED_Clear();
		}

		if (mode == 0)
		{
			HomePageMode_Display();
		}
		else
		{
			AlarmMode_Display();
		}

		// ——— 闹钟触发检测 ———
		if (Alarm_Check())
		{
			Buzzer_ON();
		}
	}
}

/* ——————————————————————————————————————————————
 *  PowerTask — 优先级 1（最低应用优先级）
 *  每 1s 检查空闲超时，达到 5 分钟则进入待机
 * —————————————————————————————————————————————— */
static void vPowerTask(void *pvParameters)
{
	for (;;)
	{
		vTaskDelay(pdMS_TO_TICKS(1000));

		if (Power_CheckIdle())
		{
			// 清屏 + 短延时让 OLED 完成最后一帧
			OLED_Clear();
			vTaskDelay(pdMS_TO_TICKS(100));

			// 进入待机（不会返回）
			Power_EnterStandby();
		}
	}
}

/* ——————————————————————————————————————————————
 *  main() — 外设初始化 → 待机检测 → 启动 FreeRTOS
 * —————————————————————————————————————————————— */
int main(void)
{
	// —— 外设初始化 ——
	Delay_Init();
	OLED_Init();
	OLED_Clear();
	LED_Init();
	Key_Init();
	Buzzer_Init();
	DHT11_Init();
	RTC_Init();

	// —— 待机唤醒检测（可能在内部直接重入待机） ——
	Power_Init();

	// —— NVIC 优先级分组：全部 4 位用作抢占优先级 ——
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

	// —— 创建 FreeRTOS 任务 ——
	xTaskCreate(vKeyTask,     "Key",   100, NULL, 3, &xKeyTaskHandle);
	xTaskCreate(vDisplayTask, "Disp",  256, NULL, 2, &xDisplayTaskHandle);
	xTaskCreate(vPowerTask,   "Power",  80, NULL, 1, &xPowerTaskHandle);

	// —— 启动调度器 ——
	vTaskStartScheduler();

	/* 永远不会到达这里 */
	for (;;);
}
