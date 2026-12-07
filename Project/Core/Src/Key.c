// ================== 按键分布 =====================
// ** PA0 -> Do
// ** PA1 -> Re
// ** PA2 -> Mi
// ** PA3 -> Fa
// ** PA4 -> Sol
// ** PA5 -> La
// ** PA6 -> Si
// ** PA7 -> Do*

#include "Key.h"

Tune Do;  Tune Re; Tune Mi; Tune Fa;
Tune Sol; Tune La; Tune Si; Tune Dol;

static uint8_t current_key;     // 实际按下返回的按键
static uint8_t current_state;   // 0:空闲, 1:消抖中, 2:等待松手
static uint32_t key_origin_tick = 0;  // 记录按下时间
static uint8_t key_val;

static void Key_Press(uint16_t GPIO_Pin)
{
	if((HAL_GPIO_ReadPin(GPIOA, GPIO_Pin)) == 0){
		switch (GPIO_Pin){
			case GPIO_PIN_0:
				if( Do.tune_check == 0){
					Do.tune_time = HAL_GetTick();
				Do.tune_check = 1;
				}
				break;
			case GPIO_PIN_1:
				if( Re.tune_check == 0){
					Re.tune_time = HAL_GetTick();
				Re.tune_check = 1;
				}
				break;
			case GPIO_PIN_2:
				if( Mi.tune_check == 0){
					Mi.tune_time = HAL_GetTick();
				Mi.tune_check = 1;
				}
				break;
			case GPIO_PIN_3:
				if( Fa.tune_check == 0){
					Fa.tune_time = HAL_GetTick();
				Fa.tune_check = 1;
				}
				break;
			case GPIO_PIN_4:
				if( Sol.tune_check == 0){
					Sol.tune_time = HAL_GetTick();
				Sol.tune_check = 1;
				}
				break;
			case GPIO_PIN_5:
				if( La.tune_check == 0){
					La.tune_time = HAL_GetTick();
				La.tune_check = 1;
				}
				break;
			case GPIO_PIN_6:
				if( Si.tune_check == 0){
					Si.tune_time = HAL_GetTick();
				Si.tune_check = 1;
				}
				break;
			case GPIO_PIN_7:
				if( Dol.tune_check == 0){
					Dol.tune_time = HAL_GetTick();
				Dol.tune_check = 1;
				}
				break;
			default:
				break;
			
		}
	}else{
		switch (GPIO_Pin){
			case GPIO_PIN_0: Do.tune_check = 0; Do.tune_time = 0; break;
			case GPIO_PIN_1: Re.tune_check = 0; Re.tune_time = 0; break;
			case GPIO_PIN_2: Mi.tune_check = 0; Mi.tune_time = 0; break;
			case GPIO_PIN_3: Fa.tune_check = 0; Fa.tune_time = 0; break;
			case GPIO_PIN_4: Sol.tune_check = 0; Sol.tune_time = 0; break;
			case GPIO_PIN_5: La.tune_check = 0; La.tune_time = 0; break;
			case GPIO_PIN_6: Si.tune_check = 0; Si.tune_time = 0; break;
			case GPIO_PIN_7: Dol.tune_check = 0; Dol.tune_time = 0; break;
			default: break;
		}
	}
}

uint8_t Key_Check(void)
{
	uint8_t key_return = 0;
	uint32_t compare[8];
	uint8_t i, j;
	uint32_t temp;
	uint8_t order[8] = {
						TUNE_Do, TUNE_Re, 
						TUNE_Mi, TUNE_Fa,
						TUNE_Sol, TUNE_La, 
						TUNE_Si, TUNE_DoL,
						};
	
	current_key = 0;
	key_val     = 0;
	
	/* 检测是否按下按键 */
	Key_Press(GPIO_PIN_0); Key_Press(GPIO_PIN_1); Key_Press(GPIO_PIN_2); Key_Press(GPIO_PIN_3); 
	Key_Press(GPIO_PIN_4); Key_Press(GPIO_PIN_5); Key_Press(GPIO_PIN_6); Key_Press(GPIO_PIN_7); 
	
	if(Do.tune_check||Re.tune_check||
		 Mi.tune_check||Fa.tune_check||
		 Sol.tune_check||La.tune_check||
	 	 Si.tune_check||Dol.tune_check)key_val = 1;			 
		
	switch (current_state){
		
		case 0:
			if(key_val){
				current_state = 1;
				key_origin_tick = HAL_GetTick();
			}
			break;
		case 1:
			if(HAL_GetTick() - key_origin_tick > 20){
				if(key_val){
					current_state = 2;
				}else{
					current_state = 0;
				}
			}
			break;
		case 2:
			if(!key_val){
				current_state = 0;
				break;
			}
				compare[0] = Do.tune_time;  compare[1] = Re.tune_time;
				compare[2] = Mi.tune_time;  compare[3] = Fa.tune_time;
				compare[4] = Sol.tune_time; compare[5] = La.tune_time;
				compare[6] = Si.tune_time;  compare[7] = Dol.tune_time;
				
				for (i = 0; i < 7; i++)              /* 7 轮就够了 */
					{
							for (j = 0; j < 7 - i; j++)      /* 每轮少比一个 */
							{
								if (compare[j] < compare[j + 1])         /* 前面比后面大就交换 */
									{
											temp      = compare[j];
											compare[j]      = compare[j + 1];
											compare[j + 1]  = temp;
											temp     = order[j];
											order[j]     = order[j + 1];
											order[j + 1] = temp;
									}
							}
					}
				
				current_key = order[0];
				key_return  = current_key;
			
			break;
		default:
			break;
	}
	
	return key_return;
}
