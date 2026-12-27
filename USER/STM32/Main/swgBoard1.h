#ifndef _swgBoard1_H
#define _swgBoard1_H

#include "swgGlobals.h"

#define swg1us 			(TIM5->CNT)
#define swgRec(x)		{x=swg1us;}
#define swgNow1us(x)	(INT32U)(swg1us-x)
void swgInit1us(void);

#if 0
#include "boards.h"
#include "nrf_delay.h"
#include "nrf_drv_timer.h"

#if 0
#define SYS_DWT			0			

#define DEM_CR       (*((volatile uint32_t*)0xE000EDFC))  // 调试控制寄存??
#define DWT_CTRL     (*((volatile uint32_t*)0xE0001000))  // DWT控制寄存??
#define DWT_CYCCNT   (*((volatile uint32_t*)0xE0001004))  // 周期计数??

#if SYS_DWT				//??0us来测，这个比下个节省10us
#define swg1us64 		(DWT_CYCCNT)
#define swg1us 			(swg1us64>>6)
#define swgRec(x)		{x=swg1us64;}
#define swgNow1us(x)	(((INT32U)(swg1us64-x))>>6)
#else
#define swg1us 			(get_timer_count())
#define swgRec(x)		{x=swg1us;}
#define swgNow1us(x)	(INT32U)(swg1us-x)
#endif

//#define swg1usx		(get_timer_count2())
#endif


#if !SYS_DWT
uint32_t get_timer_count(void);
#endif

void swgInitOsTimer(void);
void clock_initialization(void);

extern const nrfx_timer_t TIMER_SEND;
extern const nrfx_timer_t TIMER_SYNC;
extern const nrfx_timer_t TIMER_OS;
#endif


#endif
