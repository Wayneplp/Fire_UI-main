#ifndef _swgLIB_H
#define _swgLIB_H

#include "stdio.h"
#include "string.h"
#include "stdarg.h"
#include "math.h"
#include "swgLibCfg.h"


//##############################################################################
//
//##############################################################################

//##############################################################################


//##############################################################################
//定义模块
//##############################################################################
typedef unsigned char  BOOLEAN; 		/*  布尔变量                    */
typedef unsigned char  INT8U;           /*  无符号8位整型变量           */
typedef signed   char  INT8S;           /*  有符号8位整型变量           */
typedef unsigned short INT16U;          /*  无符号16位整型变量          */
typedef signed   short INT16S;          /*  有符号16位整型变量          */
typedef unsigned long  INT32U;          /*  无符号32位整型变量          */
typedef volatile unsigned int  INT32UV;          /*  编译器不要优化的无符号32位整型变量*/ //原来用long?	
typedef signed   long  INT32S;          /*  有符号32位整型变量          */
typedef float          FP32;            /*  单精度浮点数（32位长度）    */
typedef double         FP64;            /*  双精度浮点数（64位长度）    */
//##############################################################################



//##############################################################################
//其它一些常用宏
//##############################################################################
#define false   	0
#define true    	!false

#define UT_OK 		0
#define UT_ERR		1

//一个字的高低字节交换
#define SWAP(x)   ( (((INT16U)(x)) << 8) | (((INT16U)(x)) >> 8) )

#define HWD(x)    ( (INT16U)(((INT32U)(x)) >> 16) )	//HIGH WORD
#define LWD(x)    ( (INT16U)(x) )

#define HBT(x)    ( (INT8U)(((INT16U)(x)) >> 8) )					//HIGH BYTE
#define LBT(x)    ( (INT8U)(x) )
	
#define	HHB(x)	  ( ((INT8U)(x)) >> 4 )								//HIGH HALF BYTE
#define	LHB(x)	  ( ((INT8U)(x)) & 0x0F )		

#define BT2WD(x,y)  ( (((INT16U)(x)) << 8) + y )
//##############################################################################



//##############################################################################
//位定义
//##############################################################################
#define BIT0                (0x01)
#define BIT1                (0x02)
#define BIT2                (0x04)
#define BIT3                (0x08)
#define BIT4                (0x10)
#define BIT5                (0x20)
#define BIT6                (0x40)
#define BIT7                (0x80)
#define BIT8                (0x0100)
#define BIT9                (0x0200)
#define BIT10               (0x0400)
#define BIT11               (0x0800)
#define BIT12               (0x1000)
#define BIT13               (0x2000)
#define BIT14               (0x4000)
#define BIT15               (0x8000)
#define BIT16				(0x00010000)
#define BIT17               (0x00020000)
#define BIT18               (0x00040000)
#define BIT19               (0x00080000)
#define BIT20               (0x00100000)
#define BIT21               (0x00200000)
#define BIT22               (0x00400000)
#define BIT23               (0x00800000)
#define BIT24               (0x01000000)
#define BIT25               (0x02000000)
#define BIT26               (0x04000000)
#define BIT27               (0x08000000)
#define BIT28               (0x10000000)
#define BIT29               (0x20000000)
#define BIT30               (0x40000000)
#define BIT31               (0x80000000)
//##############################################################################


#if 0
typedef int32_t  s32;
typedef int16_t s16;
typedef int8_t  s8;

typedef const int32_t sc32;  /*!< Read Only */
typedef const int16_t sc16;  /*!< Read Only */
typedef const int8_t sc8;   /*!< Read Only */

typedef __IO int32_t  vs32;
typedef __IO int16_t  vs16;
typedef __IO int8_t   vs8;

typedef __I int32_t vsc32;  /*!< Read Only */
typedef __I int16_t vsc16;  /*!< Read Only */
typedef __I int8_t vsc8;   /*!< Read Only */

typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;

typedef const uint32_t uc32;  /*!< Read Only */
typedef const uint16_t uc16;  /*!< Read Only */
typedef const uint8_t uc8;   /*!< Read Only */

typedef __IO uint32_t  vu32;
typedef __IO uint16_t vu16;
typedef __IO uint8_t  vu8;

typedef __I uint32_t vuc32;  /*!< Read Only */
typedef __I uint16_t vuc16;  /*!< Read Only */
typedef __I uint8_t vuc8;   /*!< Read Only */

typedef enum {RESET = 0, SET = !RESET} FlagStatus, ITStatus;

typedef enum {DISABLE = 0, ENABLE = !DISABLE} FunctionalState;
#define IS_FUNCTIONAL_STATE(STATE) (((STATE) == DISABLE) || ((STATE) == ENABLE))

typedef enum {ERROR = 0, SUCCESS = !ERROR} ErrorStatus;
#endif

#endif
