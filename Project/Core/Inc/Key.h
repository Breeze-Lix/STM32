#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "main.h"
	
typedef struct{
	uint8_t  tune_check;
	uint32_t tune_time;
}Tune;


typedef enum {TUNE_Do_5 = 1, TUNE_Re_5, 
			TUNE_Mi_5, TUNE_Fa_5,
			TUNE_Sol_5, TUNE_La_5, 
			TUNE_Si_5, TUNE_Do_6 = 11,
			TUNE_Re_6, TUNE_Mi_6,
			TUNE_Fa_6, TUNE_Sol_6,
			TUNE_Sol_4 = 25, TUNE_La_4, TUNE_Si_4,
		 }Tune_Name;

uint8_t Key_Check(void);
		 
#ifdef __cplusplus
}
#endif
	
#endif
