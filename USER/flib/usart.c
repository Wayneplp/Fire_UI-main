/**
  ******************************************************************************
  * @file    usart.c
  * @author  fengwu yang
  * @version V1.0.0
  * @date    2019/10/12
  * @brief   串口配置函数
				
  ******************************************************************************
  */
#define USART_C_
#include "usart.h"
#include "IAP.h"
#include "swgGlobals.h"
///****************************串口1****************************/
////接收环形队列
//rb_t rb_t_usart1_read;
////环形队列缓存数组
//unsigned char rb_t_usart1_read_buff[rb_t_usart1_read_buff_len];
////从缓存拷贝数据使用
//unsigned char usart1_read_buff_copy[rb_t_usart1_read_buff_len];
////接收计数
//int usart1_read_count=0;


////发送环形队列
//rb_t rb_t_usart1_send;
////环形队列缓存数组
//unsigned char rb_t_usart1_send_buff[rb_t_usart1_send_buff_len];
////串口提取环形队列1个字节
//unsigned char rb_t_usart1_send_byte;
////空闲中断标志
//unsigned char usart1_idle_flag=0;


/*******************************************usart2********************************************/
/***串口接收环形队列****/
//环形队列变量
rb_t rb_t_usart2_read;
//环形队列缓存
unsigned char rb_t_usart2_read_buff[rb_t_usart2_read_buff_len];
//从缓存拷贝数据使用
unsigned char usart2_read_buff_copy[rb_t_usart2_read_buff_len];
//自定义空闲中断
int usart2_read_count=0;
int usart2_read_count_copy=0;
int usart2_read_idle_count=0;
char usart2_idle_flag=0;

/**
* @brief   串口初始化
* @param   bound  波特率
* @param   None
* @param   None
* @retval  None
* @warning None
* @example 
**/
void uart_init(u32 bound1,u32 bound2){
//  //GPIO端口设置
//  GPIO_InitTypeDef GPIO_InitStructure;
//	USART_InitTypeDef USART_InitStructure;
//	NVIC_InitTypeDef NVIC_InitStructure;
	
//	//创建环形队列(用于串口接收数据)
//	rbCreate(&rb_t_usart1_read, rb_t_usart1_read_buff, rb_t_usart1_read_buff_len);
//	//创建环形队列(用于串口发送数据)
//	rbCreate(&rb_t_usart1_send, rb_t_usart1_send_buff, rb_t_usart1_send_buff_len);
	//创建环形队列(用于串口接收数据)
	rbCreate(&rb_t_usart2_read, rb_t_usart2_read_buff, rb_t_usart2_read_buff_len);
	//创建环形队列(用于缓存网络数据)
	rbCreate(&rb_t_net_read, rb_t_net_read_buff, rb_t_net_read_buff_len);
	
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2|RCC_APB1Periph_USART3, ENABLE);
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB|RCC_APB2Periph_USART1|RCC_APB2Periph_AFIO , ENABLE);

//		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
//		RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
//    GPIO_StructInit(&GPIO_InitStructure);
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_9;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
//		GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;				//配置推挽输出
//		GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;					//配置为上拉
//    GPIO_Init(GPIOA,&GPIO_InitStructure);
//    GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
//    GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);    //只需配置第二功能, (第二功能表示复用功能)?
//	
//		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
//		RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);		//注意这里几个串口可能在APB1或APB2上
//    GPIO_StructInit(&GPIO_InitStructure);
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//		GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
//		GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
//    GPIO_Init(GPIOA,&GPIO_InitStructure);
//    GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2 );
//    GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2 );    //只需配置第二功能, (第二功能表示复用功能)?
//  
//  //USART 初始化设置
//	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
//	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
//	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
//	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
//	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
//	
//	USART_InitStructure.USART_BaudRate = bound1;//串口波特率
//  USART_Init(USART1, &USART_InitStructure); //初始化串口1
//	
//	USART_InitStructure.USART_BaudRate = bound2;//串口波特率
//	USART_Init(USART2, &USART_InitStructure); //初始化串口2
//	
////	/*串口--1*/
////	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
////	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=3;
////	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;		
////	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			
////	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
//	
//	/*串口--2*/
//	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			
//	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
//	
//  USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启串口接受中断
//	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//开启串口接受中断
//		
//	USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);//空闲中断
//	
//  USART_Cmd(USART1, ENABLE);                    //使能串口
//	USART_Cmd(USART2, ENABLE);                    //使能串口
}


/**
* @brief  串口中断发送数据
* @param  c:数据的首地址  cnt:发送的数据个数
* @param  None
* @param  None
* @retval None
* @example 
**/
void usart1_send_it(char *c, uint32_t cnt)
{
//	PutData(&rb_t_usart1_send,c,cnt);
	ptn1(c);
//	USART_ITConfig(USART1, USART_IT_TXE, ENABLE);
}


/**
* @brief  串口发送字符串数据
* @param  *c:发送的数据指针  cnt:数据个数
* @param  None
* @param  None
* @retval None
* @example 
**/
void usart1_send(char *c,uint32_t cnt)
{
	USART_SendData(USART1, *c++);
	while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET );
}

/**
* @brief  串口发送字符串数据
* @param  *c:发送的数据指针  cnt:数据个数
* @param  None
* @param  None
* @retval None
* @example 
**/
void usart2_send(char *c,uint32_t cnt)
{
	//usart1_send_it(c, cnt);//打印日志
	ptn1(c);
	while(cnt--)
	{
		USART_SendData(USART6, *c++);
		while(USART_GetFlagStatus(USART6, USART_FLAG_TXE) == RESET );
	}
}



/**
* @brief  串口2自定义空闲中断检测(放到1ms定时器)
* @param  value: 空闲时间
* @param  None
* @param  None
* @retval None
* @example 
**/
void usart2_idle_loop(int value){
	if(usart2_read_count!=0){//串口接收到数据
		if(usart2_read_count_copy != usart2_read_count){
			usart2_read_count_copy = usart2_read_count;
			usart2_read_idle_count=0;
		}
		else{
			usart2_read_idle_count ++;
			if(usart2_read_idle_count>value){
				usart2_read_idle_count=0;
				
				usart2_read_count_copy = usart2_read_count;
				usart2_read_count = 0;
				usart2_idle_flag = 1;//空闲标志
			}
		}
	}
}


////串口中断服务程序
//void USART1_IRQHandler(void)
//{
//	u8 Res;
//	if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
//	{
//		Res =USART_ReceiveData(USART1);	//读取接收到的数据
//		
//		PutData(&rb_t_usart1_read,&Res,1);
//		usart1_read_count++;
//		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
//	}
//	else if(USART_GetITStatus(USART1,USART_IT_IDLE) == SET)//空闲中断
//	{
//		USART1->DR; //清除USART_IT_IDLE标志
//		usart1_idle_flag = 1;
//  }
//	
//	if(USART_GetITStatus(USART1, USART_IT_TXE) != RESET)
//  {
//    if(rbCanRead(&rb_t_usart1_send)>0)//如果里面的数据个数大于0
//    {
//			rbRead(&rb_t_usart1_send,&rb_t_usart1_send_byte,1);
//			USART_SendData(USART1, rb_t_usart1_send_byte);
//    }
//    else
//    {
//      //发送字节结束			
//      USART_ClearITPendingBit(USART1,USART_IT_TXE);
//      USART_ITConfig(USART1, USART_IT_TXE, DISABLE);
//      USART_ITConfig(USART1, USART_IT_TC, ENABLE);
//    }
//  }
//	//发送完成
//  if (USART_GetITStatus(USART1, USART_IT_TC) != RESET)
//  {
//    USART_ClearITPendingBit(USART1,USART_IT_TC);
//    USART_ITConfig(USART1, USART_IT_TC, DISABLE);
//  }
//} 



//串口中断服务程序
void USART6_IRQHandler(void)
{
	char data;
	char socket_id;
	u8 Res;
	static uint8_t rx_buffer[200];  // 接收缓冲区
    static uint8_t rx_index = 0;    // 接收索引
	INT8U rx_data;
	static uint8_t error_count = 0;
	if(USART_GetITStatus(USART6, USART_IT_RXNE) != RESET)
	{
//		USART_ClearITPendingBit(USART6, USART_IT_RXNE);	
//	  return;
		Res =USART_ReceiveData(USART6);	//读取接收到的数据
		if(log_display){
//			ptb1(Res);
		}
		PutData(&rb_t_usart2_read,&Res,1);
		
		//解析网络数据
		if(network_module_extract_data(Res, &data, &socket_id))
		{
				PutData(&rb_t_net_read, &data,1);
		}
		
//		USART_SendData(USART1, Res);
		usart2_read_count++;
		
		
		rx_data = (USART6->DR);
		#if 1
		rx_buffer[rx_index++] = rx_data;
		if(rx_data == '\n') {
        rx_buffer[rx_index] = '\0';  // 字符串结束符
			#if 1
				// 根据不同的返回内容进行处理
				if(strstr((char*)rx_buffer, "+QLTS:") != NULL) {
						// 解析时间字符串
						int year;
						int month, day, hour, minute, second;
						sscanf((char*)rx_buffer, "+QLTS: \"%d/%d/%d,%d:%d:%d", 
							&year, &month, &day, &hour, &minute, &second);
						if(year<2069){
							// swgPrt("4G\n");
							uint32_t timestamp = swgTimeToTimestamp(year, month, day, 
																hour, minute, second);
							swgSetSysTime(timestamp);
							//swgPrt("时间设置成功\n");
						}
						else if(error_display){
							// swgPrt("4G_runout\n");
						}

				}
			#endif
				else if(strstr((char*)rx_buffer, "+CSQ:") != NULL) {
						// 解析信号强度
						sscanf((char*)rx_buffer, "+CSQ: %d", &rssi);
						// 处理信号强度...
//					swgPrt("rssi=%d\n",rssi);
				}
				else if(strstr((char*)rx_buffer, "+QLBS:") != NULL) {
						// 解析位置信息
						float lon, lat;
						int status;
						sscanf((char*)rx_buffer, "+QLBS: %d,%f,%f", 
									 &status, &lon, &lat);
						// 处理位置信息...
				}
			else if (strstr((char*)rx_buffer, "ERROR") != NULL){
				error_count++;
//				swgPrt("4G_error%d\n",error_count);
				if(error_count >= 10){
					swgSetFlag(_4G_RECONNECT_FLAG);
					error_count = 0;
				}
            }
			else if(strstr((char*)rx_buffer, "SEND OK") != NULL){
				if(error_count > 0){
					error_count--;
				}
			}
			//下发指令
      else if(strstr((char*)rx_buffer, "CMD") != NULL&&server_cmd_signal==0) {
				// 将接收到的指令内容复制到server_cmd_content中
				strncpy(server_cmd_content, (char*)rx_buffer, sizeof(server_cmd_content) - 1);
				server_cmd_content[sizeof(server_cmd_content) - 1] = '\0';  // 确保字符串结束
				server_cmd_signal = 1;
				//swgPrt("收到服务器指令: %s\n", server_cmd_content);
				}
											 
            // 重置接收索引，准备接收下一行
				rx_index = 0;
			}
			// 防止缓冲区溢出
			if(rx_index >= sizeof(rx_buffer)) {
					rx_index = 0;
			}
			#endif
		
	
		USART_ClearITPendingBit(USART6, USART_IT_RXNE);	
	}
}



/**
* @brief  使用microLib的方法,使用printf
* @warningg 勾选 microLib
* @param  None
* @param  None
* @param  None
* @retval None
* @example 
**/

int fputc(int ch, FILE *f)
{
	static char flage=0;
	uint8_t data = ch;
	if(!flage)
	{
	  flage=1;
		USART_ClearITPendingBit(USART1,USART_IT_TC);//解决printf丢失第一个字节的问题
	}
	usart1_send_it((char *)&data, 1);
  return ch;
}

