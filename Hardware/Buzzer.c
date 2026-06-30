#include "stm32f10x.h"

#define BUZZER_PORT  GPIOA
#define BUZZER_PIN   GPIO_Pin_3

/**
  * @brief  蜂鸣器初始化（PA3，推挽输出）
  * @param  无
  * @retval 无
  */
void Buzzer_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = BUZZER_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(BUZZER_PORT, &GPIO_InitStructure);

	GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);  // 默认关闭
}

/**
  * @brief  蜂鸣器开启
  */
void Buzzer_ON(void)
{
	GPIO_SetBits(BUZZER_PORT, BUZZER_PIN);
}

/**
  * @brief  蜂鸣器关闭
  */
void Buzzer_OFF(void)
{
	GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);
}

/**
  * @brief  蜂鸣器翻转
  */
void Buzzer_Toggle(void)
{
	if (GPIO_ReadOutputDataBit(BUZZER_PORT, BUZZER_PIN) == 0)
		GPIO_SetBits(BUZZER_PORT, BUZZER_PIN);
	else
		GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);
}
