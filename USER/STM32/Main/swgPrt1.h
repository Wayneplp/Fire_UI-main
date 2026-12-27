#ifndef _swgPRT1_H
#define _swgPRT1_H

//#include "boards.h"
#include "swgGlobals.h"
#include <string.h>		//strncpy用

//******************************************************************************
// 对外需要暴露的
//******************************************************************************
//格式化字符串的存储地址，要跟sct文件对应
#define LOG_FORMAT_START	0x08038000			//需要修改
//section(".rtt_control_block")					//需要固定放置在0x2000F000
//section(".rtt_buffer")						//放在RAM区

void SWG_RTT_Init(void);							//需要调用
#define swgPrt1 swgPrtX								//对外调用的print
//#define cmd cmdX	(_SWG_RTT.aUp[0].u.s.cmd)		//上位机发来的命令
#define pCmdPara	pCmdParaX						//上位机发来的命令带的参数	
//#define cntClr cntClrX  (_SWG_RTT.aUp[0].u.s.cnt)	//需要10ms增加一次
void testPrt(void);
//******************************************************************************


// 2. 上行缓冲区描述符 (MCU -> Host)
typedef struct {
    const char*     sName;         		// 缓冲区名称
    char*           pBuffer;       		// 缓冲区指针
    uint32_t        SizeOfBuffer;  		// 缓冲区大小
    volatile uint32_t WrOff;        	// 写偏移
    volatile uint32_t RdOff;       	 	// 读偏移
	union { 				 			// 内部联合体
			struct
			{
				uint8_t cmd;
				uint8_t cnt;
				uint8_t tmp1;
				uint8_t tmp2;
			}s;
			uint32_t Flags;        		// 标志位;
		} u;							// 联合体变量名

} SWG_RTT_BUFFER_UP;

// 1. 与 SEGGER RTT 完全兼容的控制块结构
typedef struct {
    char            acID[16];        	// 必须为 "SEGGER RTT" (包含空格)
    uint32_t        MaxNumUpBuffers;   	// 上行缓冲区数量
    uint32_t        MaxNumDownBuffers; 	// 下行缓冲区数量
    SWG_RTT_BUFFER_UP aUp[1];         	// 上行缓冲区数组
} SWG_RTT_ControlBlock;

// 声明全局控制块
extern SWG_RTT_ControlBlock _SWG_RTT;

#define cmd 	(_SWG_RTT.aUp[0].u.s.cmd)		//上位机发来的命令
#define cntClr	(_SWG_RTT.aUp[0].u.s.cnt)		//需要10ms增加一次

#if 0
//##############################################################################
//定义模块
//##############################################################################
typedef unsigned char  BOOLEAN; 			/*  布尔变量                    */
typedef unsigned char  INT8U;           	/*  无符号8位整型变量           */
typedef signed   char  INT8S;         		/*  有符号8位整型变量           */
typedef unsigned short INT16U;         		/*  无符号16位整型变量          */
typedef signed   short INT16S;          	/*  有符号16位整型变量          */
typedef unsigned long  INT32U;          	/*  无符号32位整型变量          */
typedef volatile unsigned int  INT32UV;     /*  编译器不要优化的无符号32位整型变量*/ //原来用long?	
typedef signed   long  INT32S;        		/*  有符号32位整型变量          */
typedef float          FP32;            	/*  单精度浮点数（32位长度）    */
typedef double         FP64;            	/*  双精度浮点数（64位长度）    */
//##############################################################################
#endif

//必须是4个字节的，存放参数
typedef union {
    int i;
    float f;
	#if 0				//其他格式用不到
    const char *s;
    void *p;
    //double d;			//搞了double就全部默认8个字节了
	#endif
} LogArg;

#if 0	//支持0-4个参数
#define CAST_TO_LOG_ARG_0(...)  		// 空宏，处理0参数情况
#define CAST_TO_LOG_ARG_1(a)           	(LogArg){ .f = (a) }
#define CAST_TO_LOG_ARG_2(a, b)        	(LogArg){ .f = (a) }, (LogArg){ .f = (b) }
#define CAST_TO_LOG_ARG_3(a, b, c)     	(LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }
#define CAST_TO_LOG_ARG_4(a, b, c, d) 	(LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }
				
#define PRINTX_SELECTOR(a1, a2, a3, a4, a5, N, ...) CAST_TO_LOG_ARG_##N
#define PRINTX_DISPATCH(...)	PRINTX_SELECTOR(__VA_ARGS__, 5, 4, 3, 2, 1, 0)

//判断有否参数
//#define PRINTX_IS_EMPTY_IMPL(...)  PRINTX_IS_EMPTY_IMPL_HELPER((__VA_ARGS__, 0, 0, 0, 0, 1))
#define PRINTX_IS_EMPTY_IMPL(...)  PRINTX_IS_EMPTY_IMPL_HELPER((, ##__VA_ARGS__, 0, 0, 0, 0, 1))
#define PRINTX_IS_EMPTY_IMPL_HELPER(args) PRINTX_IS_EMPTY_IMPL_CHECK args 
#define PRINTX_IS_EMPTY_IMPL_CHECK(_1, _2, _3, _4, _5, N, ...) N
#define PRINTX_IS_EMPTY(...) PRINTX_IS_EMPTY_IMPL(__VA_ARGS__)
#else	//支持0-10个参数，但实际上，由于ARMCC5编译器问题，第6个参数就开始报错了
#define CAST_TO_LOG_ARG_0(...) // 空宏，处理0参数情况
#define CAST_TO_LOG_ARG_1(a) (LogArg){ .f = (a) }
#define CAST_TO_LOG_ARG_2(a, b) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }
#define CAST_TO_LOG_ARG_3(a, b, c) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }
#define CAST_TO_LOG_ARG_4(a, b, c, d) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }
#define CAST_TO_LOG_ARG_5(a, b, c, d, e) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }
#define CAST_TO_LOG_ARG_6(a, b, c, d, e, f) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }, (LogArg){ .f = (f) }
#define CAST_TO_LOG_ARG_7(a, b, c, d, e, f, g) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }, (LogArg){ .f = (f) }, (LogArg){ .f = (g) }
#define CAST_TO_LOG_ARG_8(a, b, c, d, e, f, g, h) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }, (LogArg){ .f = (f) }, (LogArg){ .f = (g) }, (LogArg){ .f = (h) }
#define CAST_TO_LOG_ARG_9(a, b, c, d, e, f, g, h, i) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }, (LogArg){ .f = (f) }, (LogArg){ .f = (g) }, (LogArg){ .f = (h) }, (LogArg){ .f = (i) }
#define CAST_TO_LOG_ARG_10(a, b, c, d, e, f, g, h, i, j) (LogArg){ .f = (a) }, (LogArg){ .f = (b) }, (LogArg){ .f = (c) }, (LogArg){ .f = (d) }, (LogArg){ .f = (e) }, (LogArg){ .f = (f) }, (LogArg){ .f = (g) }, (LogArg){ .f = (h) }, (LogArg){ .f = (i) }, (LogArg){ .f = (j) }

#define PRINTX_SELECTOR(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, N, ...) CAST_TO_LOG_ARG_##N
#define PRINTX_DISPATCH(...) PRINTX_SELECTOR(__VA_ARGS__, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)

// 判断有否参数
#define PRINTX_IS_EMPTY_IMPL(...) PRINTX_IS_EMPTY_IMPL_HELPER((, ##__VA_ARGS__, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1))
#define PRINTX_IS_EMPTY_IMPL_HELPER(args) PRINTX_IS_EMPTY_IMPL_CHECK args
#define PRINTX_IS_EMPTY_IMPL_CHECK(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, N, ...) N
#define PRINTX_IS_EMPTY(...) PRINTX_IS_EMPTY_IMPL(__VA_ARGS__)
#endif


//取反只能用这种方式
#define PRINTX_NOT(x) PRINTX_NOT_IMPL(x)
#define PRINTX_NOT_IMPL(x) PRINTX_NOT_IMPL_HELPER_##x
#define PRINTX_NOT_IMPL_HELPER_0 1 
#define PRINTX_NOT_IMPL_HELPER_1 0

//非空参数只能用这种
#define PRINTX_IS_NOT_EMPTY(...) PRINTX_NOT(PRINTX_IS_EMPTY(__VA_ARGS__))

//选择只能用这个
#define PRINTX_IF_ELSE(condition) PRINTX_CONCAT(PRINTX_IF_, condition)
#define PRINTX_CONCAT(a, b) a##b
#define PRINTX_IF_0(...) 
#define PRINTX_IF_1(...) __VA_ARGS__


//主宏实现
#define swgPrtX(fmt, ...) \
	do { \
		static const char __fmt_str[] __attribute__((section(".log_format"), used)) = fmt; \
		PRINTX_IF_ELSE(PRINTX_IS_EMPTY(__VA_ARGS__)) \
		( \
			log_record0(((INT16U)((uintptr_t)__fmt_str - (uintptr_t)LOG_FORMAT_START))); \
		) \
		PRINTX_IF_ELSE(PRINTX_IS_NOT_EMPTY(__VA_ARGS__)) \
		( \
			LogArg args[] = { PRINTX_DISPATCH(__VA_ARGS__)(__VA_ARGS__) }; \
			log_record(((INT16U)((uintptr_t)__fmt_str - (uintptr_t)LOG_FORMAT_START)), args, sizeof(args)/sizeof(LogArg)); \
		) \
	} while(0)


// 函数声明
void log_record0(uint16_t index);
void log_record(uint16_t index,  LogArg args[], uint8_t arg_count);


#define RTT_BUFFER_SIZE 1024
extern char rtt_buffer[];
#define pCmdParaX	((INT8U *)((uintptr_t)rtt_buffer + RTT_BUFFER_SIZE))		//这实际上是个固定地址了：带参数的命令的地址


#endif
