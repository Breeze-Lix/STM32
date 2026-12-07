#include "Buzzer.h"

#define BUZZER_LONDNESS 10

void Buzzer_Transform(uint8_t tone)
{
	switch (tone){
		case Do:
			Buzzer_Tone(523, tone);
			break;
		case Re:
			Buzzer_Tone(587, tone);
			break;
		case Mi:
			Buzzer_Tone(659, tone);
			break;
		case Fa:
			Buzzer_Tone(698, tone);
			break;
		case Sol:
			Buzzer_Tone(784, tone);
			break;
		case La:
			Buzzer_Tone(880, tone);
			break;
		case Si:
			Buzzer_Tone(988, tone);
			break;
		case Dol:
			Buzzer_Tone(1047, tone);
			break;
		default:
			break;
	}
}

void Buzzer_Tone(uint32_t freq,uint8_t tone)
{
	uint8_t duty = loud_trim[tone];
	
	uint32_t arr = 1000000UL / freq - 1;											 // 1MHz / f - 1
	__HAL_TIM_SET_AUTORELOAD(&htim3, arr);                  // 改音调
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3,(arr + 1) * duty / 100 ); /* (arr + 1) * duty / 100 */
}

void Buzzer_On(uint8_t tone)
{
	Buzzer_Transform(tone);
	
}

/* 停声：CCR 归零，别直接 Stop，避免咔哒声 */
void Buzzer_Off(void)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);
}

void Buzzer_Tone_Last(uint32_t freq, uint32_t time,uint8_t tone)
{
	float ratio = 1.0f - (float)time / (float)BUZZER_LASTING;
  if (ratio < 0.0f) ratio = 0.0f;
	float duty = (float)loud_trim[tone] *ratio ;
	
	uint32_t arr = 1000000UL / freq - 1;											 // 1MHz / f - 1
	__HAL_TIM_SET_AUTORELOAD(&htim3, arr);                  // 改音调
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3,(uint32_t)(arr + 1) * duty / 100 ); /* (arr + 1) * duty / 100 */
}

void Buzzer_Transform_Last(uint8_t tone, uint32_t time)
{
	switch (tone){
		case Do:
			Buzzer_Tone_Last(523, time, tone);
			break;
		case Re:
			Buzzer_Tone_Last(587, time, tone);
			break;
		case Mi:
			Buzzer_Tone_Last(659, time, tone);
			break;
		case Fa:
			Buzzer_Tone_Last(698, time, tone);
			break;
		case Sol:
			Buzzer_Tone_Last(784, time, tone);
			break;
		case La:
			Buzzer_Tone_Last(880, time, tone);
			break;
		case Si:
			Buzzer_Tone_Last(988, time, tone);
			break;
		case Dol:
			Buzzer_Tone_Last(1047, time, tone);
			break;
		default:
			break;
	}
}


