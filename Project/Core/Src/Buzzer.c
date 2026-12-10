#include "Buzzer.h"

#define BUZZER_LONDNESS 10

void Buzzer_Transform(uint8_t tone)
{
	switch (tone){
		case Do_5:
			Buzzer_Tone(523, tone);
			break;
		case Re_5:
			Buzzer_Tone(587, tone);
			break;
		case Mi_5:
			Buzzer_Tone(659, tone);
			break;
		case Fa_5:
			Buzzer_Tone(698, tone);
			break;
		case Sol_5:
			Buzzer_Tone(784, tone);
			break;
		case La_5:
			Buzzer_Tone(880, tone);
			break;
		case Si_5:
			Buzzer_Tone(988, tone);
			break;
		case Do_6:
			Buzzer_Tone(1047, tone);
			break;
		case Re_6:
			Buzzer_Tone(1175, tone);
			break;
		case Mi_6:
			Buzzer_Tone(1319, tone);
			break;
		case Fa_6:
			Buzzer_Tone(1397, tone);
			break;
		case Sol_6:
			Buzzer_Tone(1568, tone);
			break;
		case Sol_4:
			Buzzer_Tone(392, tone);
			break;
		case La_4:
			Buzzer_Tone(440, tone);
			break;
		case Si_4:
			Buzzer_Tone(494, tone);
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
		case Do_5:
			Buzzer_Tone_Last(523, time, tone);
			break;
		case Re_5:
			Buzzer_Tone_Last(587, time, tone);
			break;
		case Mi_5:
			Buzzer_Tone_Last(659, time, tone);
			break;
		case Fa_5:
			Buzzer_Tone_Last(698, time, tone);
			break;
		case Sol_5:
			Buzzer_Tone_Last(784, time, tone);
			break;
		case La_5:
			Buzzer_Tone_Last(880, time, tone);
			break;
		case Si_5:
			Buzzer_Tone_Last(988, time, tone);
			break;
		case Do_6:
			Buzzer_Tone_Last(1047, time, tone);
			break;
		case Re_6:
			Buzzer_Tone_Last(1175, time, tone);
			break;
		case Mi_6:
			Buzzer_Tone_Last(1319, time, tone);
			break;
		case Fa_6:
			Buzzer_Tone_Last(1397, time, tone);
			break;
		case Sol_6:
			Buzzer_Tone_Last(1568, time, tone);
			break;
		case Sol_4:
			Buzzer_Tone_Last(392, time, tone);
			break;
		case La_4:
			Buzzer_Tone_Last(440, time, tone);
			break;
		case Si_4:
			Buzzer_Tone_Last(494, time, tone);
			break;
		default:
			break;
	}
}


