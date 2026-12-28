/**
  ******************************************************************************
  * @file    Project/STM32F2xx_StdPeriph_Template/stm32f2xx_it.c 
  * @author  MCD Application Team
  * @version V1.2.0
  * @date    13-April-2012
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2012 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f2xx_it.h"
#include "swgGlobals.h"
#include "adc.h"
/** @addtogroup Template_Project
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief   This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
  //TimingDelay_Decrement();
}

/******************************************************************************/
/*                 STM32F2xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f2xx.s).                                               */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 

int jinbao_flag=0;

/*******************************************************************************
* Function Name  : USART1_IRQHandler
* Description    : This function handles USART1 global interrupt request.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/



void USART1_IRQHandler(void)
{
	static char rxBuf[100];
	static INT8U p = 0;
	INT8U dat;
	
	if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
	{
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);	

		dat = (USART1->DR);
		ptb1(dat);

		#if 1
    		rxBuf[p++]=dat;
		
		if(dat!='\n')
			{
				if(p>=99)
					p = 0;
			}
		else
			{
				memcpy((char *)strIn,(char *)rxBuf,p);
				strIn[p]= 0;
				p = 0;
				swgSetFlag(CMD_FLAG);
			}
		#endif 
	}  
}


void USART2_IRQHandler(void)
{

	INT8U dat;
	if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
	  {
		USART_ClearITPendingBit(USART2, USART_IT_RXNE);	
		dat = (USART2->DR);
		// ptb1(dat);
//			ptb1(0x99);
    // swgPrt("%x",dat);
    RT_store(dat);//调用原来的软串口接收
	  }
}

void USART3_IRQHandler(void)
{
	
	INT8U dat;
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
	 	 {
			USART_ClearITPendingBit(USART3, USART_IT_RXNE);	
			dat = (USART3->DR);
			ptb1(dat);

	 	 }

}



//5A A5 06 83 00 00 01 5A 11 后六个字节是有差异的，83为收，82为发
void UART4_IRQHandler(void)
{
    uint8_t dat;
    static uint8_t RxState = 0;
    static uint8_t RxBuffer[15];  // 接收缓冲区
    static uint8_t RxCount = 0;   // 接收计数
    static uint8_t RxLength = 0;
    uint16_t screen_addr =0;
    if(USART_GetITStatus(UART4, USART_IT_RXNE) != RESET)
    {
        USART_ClearITPendingBit(UART4, USART_IT_RXNE);    
        dat = UART4->DR;
        switch(RxState)
        {
            case 0:  // 等待帧头1
                if(dat == 0x5A) {
                    RxBuffer[0] = dat;
                    RxState = 1;
                }
                break;
                
            case 1:  // 等待帧头2
                if(dat == 0xA5) {
                    RxBuffer[1] = dat;
                    RxState = 2;
                } else {
                    RxState = 0;
                }
                break;
                
            case 2:  // 接收长度
                RxLength = dat;
                RxBuffer[2] = dat;
                RxState = 3;
                RxCount = 0;
                break;
                
            case 3:  // 接收数据
                RxBuffer[3 + RxCount] = dat;
                RxCount++;
                if(RxCount >= RxLength) {  // 接收完成
                    RxState = 0;
                    // swgPrt("RxLength=%d\n",RxLength);
                    // swgPrt("data:");
                    // for(int i=0;i<3+RxLength;i++){
                    //     swgPrt("%x ",RxBuffer[i]);
                    // }
                    // swgPrt("\n");
                    // 检查是否是有效的控制命令
                    if(RxBuffer[3] == 0x83) {
                        if((RxBuffer[4] &0xF0)==0x90) {  // 收到屏幕反馈的当前在那个界面的信息
                            screen_addr =(uint16_t)(RxBuffer[4])<<8|RxBuffer[5];
                            // swgPrt("screen_addr=%x\n",screen_addr);
                            global_dir = screen_addr;
                            local_dir = screen_addr;
                            arrows_dir[0]=0;
                            arrows_dir[1]=0;
                            switch(screen_addr) {
                                case 0x9000: screen_current_page = 0xFF; break; // 0.0主界面
                                
                                case 0x9100: screen_current_page = 0x01; break; // 1.0信息查询
                                case 0x9110: screen_current_page = 0x10; break; // 1.1火灾警报记录
                                case 0x9120: screen_current_page = 0x11; break; // 1.2气体警报记录
                                case 0x9130: screen_current_page = 0x12; break; // 1.3联动记录
                                case 0x9140: screen_current_page = 0x13; break; // 1.4故障记录
                                case 0x9150: screen_current_page = 0x14; break; // 1.5传感器数据
                                case 0x9160: screen_current_page = 0x15; break; // 1.6分区设置
                                
                                case 0x9200: screen_current_page = 0x02; break; // 2.0系统设置
                                case 0x9210: screen_current_page = 0x20; break; // 2.1密码设置
                                case 0x9220: screen_current_page = 0x21; break; // 2.2打印设置
                                case 0x9230: screen_current_page = 0x22; swgPrt("探测器设置\n");break; // 2.3探测器设置
                                case 0x9240: screen_current_page = 0x23; swgPrt("分区数量设置\n");break; // 2.4分区数量设置
                                case 0x9250: screen_current_page = 0x24; swgPrt("灭火器延时设置\n");break; // 2.5灭火器延时设置
                                // case 0x9300: screen_current_page = 0x03; break; // 系统自检
                                // case 0x9310: screen_current_page = 0x30; break; // 所有部位自检
                                // case 0x9320: screen_current_page = 0x31; break; // 检测输出自检
                                // case 0x9321: screen_current_page = 0x32; break; // 输入自检
                                // case 0x9322: screen_current_page = 0x33; break; // 输出自检
                                // case 0x9330: screen_current_page = 0x34; break; // 指示灯自检
                                // case 0x9340: screen_current_page = 0x35; break; // 打印机自检
                                // case 0x9350: screen_current_page = 0x36; break; // 探测器自检
                                // case 0x9400: screen_current_page = 0x04; break; // 联动控制
                                // case 0x9410: screen_current_page = 0x40; break; // 声光控制
                                // case 0x9420: screen_current_page = 0x41; break; // 输出控制
                                
                                case 0x9500: screen_current_page = 0x05; break; // 3.0系统信息

                                case 0x9600: screen_current_page = 0x06; break; // 4.0系统复位
                                case 0x9610: screen_current_page = 0x60; break; // 4.1设备初始化
                                case 0x9620: screen_current_page = 0x61; break; // 4.2设备复位
                                default:     swgPrt("unknown screen_addr=%x\n",screen_addr);break;
                            }
                            // swgPrt("screen_current_page=%x\n",screen_current_page);
                        }
                        else if((RxBuffer[4]&0x0F)==0x06&&(RxBuffer[5]&0xF0)==0x50) {  // 翻页命令，06表示每个界面的第6行
                                screen_operation_flag = (RxBuffer[4]&0xF0)|((RxBuffer[8]&0x0F)+8);
                        }
                        else if((RxBuffer[4]&0xFF)==0x65) {  // 设备初始化
                            if(RxBuffer[5]==0x60){
                                screen_operation_flag = 0x66;
                            }
                            else if(RxBuffer[5]==0x70){
                                screen_operation_flag = 0x67;
                            }
                        }
                        else if((RxBuffer[4]&0xFF)==0x60){
                            if(RxBuffer[5]==0x00){
                                screen_operation_flag = 0x68;//保存配置
                                //记录密码，直接操作写入flash
                                all_default_config.password = (uint32_t)(RxBuffer[11])<<24|(uint32_t)(RxBuffer[12])<<16|(uint32_t)(RxBuffer[13])<<8|(uint32_t)(RxBuffer[14]);
                            }
                        }
                        else if((RxBuffer[4]&0xFF)==0x61){
                            if(RxBuffer[5]==0x05){
                              all_default_config.print_flag[0] = RxBuffer[8];
                            }
                            else if(RxBuffer[5]==0x10){
                              all_default_config.print_flag[1] = RxBuffer[8];
                            }
                            else if(RxBuffer[5]==0x15){
                              all_default_config.print_flag[2] = RxBuffer[8];
                            }
                            else if(RxBuffer[5]==0x20){
                              all_default_config.print_flag[3] = RxBuffer[8];
                            }
                            else if(RxBuffer[5]==0x25){   //探测器数量+1
                              if(all_default_config.detector_num_temp<200){
                                all_default_config.detector_num_temp = all_default_config.detector_num_temp+1;
                              }
                            }
                            else if(RxBuffer[5]==0x30){   //探测器数量-1
                              if(all_default_config.detector_num_temp>0){
                                all_default_config.detector_num_temp = all_default_config.detector_num_temp-1;
                              }
                            }
                            else if(RxBuffer[5]==0x35){   //探测器数量确认
                              all_default_config.detector_default_num = all_default_config.detector_num_temp;
                            }
                            else {
                              swgPrt("打印设置error\n");
                              return;
                            }        
                            // swgPrt("RxBuffer[5],RxBuffer[8]=%d,%d\n",RxBuffer[5],RxBuffer[8]);
                            if(RxBuffer[5]==0x35){
                              screen_operation_flag = 0x68;                  
                            }
                        }
                        else if((RxBuffer[4]&0xFF)==0x62){
                            if(RxBuffer[5]==0x25){   //分区及控制器数量+1
                              if(all_default_config.ziban_num_temp<200){
                                all_default_config.ziban_num_temp = all_default_config.ziban_num_temp+1;
                              }
                            }
                            else if(RxBuffer[5]==0x30){   //分区及控制器数量-1
                              if(all_default_config.ziban_num_temp>0){
                                all_default_config.ziban_num_temp = all_default_config.ziban_num_temp-1;
                              }
                            }
                            else if(RxBuffer[5]==0x35){   //分区及控制器数量确认
                              all_default_config.ziban_default_num = all_default_config.ziban_num_temp;
                            }
                            else {
                              swgPrt("分区及控制器数量设置error\n");
                              return;
                            }        
                            if(RxBuffer[5]==0x35){
                              screen_operation_flag = 0x68;                  
                            }
                        }
                        else if((RxBuffer[4]&0xFF)==0x63){
                            if(RxBuffer[5]==0x25){   //灭火器延时+1
                              if(all_default_config.fire_delay_temp<90){
                                all_default_config.fire_delay_temp = all_default_config.fire_delay_temp+1;
                              }
                            }
                            else if(RxBuffer[5]==0x30){   //灭火器延时-1
                              if(all_default_config.fire_delay_temp>0){
                                all_default_config.fire_delay_temp = all_default_config.fire_delay_temp-1;
                              }
                            }
                            else if(RxBuffer[5]==0x35){   //灭火器延时确认  
                              all_default_config.fire_delay_default_num = all_default_config.fire_delay_temp;
                            }
                            else {
                              swgPrt("灭火器延时设置error\n");
                              return;
                            }        
                            if(RxBuffer[5]==0x35){
                              screen_operation_flag = 0x68;                  
                            }
													}
                        else if((RxBuffer[4]&0xFF)==0x64){
                          for(int i=0;i<RxLength+3;i++){
                            swgPrt("%x ",RxBuffer[i]);
                          }
                          swgPrt("\n");

                          // 处理0x64指令，设置时间相关参数，使用switch-case
                          // 0x6410: 年，0x6420: 月，0x6430: 日，0x6440: 时，0x6450: 分
                          // RxBuffer[5]为类型，RxBuffer[6~7]为数据（高低字节），如0x001d
                          switch(RxBuffer[5]) {
                              case 0x10: { // 年
                                  time_tmp[0] = ((uint16_t)RxBuffer[7] << 8) | RxBuffer[8];
                                  break;
                              }
                              case 0x20: { // 月
                                  time_tmp[1] = ((uint16_t)RxBuffer[7] << 8) | RxBuffer[8];
                                  break;
                              }
                              case 0x30: { // 日
                                  time_tmp[2] = ((uint16_t)RxBuffer[7] << 8) | RxBuffer[8];
                                  break;
                              }
                              case 0x40: { // 时
                                  time_tmp[3] = ((uint16_t)RxBuffer[7] << 8) | RxBuffer[8];
                                  break;
                              }
                              case 0x50: { // 分
                                  time_tmp[4] = ((uint16_t)RxBuffer[7] << 8) | RxBuffer[8];
                                  break;
                              }
                              case 0x60: { //
                                // uint32_t timestamp = swgTimeToTimestamp(time_tmp[0], time_tmp[1], time_tmp[2],
                                //   time_tmp[3], time_tmp[4], 0);
                                screen_operation_flag = 0x68;//保存配置
                                  swgPrt("设置时间: %d-%d-%d %d:%d\n", time_tmp[0], time_tmp[1], time_tmp[2], time_tmp[3], time_tmp[4]);
                                  // swgPrt("timestamp=%d\n",timestamp);
                                  // swgSetSysTime(timestamp);
                                  // uint16_t year;
                                  // uint8_t month, day, hour, minute, second;
                                  // swgTimestampToTime(timestamp, &year, &month, &day, &hour, &minute, &second);
                                  // swgPrt("设置时间: %d-%d-%d %d:%d\n", year, month, day, hour, minute);
                                  break;
                              }
                              default:
                                  swgPrt("未知的0x64指令类型: %x\n", RxBuffer[5]);
                                  break;
                          }
                        }
                    }
                }
                break;
                
            default:
                RxState = 0;
                break;
        }
    }
}




void UART5_IRQHandler(void) 
{
	INT8U dat;
		if(USART_GetITStatus(UART5, USART_IT_RXNE) != RESET)
	 	 {
			USART_ClearITPendingBit(UART5, USART_IT_RXNE);	
			dat = (UART5->DR);
			ptb6(dat);

	 	 }
}

//swgUartX Uart6_4g,*pUart_4g;	
//void USART6_IRQHandler(void) 
//{
//    static uint8_t rx_buffer[200];  // 接收缓冲区
//    static uint8_t rx_index = 0;    // 接收索引
//	INT8U rx_data;
//	if(USART_GetITStatus(USART6, USART_IT_RXNE) != RESET)
//	{
//		USART_ClearITPendingBit(USART6, USART_IT_RXNE);	
//		rx_data = (USART6->DR);
//        ptb1(rx_data);
//        #if 1
//        rx_buffer[rx_index++] = rx_data;
//		ptb1(rx_data);
//		if(rx_data == '\n') {
//            rx_buffer[rx_index] = '\0';  // 字符串结束符
//            
//            // 根据不同的返回内容进行处理
//            if(strstr((char*)rx_buffer, "+QLTS:") != NULL) {
//                // 解析时间字符串
//                int year;
//                int month, day, hour, minute, second;
//				swgPrt("现在时间是%s\n",(char*)rx_buffer);
//                sscanf((char*)rx_buffer, "+QLTS: \"%d/%d/%d,%d:%d:%d", 
//                       &year, &month, &day, &hour, &minute, &second);
//                uint32_t timestamp = swgTimeToTimestamp(year, month, day, 
//                                                      hour, minute, second);
//                swgSetSysTime(timestamp);
//				swgPrt("时间设置成功\n");

//            }
//            else if(strstr((char*)rx_buffer, "+CSQ:") != NULL) {
//                // 解析信号强度
//                int rssi;
//                sscanf((char*)rx_buffer, "+CSQ: %d", &rssi);
//                // 处理信号强度...
//            }
//            else if(strstr((char*)rx_buffer, "+QLBS:") != NULL) {
//                // 解析位置信息
//                float lon, lat;
//                int status;
//                sscanf((char*)rx_buffer, "+QLBS: %d,%f,%f", 
//                       &status, &lon, &lat);
//                // 处理位置信息...
//            }
//            
//            // 重置接收索引，准备接收下一行
//            rx_index = 0;
//        }
//        // 防止缓冲区溢出
//        if(rx_index >= sizeof(rx_buffer)) {
//            rx_index = 0;
//        }
//        #endif
//		
//	}		
//}

//下载micromeet 准备自我介绍，准备coding

// 处理CAN1_FIFO0信息，
//1. 预警报文ID: 0x18E9F4C8+ID，因此判断最后四位
//2. 请求校时ID: 0x18EFF4**
extern float sensor_1[5];
int ziban_i=0;
void ProcessCAN1_FIFO0(CanRxMsg* RxMessage) {
    // 在这里处理接收到的 CAN 扩展帧数据
    // 示例：可以将数据打印、存储或触发其他逻辑
	uint8_t ID;
//	swgPrt("0x%x\n",RxMessage->ExtId);
  if((RxMessage->ExtId)>>12==0x18E9F){
      //预警报文
      ID=(RxMessage->ExtId&0x1FF)-0xC8;
      if(ID<all_default_config.detector_default_num+1){
        all_sensor_params[ID].alive=20;	//刷新在线状态
      }
      all_sensor_params[ID].warning=RxMessage->Data[0];//预警信息
      if(RxMessage->Data[0]<0x04&&RxMessage->Data[1]!=0x02){
        all_sensor_params[ID].faults=RxMessage->Data[1];//故障信息
      }
    	}
	else if(RxMessage->ExtId>>8==0x18EFF4){
		//请求校时报文
		#if 0
		for(int i=0;i<RxMessage->DLC;i++){
			swgPrt6("请求校时：%x\n",RxMessage->Data[i]);
			}
		#endif
		}
	else if(RxMessage->ExtId>>24==0x1A){
		//查询传感器返回报文
		ID=0xFF&(RxMessage->ExtId)>>16;
		if(RxMessage->Data[0]==0xA7&&RxMessage->Data[1]==0x41){//查询传感器启用状态功能
			all_sensor_params[ID].sensor_enable_state=RxMessage->Data[2];
			all_sensor_params[ID].sensor_enable_state_VOC=RxMessage->Data[3];
			}
		else if(RxMessage->Data[0]==0xab&&RxMessage->Data[1]==0x01){//查询传感器数值功能
			all_sensor_params[ID].co_concentration=RxMessage->Data[2];
			all_sensor_params[ID].temp0=RxMessage->Data[3];
      // if(ID==1){
      //   swgPrt("temp0=%d\n",all_sensor_params[ID].temp0);
      // }
			all_sensor_params[ID].smoke_detected=RxMessage->Data[4];
			}
		else if (RxMessage->Data[0]==0xab&&RxMessage->Data[1]==0x02){//查询外接温度传感器数值
			all_sensor_params[ID].temp1=RxMessage->Data[2];
			all_sensor_params[ID].temp2=RxMessage->Data[3];
			all_sensor_params[ID].temp3=RxMessage->Data[4];
			all_sensor_params[ID].temp4=RxMessage->Data[5];
			}
		else if (RxMessage->Data[0]==0xab&&RxMessage->Data[1]==0x03){//查询烟雾传感器数值
			all_sensor_params[ID].smoke=RxMessage->Data[2];
			}
		else if (RxMessage->Data[0]==0xa7&&RxMessage->Data[1]==0x21&&RxMessage->Data[2]==0x10){//查询传感器报警标志
			all_sensor_params[ID].co_rise_alarm=RxMessage->Data[3];
			all_sensor_params[ID].co_exceed_alarm=RxMessage->Data[4];
			all_sensor_params[ID].smoke_exceed_alarm=RxMessage->Data[5];
			all_sensor_params[ID].temp_rise_alarm=RxMessage->Data[6];
			all_sensor_params[ID].temp_exceed_alarm=RxMessage->Data[7];
			}
		else if (RxMessage->Data[0]==0xa7&&RxMessage->Data[1]==0x21&&RxMessage->Data[2]==0x06){//查询氢气传感器报警标志
			all_sensor_params[ID].H2_exceed_alarm=RxMessage->Data[3];
			all_sensor_params[ID].H2_rise_alarm=RxMessage->Data[4];
			swgPrt("H2_data:%d %d\n",RxMessage->Data[3],RxMessage->Data[4]);
			}
		else if (RxMessage->Data[0]==0xa7&&RxMessage->Data[1]==0x21&&RxMessage->Data[2]==0x07){//查询VOC传感器报警标志
			all_sensor_params[ID].voc_exceed_alarm=RxMessage->Data[3];
			all_sensor_params[ID].voc_rise_alarm=RxMessage->Data[4];
			}
		else if (RxMessage->Data[0]==0xa7&&RxMessage->Data[1]==0x21&&RxMessage->Data[2]==0x15){//查询传感器高中低报警标志
//      swgPrt("%x %x %x %x \n",RxMessage->Data[4],RxMessage->Data[5],RxMessage->Data[6],RxMessage->Data[7]);
			all_sensor_params[ID].co_alarm_level=RxMessage->Data[3];
			all_sensor_params[ID].smoke_alarm_level=RxMessage->Data[4];
			all_sensor_params[ID].temp_alarm_level=RxMessage->Data[5];
			all_sensor_params[ID].H2_alarm_level=RxMessage->Data[6];
			all_sensor_params[ID].voc_alarm_level=RxMessage->Data[7];
			}
		else if (RxMessage->Data[0]==0xab&&RxMessage->Data[1]==0x11){//查询传感器高中低报警标志
		
			all_sensor_params[ID].H2=RxMessage->Data[2];
			all_sensor_params[ID].VOC=RxMessage->Data[3];
			}
		else if (RxMessage->Data[0]==0xa7&&RxMessage->Data[1]==0x42){//查询传感器高中低报警标志
			for(int ix=0;ix<4;ix++){
				all_sensor_params[ID].sensor_state=all_sensor_params[ID].sensor_state<<8;
				all_sensor_params[ID].sensor_state|=(uint32_t)RxMessage->Data[5-ix];
				}
			}
		
		//swgPrt("sensor_state=%x\n",all_sensor_params[ID].sensor_enable_state);
		//swgPrt("ID%d\n",ID);
		}
	else if(RxMessage->ExtId>>24==0x1E){
    //分区及控制器报文
		ID=0xFF&(RxMessage->ExtId)>>16;
    if(ID<all_default_config.ziban_default_num+1){
        can_ziban_data[ID].alive=20;	//刷新在线状态
      }
    // swgPrt("ID=%d\n",ID);
		for(int i=0;i<3;i++){
			can_ziban_data[ID].input[i]=RxMessage->Data[i];
		}
	}
}

void CAN1_RX0_IRQHandler(void)
{
		 CanRxMsg RxMessage;  // 定义接收消息结构体
    // 检查 FIFO0 是否有挂起的消息
    if (CAN_GetITStatus(CAN1, CAN_IT_FMP0)) {
        // 读取 FIFO0 中的消息
        CAN_Receive(CAN1, CAN_FIFO0, &RxMessage);

        // 检查是否是扩展帧（IDE 位为 1 表示扩展帧）
        if (RxMessage.IDE == CAN_Id_Extended) {
            // 处理接收到的扩展帧
            ProcessCAN1_FIFO0(&RxMessage);
        }

        // 清除中断挂起位
        CAN_ClearITPendingBit(CAN1, CAN_IT_FMP0);
    }
}

// CAN2 同时能收到其它主机的上报。按当前主机号和完整下行格式判定，禁止广播。
static uint8_t can2_control_for_this_board(const CanRxMsg *frame)
{
    if (!frame || frame->IDE != CAN_ID_EXT || frame->RTR != CAN_RTR_DATA || frame->DLC != 8u) {
        return 0;
    }

    // 主机号可在运行中修改，与本机上报使用同一个地址来源。
    uint32_t board = GetBoardId();
    if (board > MAX_BOARD_ID) return 0;
    uint32_t address = board << 16;
    uint8_t reserved;

    if (frame->ExtId == (0x0200F500u | address)) {
        // 主机控制的末字节必须为 0。非零为分区上报，不能作为命令。
        if (frame->Data[0] > 3u && frame->Data[0] != 6u) return 0;
        reserved = 1;
    } else if (frame->ExtId == (0x000000F5u | address) ||
               frame->ExtId == (0x010000F5u | address)) {
        // 旧版锁定和触发使用 00 F5，避免将 F5 00 的主板状态当成触发。
        if (frame->Data[0] >= web_IN_base + web_IN_num || frame->Data[1] > 1u) return 0;
        reserved = 2;
    } else {
        return 0;
    }

    for (uint8_t i = reserved; i < 8u; ++i) {
        if (frame->Data[i] != 0u) return 0;
    }
    return 1;
}

void ProcessCAN2_FIFO0(CanRxMsg* RxMessage) {
    if (!can2_control_for_this_board(RxMessage)) return;
    uint8_t msg_type = (RxMessage->ExtId >> 24) & 0xFF;
		swgPrt("msg_type=%x\n",msg_type);
		swgPrt("RxMessage->Data[0]=%x\n",RxMessage->Data[0]);
		swgPrt("RxMessage->Data[1]=%x\n",RxMessage->Data[1]);
    switch(msg_type) {//两种帧的中断已经测试通过
        case 0x00:  // 锁相关消息
            // 处理锁消息
			swgPrt("here11\n");
			web_control_lock(RxMessage->Data[0],1-RxMessage->Data[1]);
            break;
            
        case 0x01:  // 控制相关消息
            // 处理控制消息
			swgPrt("here22\n");
			web_trig(RxMessage->Data[0],RxMessage->Data[1]);
            break;
        case 0x02:  // 控制相关消息
            // 处理控制消息
			swgPrt("here33\n");
				switch(RxMessage->Data[0]){
					case 0://手动
						if(get_auto_mode_signal()){
							toggle_auto_mode_signal();
						}
					
            break;
						
					case 1://自动
						
						if(!get_auto_mode_signal()){
							toggle_auto_mode_signal();
						}
            break;
						
					case 2://灭火器开启
						web_signal_fire=1;
            break;
						
					case 3://灭火器关闭
						web_signal_fire=0;
            break;
					case 6://复位
						swgPrt("web_reset\n");
					
						KEY_SetFlag(KEY_RESET);
            break;
						
            
        default:
            // 未知类型的消息
            break;
					
					
				}
				
            break;
            
        default:
            // 未知类型的消息
            break;
    }
    swgPrt("receive_can2\n");
}

void CAN2_RX0_IRQHandler(void)
{	
	 CanRxMsg RxMessage;  // 定义接收消息结构体
    // 检查 FIFO0 是否有挂起的消息
    if (CAN_GetITStatus(CAN2, CAN_IT_FMP0)) {
        // 读取 FIFO0 中的消息
        CAN_Receive(CAN2, CAN_FIFO0, &RxMessage);

        ProcessCAN2_FIFO0(&RxMessage);

        // 清除中断挂起位
        CAN_ClearITPendingBit(CAN2, CAN_IT_FMP0);
    }
}

// can2发送中断函数
void CAN2_TX_IRQHandler(void) {
	static int i = 0;
    if (CAN2->TSR & CAN_TSR_RQCP0) {
        CAN2->TSR |= CAN_TSR_RQCP0; // 清除邮箱0的完成标志位
        // 在此处添加邮箱0发送完成后的处理代码
        can2_mail++;
			i++;
//		if(can2_dequeue()){
//			//发送成功
//			}
    }

    if (CAN2->TSR & CAN_TSR_RQCP1) {
        CAN2->TSR |= CAN_TSR_RQCP1; // 清除邮箱1的完成标志位
        // 在此处添加邮箱1发送完成后的处理代码
        can2_mail++;
			i++;
//		if(can2_dequeue()){
//			//发送成功
//			}
    }

    if (CAN2->TSR & CAN_TSR_RQCP2) {
        CAN2->TSR |= CAN_TSR_RQCP2; // 清除邮箱2的完成标志位
        // 在此处添加邮箱2发送完成后的处理代码
        can2_mail++;
			i++;
//		if(can2_dequeue()){
//			//发送成功
//			}
    }
	//swgPrt("can2发送成功%d条\n",i);
}


#if 1
void EXTI4_IRQHandler(void)
{
	swgEnterCrt;
	if(EXTI_GetITStatus(EXTI_Line4) != RESET)
	{
		swgRT_Rbx();
		EXTI_ClearITPendingBit(EXTI_Line4);
	}
	swgExitCrt;
}
#endif




