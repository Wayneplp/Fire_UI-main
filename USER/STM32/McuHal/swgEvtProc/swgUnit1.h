#ifndef _swgUnit1_H
#define _swgUnit1_H

#include "swgGlobals.h"

#if Unit1

#define swgCANID				0x01


#if 1	//放入evtproc.h中不行
typedef struct{
	
	USART_TypeDef* uart;
	
	uint8_t txDat[160];	
	uint8_t rxDat[160];

	uint8_t txLen;	
	uint8_t rxLen;
}swgUartX;
#endif

extern swgUartX swgUart6,*pUart;
extern int ziban_i;

void swgParseCmd(void);
void BIND_Cmd(void);

BOOLEAN swgDebugUnit(void);


BOOLEAN paral_Unit(void);

void binding_task(void);
void process_key1_key3_longpress(void);

#endif

#endif

