#ifndef _swgBoard_H
#define _swgBoard_H

#include "swgMcu.h"
#include "swgGlobals.h"
extern int error_display;
extern int log_display;
extern int log_display_u5;
extern int log_display_4G;
//系统函数及变量
//==============================================================================
void swgInitInt(void);
void swgInitSys(void);
void swgInitBoard(void);
void InitStarting(void);//开机启动勾选模块






extern uint8_t ID_Onlinelist[];
extern uint8_t ID_Onlinelist_ziban[];
void update_Onlinelist(void);

//extern char str[];
//extern INT8U dat;
//==============================================================================


//==============================================================================
//extern INT16U wDat;
//==============================================================================


#endif
