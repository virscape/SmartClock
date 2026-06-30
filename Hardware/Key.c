#include "stm32f10x.h"                  // Device header
#include "Key.h"

uint8_t Key_Num;

/* ——— 空闲计时（由 FreeRTOS 任务驱动 Key_Tick() 累加） ——— */
static uint32_t idle_ms = 0;    // 距离上次按键的毫秒数

/**
  * @brief  按键初始化（Key1=PB11, Key2=PB1, Key3=PA6, Key4=PA4）
  * @param  无
  * @retval 无
  */
void Key_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	// Key1=PB11, Key2=PB1
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_11;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	// Key3=PA6, Key4=PA4
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_6;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
  * @brief  读取并清除按键编号（Key1~Key4），无按键返回 0
  */
uint8_t Key_GetNum(void)
{
	uint8_t Temp;
	if(Key_Num)
	{
		Temp=Key_Num;
		Key_Num=0;
		return Temp;
	}
	return 0;
}

/**
  * @brief  读取当前按键瞬时状态
  * @retval 0=无按键, KEY1~KEY4
  */
uint8_t Key_GetState(void)
{
	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
	{
		return KEY1;
	}
	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)
	{
		return KEY2;
	}
	if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0)
	{
		return KEY3;
	}
	if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0)
	{
		return KEY4;
	}
	return 0;
}

/**
  * @brief  按键消抖扫描（每 1ms 调用一次，由 FreeRTOS KeyTask 驱动）
  *         检测到释放动作时记录按键、同时清零空闲计时器
  */
void Key_Tick(void)
{	
	static uint16_t count;
	static uint8_t PreState;
	static uint8_t CurState;

	count++;
	if (count >= 20)
	{	
		count = 0;
		PreState = CurState;
		CurState = Key_GetState();

		if (CurState == 0 && PreState != 0)
		{
			Key_Num = PreState;
			idle_ms = 0;          // 有按键 → 重置空闲计时
		}
	}

	// 累加空闲计时
	if (CurState == 0 && Key_Num == 0)
	{
		idle_ms++;
	}
}

/**
  * @brief  重置空闲计时器（有按键活动时外部调用）
  */
void Key_ResetIdle(void)
{
	idle_ms = 0;
}

/**
  * @brief  获取当前空闲秒数
  * @retval 距离上次按键的秒数
  */
uint32_t Key_GetIdleSeconds(void)
{
	return idle_ms / 1000;
}
