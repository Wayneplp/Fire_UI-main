#ifndef _swgMCU_H
#define _swgMCU_H

#include "swgMcuCfg.h"
#include "swgGlobals.h"
#include "swgUart.h"

#define LAMP_ON		(LP_PORT->ODR &= ~LP_PIN)
#define LAMP_OFF	(LP_PORT->ODR |= LP_PIN)
#define LAMP_TOG	(LP_PORT->ODR ^= LP_PIN)
	
//------------------------------------------------------------------------------
void swgInitLamp(void);

void swgInitCpuClk(void);		//首先使系统时钟正常工作
void swgInitOsalClk(void);		//初始swgOS时钟
void swgDelay1us(INT8U x);
void swgDelay1ms(INT8U x);
void swgDelay1s(INT8U x);

void swgInitInt(void);
void swgInitBoard(void);
void swgInitDebug(void);
void InitAllClk(void);

#endif

