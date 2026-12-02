#ifndef __OLED_H
#define __OLED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define OLED_I2C_ADDR   (0x3C << 1)     /* 7 位地址左移一位 = 0x78 */

void OLED_WriteCommand(uint8_t cmd);
void OLED_WriteData(uint8_t dat);	

#ifdef __cplusplus
}
#endif

#endif
