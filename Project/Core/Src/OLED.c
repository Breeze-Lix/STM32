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
