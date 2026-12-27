#ifndef _swgMot5160_H
#define _swgMot5160_H

#include "swgGlobals.h"


/* exact-width signed integer types */
typedef   signed          char int8_t;


void UartMotorInit(uint8_t SLAVEADDR);
void swgZero5160(uint8_t SLAVEADDR);
void swgPos5160(uint8_t SLAVEADDR,INT32U pos);
void Motor_Event_Finish(uint8_t SLAVEADDR);


#endif
