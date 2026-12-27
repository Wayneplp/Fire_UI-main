#include "swgESP8266.h"
#include "swgMCU.h"
#include "swgGlobals.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "stdarg.h"

//ESP8266定义
//##############################################################################
//变量
// 定义一个标志位，用于指示是否接收到 "OK"。


uint8_t ok_received = 0;

uint8_t reset_flag= 1;
// 定义一个接收缓冲区，用于存储从串口 4 接收到的数据。
char rx_buffer[RX_BUFFER_SIZE];
uint16_t rx_index = 0;

//uint8_t rx_buffer[RX_BUFFER_SIZE]; //定义接收缓冲区数组
//uint16_t rx_index = 0; //定义接收缓冲区索引
//uint8_t ok_received = 0; //定义标志位

// Local network example omitted.
#define WIFI_Name_Password "AT+CWJAP=\"LOCAL_SETTING\",\"LOCAL_SETTING\"\r\n"

#define WIFI_Server "AT+CIPSTART=\"TCP\",\"192.0.2.1\",0\r\n"

int WIFI_Connect_num=0; //响应等待次数
int WIFI_Connect_task=0;

int Connect_OK=0 ;//WIFI连接  1 表示连接上了   0 表示未连接上
int Key_flag = 0;//发送电机命令的标志位

void USART_Send_String(USART_TypeDef* USARTx, u8 *Data, ...)
{
	
//	swgPrt("go to the step");
	  //分配内存
		 va_list valist;
	  //为输入的参数初始化
	   va_start(valist, Data);
	
    while(*Data != '\0')
		{
		    USART_SendData(USARTx, *Data);
			  while(USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET); //等待串口发送完数据
			  Data++;
		}
		
		//清理为valist保留的内存
		va_end(valist);
}
void WIFI_Connect_Hinder()  //task
{


  
  //swgPrt("eins");
	if (Connect_OK != 1)
	{
		if(WIFI_Connect_task == 0)
  {
	rx_index = 0;
    WIFI_Connect_task++;
	//swgPrt("shizuku");
	//AT_Order("AT+RESTORE\r\n");
    AT_Order("AT\r\n");
	//swgPrt("I can");
    WIFI_Connect_num = 0;
	 
//    return;
  }
	
}
  
  if(ok_received==1) 
  {
	  
	//swgPrt("hallo zwei");
    rx_index = 0;
    WIFI_Connect_num = 0;
    ok_received =0; 
    //是否成功连接
    switch(WIFI_Connect_task) 
    {
	  
      case 1:
        WIFI_Connect_task++;
        AT_Order("AT+CWMODE=3\r\n");break;
      case 2:
		WIFI_Connect_task++;
        AT_Order(WIFI_Name_Password);break;  
      case 3: 
		WIFI_Connect_task++;
        AT_Order(WIFI_Server);break; 
      case 4:
        WIFI_Connect_task++;
        AT_Order("AT\r\n");break;
      case 5:
        WIFI_Connect_task++;
        AT_Order("AT+CIPMODE=1\r\n");
	  
	    break;
	  
		
      case 6:
        WIFI_Connect_task++;
//		swgDelay1ms(201);

        AT_Order("AT+CIPSEND\r\n");

		Key_flag = 1;
//		swgDelay1ms(201);
//		swgDelay1ms(101);
//	    ok_received = 0;
		
	    break;
      case 7: 
//		ok_received = 0;	
        Connect_OK = 1;
	    WIFI_Connect_num = 0;
		WIFI_Connect_task++;
        break;
      default: break;
    }
	
    return ;
  }
  //swgPrt("micro dwei");
  //swgPrt("RESET_TIME: %d",WIFI_Connect_num);
  //如果连接失败则执行此函数

	  if(WIFI_Connect_num>=20)
	  {  
		  
		//swgPrt("fuhre vier"); 
		WIFI_Connect_num = 0;
		rx_index = 0;
		switch(WIFI_Connect_task) 
		{  
		  //case 1:   Connect_OK = 1;;break; 	
	      //case 1:  AT_Order("AT\r\n"); break; 
		  case 1:  AT_Order("AT\r\n"); break; 	
		  //case 1:   AT_Order("in transing \r\n");break;	
		  case 2:   AT_Order("AT+CWMODE=3\r\n");break;
		  case 3:   AT_Order(WIFI_Name_Password);break;
		  case 4:   AT_Order(WIFI_Server);break;
		  case 5:   AT_Order("AT\r\n");break;
		  case 6:   AT_Order("AT+CIPMODE=1\r\n");break;
		  case 7:   AT_Order("AT+CIPSEND\r\n");break;
		  default: break;
		}

	  }

	 
  

}

void AT_Order(char *send)   //字段的发送  只要发送就用这个代码
{  
//	ptn1("\nsend");
//  int len = strlen((const char*)send); 
//  for(int i =0;i<len;i++)
//  {
//	ptb4(send[i]);//发送send[i]
//  }
//  ptb4('\r');
//  ptb4('\n');
//  ptn1("\n");
//	ptn4(send);
	
	USART_Send_String(UART5, (u8 *)send);
}

