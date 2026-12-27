#ifndef __IO_RELATION_H
#define __IO_RELATION_H
#include "stm32f2xx.h"

#define l_max_num 10		//同一级别最多的个数
#define max_trig 500		//触发条件限定为max_trig个

extern uint8_t IO_relation[2*l_max_num+1][max_trig];

#endif


