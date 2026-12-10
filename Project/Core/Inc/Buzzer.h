#ifndef __BUZZER_H
#define __BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "tim.h"
	
typedef enum {
	Do_5 = 1, Re_5, Mi_5, Fa_5, Sol_5, La_5, Si_5, Do_6 = 11,
	Re_6, Mi_6, Fa_6, Sol_6,
	Sol_4 = 25, La_4, Si_4,
}Tone_Name;

static const uint8_t loud_trim[28] = {
    0,      					/* 占位，tone 从 1 开始 */
    6, 15, 13, 4,   	/* Do_5 Re_5 Mi_5 Fa_5 */
    11, 10,  9,  0,   /* Sol_5 La_5 Si_5 占位 */
    0, 0, 5,   				/* 占位 占位 Do_6 */
    5, 5, 4, 4,   		/* Re_6 Mi_6 Fa_6 Sol_6 */
    0, 0, 0, 0, 0, 	  /* 占位 */
    0, 0, 0, 0,   		/* 占位 */
    30, 35, 40,   		/* Sol_4 La_4 Si_4 */
};
	
void Buzzer_On(uint8_t tone);
void Buzzer_Transform(uint8_t tone);
void Buzzer_Tone(uint32_t freq, uint8_t tone);
void Buzzer_Off(void);

void Buzzer_Tone_Last(uint32_t freq, uint32_t time,uint8_t tone);
void Buzzer_Transform_Last(uint8_t tone, uint32_t time);
	
#ifdef __cplusplus
}
#endif
	
#endif
