#ifndef _swgUART_H
#define _swgUART_H

#include "swgGlobals.h"
#include "led_key.h"
	
#define TXP_HIGH		((PT_PORT->ODR) |= PT_PIN)		//引脚拉高
#define TXP_LOW			((PT_PORT->ODR) &= ~PT_PIN)		//引脚拉低
#define TXP_TOG         ((PT_PORT->ODR) ^= PT_PIN)		//引脚翻转

#define PT_CNT			(PT_TIM->CNT)						//表示计数器寄存器
#define PT_TIMER		(PT_TIM->SR)						//表示状态寄存器
#define TXF				TIM_IT_Update						//定义用于prt定时的溢出标志位，溢出则
#define IS_TXF			(PT_TIMER & TXF)
#define TXF_OFF 		(PT_TIMER &= ~TXF) 					//清除标志位


#if 1	//用于软串口的
#define PT_TIMER	(PT_TIM->SR)
#define TXF			TIM_IT_Update	//定义用于prt定时的溢出标志位

#define IS_TXF		(PT_TIMER & TXF)
#define TXF_OFF 	(PT_TIMER &= ~TXF)


#endif


//------------------------------------------------------------------------------
void ptb1(char c); 				//串口1输出一个字节
void ptc1(char c);				//输出一个字符
void ptn1(char *str);
char scb1(void);				//扫描串口1是否有字节

void ptb2(char c); 				//串口1输出一个字节
void ptc2(char c);				//输出一个字符
void ptn2(char *str);


void ptb4(char c); 				//串口1输出一个字节
void ptc4(char c);				//输出一个字符
void ptn4(char *str);
void ptb5(char c); 				//串口1输出一个字节
void ptc5(char c);				//输出一个字符
void ptn5(char *str);
void ptb6(char c); 				//串口1输出一个字节
void ptc6(char c);				//输出一个字符
void ptn6(char *str);
void swgInitUartX(void);
void swgInitUart1(void);
void swgInitUart2(void);
void swgInitUart3(void);
void swgInitUart4(void);
void swgInitUart5(void);
void swgInitUart6(void);

//========================软串口//////////////////////

void swgInitPrtClk(void);
void swgInitPrtIO_OUT(void);
void swgInitPrtIO_IN(void);

void swgInitPrtIO(void);
//========================================================


//=====-========2个字节数据和报头进行CRC校验==============
#define CRC_POLY 0x07

//CRC校验
uint8_t calculateCRC(const uint8_t *data, uint8_t length);

//发送两个字节专用，会附带发送报头0x55和CRC校验
void Prt2bx(uint8_t c1, uint8_t c2);


//PB4 作为收和发的引脚
//发送字符串
//uint8_t RT_data[4];//接收子板的4个字节

void RTn(char *str);//输出字符串

char swgRT_Rbx(void);//接收一个字节

#define swgPrt(format, args...)	{sprintf(str,format, ##args);swgPtn(str);}
#define swgPrt6(format, args...)	{sprintf(str,format, ##args);ptn6(str);}
#define swgPrt5(format, args...)	{sprintf(str,format, ##args);ptn5(str);}

// 添加函数声明
void UART4_DMA_Send(uint8_t* buffer, uint32_t size);
uint8_t UART4_DMA_TX_Completed(void);

// UART5 打印机。只在自检或一批日志的第一行设置打印模式。
#ifndef PRINTER_USE_ESC_POS
#define PRINTER_USE_ESC_POS 1
#endif
uint8_t UART5_PrintText(const char *text, uint8_t begin_ticket);
uint8_t UART5_DMA_TX_Completed(void);
uint8_t UART5_FinishPrint(void);
uint32_t UART5_PrintSequence(void);

// UART6 DMA传输函数 
void UART6_DMA_Send(uint8_t* buffer, uint32_t size);
uint8_t UART6_DMA_TX_Completed(void);

// 在函数声明部分添加
void UART1_DMA_Config(void);
void UART1_DMA_Send(uint8_t* buffer, uint32_t size);
uint8_t UART1_DMA_TX_Completed(void);

void UART2_DMA_Config(void);
void UART2_DMA_Send(uint8_t* buffer, uint32_t size);
uint8_t UART2_DMA_TX_Completed(void);
void RT_store(char c);
#endif

