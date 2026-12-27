#ifndef __TIMER_H
#define __TIMER_H

#ifndef _TIME_C_//如果没有定义  _TIME_C_
#define _TIME_Ex_ extern
#else
#define _TIME_Ex_
#endif

#include <stm32f2xx.h>

#include "usart.h"


_TIME_Ex_ void timer2_config(void);

#endif

