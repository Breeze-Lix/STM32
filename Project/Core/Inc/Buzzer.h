#ifndef __BUZZER_H
#define __BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "tim.h"
	
typedef enum {
	Do = 1, Re, Mi, Fa, Sol, La, Si, Dol,
}Tone_Name;

static const uint8_t loud_trim[9] = {
    0,      /* 占位，tone 从 1 开始 */
    6, 15, 13, 4,   /* Do Re Mi Fa */
    11, 10,  9,  5,   /* Sol La Si Dol */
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
