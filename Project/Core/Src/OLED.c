#include "OLED.h"
#include "i2c.h"
#include "OLED_Font.h"

#define OLED_I2C     			(&hi2c1)
#define OLED_TIMEOUT 			100

#define OLED_CTRL_CMD 		0x00				/* Co=0, D/C#=0 -> 后续为命令 */
#define OLED_CTRL_DATA 		0x40				/* Co=0, D/C#=1 -> 后续为数据 */

/**
 * @brief  向 SSD1306 发送一条命令
 * @param  cmd: 命令字节，见 SSD1306 数据手册 9.1 节 Command Table
 */
void OLED_WriteCommand(uint8_t cmd)
{
	uint8_t buf[2];
	
	buf[0] = OLED_CTRL_CMD;
	buf[1] = cmd;
	
	HAL_I2C_Master_Transmit(OLED_I2C, OLED_I2C_ADDR, buf, 2, OLED_TIMEOUT);
	
}

/**
 * @brief  向 SSD1306 发送一个数据字节（写入显存）
 * @param  dat: 8 个像素的位图，纵向排列：bit0 在上
 */
void OLED_WriteData(uint8_t dat)
{
	uint8_t buf[2];
	
	buf[0] = OLED_CTRL_DATA;
	buf[1] = dat;
	
	HAL_I2C_Master_Transmit(OLED_I2C, OLED_I2C_ADDR, buf, 2, OLED_TIMEOUT);
}

/**
* @brief 初始化 OLED 控制器
 */
void OLED_Init(void)
{
	static const uint8_t seq[] = {
        0xAE,               /* 关显示 */
        0xD5, 0x80,         /* 时钟分频 */
        0xA8, 0x3F,         /* 复用率 = 64 行 */
        0xD3, 0x00,         /* 显示偏移 */
        0x40,               /* 起始行 = 0 */
        0xA1,               /* 段重映射：左右正常 */
        0xC8,               /* COM 反向：上下正常 */
        0xDA, 0x12,         /* COM 引脚配置 */
        0x81, 0xCF,         /* 对比度 */
        0xD9, 0xF1,         /* 预充电周期 */
        0xDB, 0x30,         /* VCOMH */
        0xA4,               /* 显示跟随 RAM */
        0xA6,               /* 正常显示 */
        0x8D, 0x14,         /* 电荷泵开 */
        0xAF                /* 开显示 */
	};
	
	uint8_t buf[1 + sizeof(seq)];
	uint8_t i;
	
	HAL_Delay(100);
	
	buf[0] = OLED_CTRL_CMD;
	for(i = 0; i < sizeof(seq); i++)
	{
		buf[1 + i] = seq[i];
	}
	
	HAL_I2C_Master_Transmit(OLED_I2C, OLED_I2C_ADDR, buf, sizeof(buf), OLED_TIMEOUT);
}

/**
 * @brief  设置写入光标
 * @param  Y: 页地址 0~7（注意不是像素行 0~63）
 * @param  X: 列地址 0~127 
 */
void OLED_SetCursor(uint8_t Y,uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);                    /* 页地址 */
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));    /* 列地址高 4 位 */
	OLED_WriteCommand(0x00 | (X & 0x0F));           /* 列地址低 4 位 */
}

/**
  * @brief  OLED清屏
  * @param  无
  */
void OLED_Clear(void)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

/**
 * @brief  调试用：整屏填充同一字节
 * @param  dat: 0x00 全黑 / 0xFF 全白 / 0x0F 每页上半亮
 */
void OLED_Test(uint8_t dat)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(dat);
		}
	}
}

/**
 * @brief  显示一个 8x16 ASCII 字符
 * @param  Line:   行号，1~4（128x64 屏共 4 行）
 * @param  Column: 列号，1~16（每行 16 个字符）
 * @param  Char:   要显示的字符，范围 ' ' ~ '~'
 */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;
	
	/* 越界保护：字库只有 95 项，超出范围会读到数组外的 Flash */
	if(Char < ' ' || Char > '~')return;
	
	/* 上半页：页号 (Line-1)*2，从第 (Column-1)*8 列开始 */
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
	for(i = 0;i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);
	}

	/* 下半页：页号 +1，同样的起始列 */
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
	}
	
}

/**
 * @brief  显示字符串（自动换列，不自动换行）
 */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	
	for(i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}
