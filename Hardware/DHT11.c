#include "stm32f10x.h"
#include "Delay.h"
#include "DHT11.h"

uint8_t DHT11_Temp = 0;   // 温度整数部分
uint8_t DHT11_Humi = 0;   // 湿度整数部分

#define DHT11_PORT     GPIOB    // DAT 引脚 = PB13

/* ----- 引脚模式切换（GPIO_Init 方式，与 OLED I2C 共存已验证） ----- */
static void DHT11_Mode_Out_PP(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

static void DHT11_Mode_IPU(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

/* ----- 引脚电平操作 ----- */
#define DHT11_DAT_HIGH()  GPIO_SetBits(DHT11_PORT, GPIO_Pin_13)
#define DHT11_DAT_LOW()   GPIO_ResetBits(DHT11_PORT, GPIO_Pin_13)
#define DHT11_DAT_READ()  GPIO_ReadInputDataBit(DHT11_PORT, GPIO_Pin_13)

/**
  * @brief  DHT11 初始化（DAT=PB13）
  * @param  无
  * @retval 无
  */
void DHT11_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	DHT11_Mode_Out_PP();
	DHT11_DAT_HIGH();   // 空闲状态拉高
}

/**
  * @brief  读取一个字节（8位，高位在前）
  *
  *          DHT11 数据位: 50µs LOW + 26-28µs HIGH → bit 0
  *                       50µs LOW + 70µs HIGH     → bit 1
  *
  *          正确读法: LOW 结束 → 延时 40µs 采样 → 再等 HIGH 结束
  *          采样时若 pin 仍为 HIGH → bit 1；已变 LOW → bit 0
  * @param  无
  * @retval 读到的字节
  */
static uint8_t DHT11_ReadByte(void)
{
	uint8_t i, byte = 0;
	for (i = 0; i < 8; i++)
	{
		byte <<= 1;

		// ① 等待 50µs LOW 脉冲结束（pin 变 HIGH）
		uint16_t timeout = 0;
		while (!DHT11_DAT_READ() && timeout < 1000) timeout++;

		// ② 延时 40µs 后在 HIGH 脉冲中间采样
		//    bit 0: 26µs HIGH → 40µs 后已变 LOW → 读到 0 ✓
		//    bit 1: 70µs HIGH → 40µs 后仍 HIGH → 读到 1 ✓
		Delay_us(40);
		if (DHT11_DAT_READ())
		{
			byte |= 0x01;
		}

		// ③ 等待 HIGH 脉冲结束（pin 变 LOW），准备读下一位
		timeout = 0;
		while (DHT11_DAT_READ() && timeout < 1000) timeout++;
	}
	return byte;
}

/**
  * @brief  读取 DHT11 温湿度数据
  * @param  无
  * @retval 0=成功, 1=超时失败, 2=校验失败
  */
uint8_t DHT11_Read(void)
{
	uint8_t humi_int, humi_dec, temp_int, temp_dec, checksum;

	// ——— 起始信号 ———
	DHT11_Mode_Out_PP();
	DHT11_DAT_LOW();
	Delay_ms(18);                // 拉低 >18ms
	DHT11_DAT_HIGH();
	Delay_us(30);                // 拉高 20~40us

	// ——— 切换到输入，等待 DHT11 应答 ———
	DHT11_Mode_IPU();

	// 等待 DHT11 拉低（应答开始，~80us）
	uint16_t timeout = 0;
	while (DHT11_DAT_READ() && timeout < 1000) { timeout++; }
	if (timeout >= 1000) return 1;   // 无应答

	// 等待 DHT11 拉高（应答结束，~80us）
	timeout = 0;
	while (!DHT11_DAT_READ() && timeout < 1000) { timeout++; }
	if (timeout >= 1000) return 1;

	// 等待 DHT11 再次拉低（数据起始）
	timeout = 0;
	while (DHT11_DAT_READ() && timeout < 1000) { timeout++; }
	if (timeout >= 1000) return 1;

	// ——— 关中断，读取 40 位数据 ———
	__disable_irq();

	humi_int  = DHT11_ReadByte();
	humi_dec  = DHT11_ReadByte();
	temp_int  = DHT11_ReadByte();
	temp_dec  = DHT11_ReadByte();
	checksum  = DHT11_ReadByte();

	__enable_irq();

	// ——— 校验 ———
	if ((humi_int + humi_dec + temp_int + temp_dec) != checksum)
	{
		return 2;
	}

	// ——— 更新全局变量 ———
	DHT11_Humi = humi_int;
	DHT11_Temp = temp_int;

	return 0;
}
