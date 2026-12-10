// ================== 按键分布 =====================
// ** 低音 _4          中音 _5          高音 _6
// ** PB12 Sol_4       PA0  Do_5        PA7  Do_6
// ** PB13 La_4        PA1  Re_5        PB1  Re_6
// ** PB14 Si_4        PA2  Mi_5        PB10 Mi_6
// **                  PA3  Fa_5        PB11 Fa_6
// **                  PA4  Sol_5       PA8  Sol_6
// **                  PA5  La_5
// **                  PA6  Si_5

#include "Key.h"

Tune Do_5;  Tune Re_5; Tune Mi_5; Tune Fa_5;
Tune Sol_5; Tune La_5; Tune Si_5; Tune Do_6;
Tune Re_6;  Tune Mi_6; Tune Fa_6; Tune Sol_6;
Tune Sol_4; Tune La_4; Tune Si_4;

static uint8_t current_key;     // 实际按下返回的按键
static uint8_t current_state;   // 0:空闲, 1:消抖中, 2:等待松手
static uint32_t key_origin_tick = 0;  // 记录按下时间
static uint8_t key_val;

static void Key_Press(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
	if((HAL_GPIO_ReadPin(GPIOx, GPIO_Pin)) == 1){
		switch (GPIO_Pin){
			case GPIO_PIN_0:
				if( Do_5.tune_check == 0){
					Do_5.tune_time = HAL_GetTick();
				Do_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_1:
				if( GPIOx == GPIOA){
					if( Re_5.tune_check == 0){
						Re_5.tune_time = HAL_GetTick();
					Re_5.tune_check = 1;
					}
				}else{
					if( Re_6.tune_check == 0){
						Re_6.tune_time = HAL_GetTick();
					Re_6.tune_check = 1;
					}
				}
				break;
			case GPIO_PIN_2:
				if( Mi_5.tune_check == 0){
					Mi_5.tune_time = HAL_GetTick();
				Mi_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_3:
				if( Fa_5.tune_check == 0){
					Fa_5.tune_time = HAL_GetTick();
				Fa_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_4:
				if( Sol_5.tune_check == 0){
					Sol_5.tune_time = HAL_GetTick();
				Sol_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_5:
				if( La_5.tune_check == 0){
					La_5.tune_time = HAL_GetTick();
				La_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_6:
				if( Si_5.tune_check == 0){
					Si_5.tune_time = HAL_GetTick();
				Si_5.tune_check = 1;
				}
				break;
			case GPIO_PIN_7:
				if( Do_6.tune_check == 0){
					Do_6.tune_time = HAL_GetTick();
				Do_6.tune_check = 1;
				}
				break;
			case GPIO_PIN_8:
				if( Sol_6.tune_check == 0){
					Sol_6.tune_time = HAL_GetTick();
				Sol_6.tune_check = 1;
				}
				break;
			case GPIO_PIN_10:
				if( Mi_6.tune_check == 0){
					Mi_6.tune_time = HAL_GetTick();
				Mi_6.tune_check = 1;
				}
				break;
			case GPIO_PIN_11:
				if( Fa_6.tune_check == 0){
					Fa_6.tune_time = HAL_GetTick();
				Fa_6.tune_check = 1;
				}
				break;
			case GPIO_PIN_12:
				if( Sol_4.tune_check == 0){
					Sol_4.tune_time = HAL_GetTick();
				Sol_4.tune_check = 1;
				}
				break;
			case GPIO_PIN_13:
				if( La_4.tune_check == 0){
					La_4.tune_time = HAL_GetTick();
				La_4.tune_check = 1;
				}
				break;
			case GPIO_PIN_14:
				if( Si_4.tune_check == 0){
					Si_4.tune_time = HAL_GetTick();
				Si_4.tune_check = 1;
				}
				break;
			default:
				break;
			
		}
	}else{
		switch (GPIO_Pin){
			case GPIO_PIN_0: Do_5.tune_check = 0; Do_5.tune_time = 0; break;
			case GPIO_PIN_1:
				if( GPIOx == GPIOA){
					Re_5.tune_check = 0; Re_5.tune_time = 0;
				}else{
					Re_6.tune_check = 0; Re_6.tune_time = 0;
				}
				break;
			case GPIO_PIN_2: Mi_5.tune_check = 0; Mi_5.tune_time = 0; break;
			case GPIO_PIN_3: Fa_5.tune_check = 0; Fa_5.tune_time = 0; break;
			case GPIO_PIN_4: Sol_5.tune_check = 0; Sol_5.tune_time = 0; break;
			case GPIO_PIN_5: La_5.tune_check = 0; La_5.tune_time = 0; break;
			case GPIO_PIN_6: Si_5.tune_check = 0; Si_5.tune_time = 0; break;
			case GPIO_PIN_7: Do_6.tune_check = 0; Do_6.tune_time = 0; break;
			case GPIO_PIN_8: Sol_6.tune_check = 0; Sol_6.tune_time = 0; break;
			case GPIO_PIN_10: Mi_6.tune_check = 0; Mi_6.tune_time = 0; break;
			case GPIO_PIN_11: Fa_6.tune_check = 0; Fa_6.tune_time = 0; break;
			case GPIO_PIN_12: Sol_4.tune_check = 0; Sol_4.tune_time = 0; break;
			case GPIO_PIN_13: La_4.tune_check = 0; La_4.tune_time = 0; break;
			case GPIO_PIN_14: Si_4.tune_check = 0; Si_4.tune_time = 0; break;
			default: break;
		}
	}
}

uint8_t Key_Check(void)
{
	uint8_t key_return = 0;
	uint32_t compare[15];
	uint8_t i, j;
	uint32_t temp;
	uint8_t order[15] = {
						TUNE_Do_5, TUNE_Re_5, 
						TUNE_Mi_5, TUNE_Fa_5,
						TUNE_Sol_5, TUNE_La_5, 
						TUNE_Si_5, TUNE_Do_6,
						TUNE_Re_6, TUNE_Mi_6,
						TUNE_Fa_6, TUNE_Sol_6,
						TUNE_Sol_4, TUNE_La_4,
						TUNE_Si_4,
						};
	
	current_key = 0;
	key_val     = 0;
	
	/* 检测是否按下按键 */
	Key_Press(GPIOA, GPIO_PIN_0); Key_Press(GPIOA, GPIO_PIN_1); Key_Press(GPIOA, GPIO_PIN_2); Key_Press(GPIOA, GPIO_PIN_3); 
	Key_Press(GPIOA, GPIO_PIN_4); Key_Press(GPIOA, GPIO_PIN_5); Key_Press(GPIOA, GPIO_PIN_6); Key_Press(GPIOA, GPIO_PIN_7); 
	Key_Press(GPIOA, GPIO_PIN_8); 
	Key_Press(GPIOB, GPIO_PIN_1); Key_Press(GPIOB, GPIO_PIN_10); Key_Press(GPIOB, GPIO_PIN_11); Key_Press(GPIOB, GPIO_PIN_12); 
	Key_Press(GPIOB, GPIO_PIN_13); Key_Press(GPIOB, GPIO_PIN_14); 
	
	if(Do_5.tune_check||Re_5.tune_check||
		 Mi_5.tune_check||Fa_5.tune_check||
		 Sol_5.tune_check||La_5.tune_check||
	 	 Si_5.tune_check||Do_6.tune_check||
		 Re_6.tune_check||Mi_6.tune_check||
		 Fa_6.tune_check||Sol_6.tune_check||
		 Sol_4.tune_check||La_4.tune_check||
	 	 Si_4.tune_check)key_val = 1;			 
		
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
				compare[0] = Do_5.tune_time;  compare[1] = Re_5.tune_time;
				compare[2] = Mi_5.tune_time;  compare[3] = Fa_5.tune_time;
				compare[4] = Sol_5.tune_time; compare[5] = La_5.tune_time;
				compare[6] = Si_5.tune_time;  compare[7] = Do_6.tune_time;
				compare[8] = Re_6.tune_time;  compare[9] = Mi_6.tune_time;
				compare[10] = Fa_6.tune_time; compare[11] = Sol_6.tune_time;
				compare[12] = Sol_4.tune_time; compare[13] = La_4.tune_time;
				compare[14] = Si_4.tune_time;
				
				for (i = 0; i < 14; i++)              /* 7 轮就够了 */
					{
							for (j = 0; j < 14 - i; j++)      /* 每轮少比一个 */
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
