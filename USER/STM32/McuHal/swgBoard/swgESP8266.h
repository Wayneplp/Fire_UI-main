#ifndef _swgESP8266_H
#define _swgESP8266_H

#include "stm32f10x.h"
#include "swgGlobals.h"


//ESP8266定义
//##############################################################################
//变量
#define RX_BUFFER_SIZE 1024 //定义接收缓冲区大小

extern char rx_buffer[]; //定义接收缓冲区数组
extern uint16_t rx_index; //定义接收缓冲区索引
extern uint8_t ok_received; //定义标志位
extern uint8_t reset_flag;
extern int WIFI_Connect_num; //响应等待次数
extern int WIFI_Connect_task;
extern int Key_flag;
//0 代表WIFI测试“OK”
//1 代表WIFI AT+CWMODE=1
//2 代表WIFI AT+CIFSR
// Local network example omitted.
// Local network example omitted.
//5 代表WIFI AT+CIPMODE=1
//6 代表WIFI AT+CIPSEND
//int AK_T = 0;
//int TTemp;
//char Res;  //接受字符
//int8 aa;
//uint16 USART5_RX_STA;  //字符端接受标志位
//int connect_num;//字符接受长度
//int pp_num;//字符接受总长度   无作用  主要在线调试用
extern int Connect_OK ;//WIFI连接  1 表示连接上了   0 表示未连接上
//char uart5_rx[400];//字符串接收
//char Get_Meaasge[400]; //接受数组
void WIFI_Connect_Hinder(void); 
//void Send_mesaage(char send[]);
void AT_Order(char *send);
//void uart5_handler();
void USART_Send_String(USART_TypeDef* USARTx, u8 *Data, ...);
#endif


