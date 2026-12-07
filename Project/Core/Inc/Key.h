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


typedef enum {TUNE_Do = 1, TUNE_Re, 
			TUNE_Mi, TUNE_Fa,
			TUNE_Sol, TUNE_La, 
			TUNE_Si, TUNE_DoL,
		 }Tune_Name;

uint8_t Key_Check(void);
		 
#ifdef __cplusplus
}
#endif
	
#endif
