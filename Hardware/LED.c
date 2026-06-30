#include "stm32f10x.h"                  // Device header

uint16_t LED1_Count;
uint16_t LED2_Count;
uint8_t LED1_Mode;
uint8_t LED2_Mode;

void LED_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);						//将PA1和PA2引脚初始化为推挽输出

	GPIO_ResetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_2);				//设置PA1和PA2引脚为高电平
}


void LED1_ON(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_1);		//设置PA1引脚为低电平
}


void LED1_OFF(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_1);		//设置PA1引脚为高电平
}


void LED1_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_1) == 0)		//获取输出寄存器的状态，如果当前引脚输出低电平
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_1);					//则设置PA1引脚为高电平
	}
	else													//否则，即当前引脚输出高电平
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_1);					//则设置PA1引脚为低电平
	}
}

void LED1_SetMode(uint8_t Mode)
{
	if(LED1_Mode!=Mode)
	{
		LED1_Mode=Mode;
		LED1_Count=0;
	}
}

void LED2_ON(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_2);		//设置PA2引脚为低电平
}


void LED2_OFF(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_2);		//设置PA2引脚为高电平
}


void LED2_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_2) == 0)		//获取输出寄存器的状态，如果当前引脚输出低电平
	{                                                  
		GPIO_SetBits(GPIOA, GPIO_Pin_2);               		//则设置PA2引脚为高电平
	}                                                  
	else                                               		//否则，即当前引脚输出高电平
	{                                                  
		GPIO_ResetBits(GPIOA, GPIO_Pin_2);             		//则设置PA2引脚为低电平
	}
}

void LED2_SetMode(uint8_t Mode)
{
	if(LED2_Mode!=Mode)
	{
		LED2_Mode=Mode;
		LED2_Count=0;
	}
}

void LED_Tick(void)
{	
	//
	if (LED1_Mode==0)
	{
		LED1_OFF();
	}
	else if(LED1_Mode==1)
	{
			LED1_ON();
	}
	else if(LED1_Mode==2)
	{
		LED1_Count++;
		if(LED1_Count>=999)
		{
			LED1_Count=0;
		}
		if(LED1_Count<=500)
		{
			LED1_ON();
		}
		else
		{
			LED1_OFF();
		}
	}
	else if(LED1_Mode==3)
	{
		LED1_Count++;
		if(LED1_Count>=999)
		{
			LED1_Count=0;
		}
		if(LED1_Count<=50)
		{
			LED1_ON();
		}
		else
		{
			LED1_OFF();
		}
	}
	//
	if (LED2_Mode==0)
	{
		LED2_OFF();
	}
	else if(LED2_Mode==1)
	{
			LED2_ON();
	}
	else if(LED2_Mode==2)
	{
		LED2_Count++;
		if(LED2_Count>=999)
		{
			LED2_Count=0;
		}
		if(LED2_Count<=500)
		{
			LED2_ON();
		}
		else
		{
			LED2_OFF();
		}
	}
	else if(LED2_Mode==3)
	{
		LED2_Count++;
		if(LED2_Count>=999)
		{
			LED2_Count=0;
		}
		if(LED2_Count<=50)
		{
			LED1_ON();
		}
		else
		{
			LED2_OFF();
		}
	}
	
	
}

