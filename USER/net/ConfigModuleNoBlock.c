/**
  ******************************************************************************
  * @file    usart.c
  * @author  fengwu yang
  * @version V1.0.0
  * @date    2019/10/12
  * @brief   https://www.cnblogs.com/yangfengwu/p/11674814.html
  ******************************************************************************
	一,使用说明
		1,把以下程序放在1ms定时器中断中
			ConfigModuleNoBlockCnt++;
			
		2,把以下程序放到主函数
		while(1)
		{
			ConfigModuleNoBlock();//配置模块
			
			if(串口接收到一条完整的数据)
			{
			  ConfigConnectDispose(接收的数据地址,接收的数据个数);
			}
		}
			
  ******************************************************************************
  */


#define CONFIGMODULENOBLOCK_C_
#include "ConfigModuleNoBlock.h"


#include "usart.h"

#include "IAP.h"


/*********************************************************************************************************/
uint32_t ConfigModuleNoBlockCnt =0;   //配置函数延时变量,定时器内部累加
int ConfigModuleNoBlockCaseValue = 0; //控制执行哪一条Case 语句
char ConfigModuleNoBlockFlage  = 0;   //1-配置完连接 0-未配置完连接

uint32_t CompareValue=5000;                //每隔 Ms 发送一次数据
uint32_t SendNextDelay =0;                 //接收SendConfigFunction函数最后一个参数,最终传递给 ConfigModuleNoBlockCnt 控制写一条数据发送的时间
int Cnt = 0;                          //记录运行状态发送的次数
char DataReturnFlage  = 0;            //是否返回了预期的数据

char HopeReturnData1[20]="";//存储希望返回的数据
char HopeReturnData2[20]="";//存储希望返回的数据

void (*ConfigConnectDispose)(char *data,int len);//定义一个函数指针变量,用来处理模块返回的数据
void ConfigModuleRunNext(int delay);
char ConfigModuleNoBlockBuff[500];
/*********************************************************************************************************/



/**
* @brief   接收到模组数据以后,把数据传递给此函数
* @param   None
* @retval  None
* @warning None
* @example
**/
void tcp_http_into_data(char *data, int len)
{
	char *str;
	//获取版本号
	str = StrBetwString(data, "\"version\":\"","\",\"");
	if(str != NULL){
		len = strlen(str);//获取版本号长度
		if(len < FirmwareVersionLen){//版本号长度正确
			printf("\r\n获取到版本号\r\n");
			if(memcmp(str,FirmwareVersion,len) !=0){//版本号不一样
				printf("有新版本:%s\r\n",str);
				cStringRestore();
				//获取下载地址 URL
				str = StrBetwString(data, "url\":\"","\",\"");
				//URL 缓存到数组
				memset(IAPStructValue.buff,0,sizeof(IAPStructValue.buff));
				sprintf(IAPStructValue.buff,"%s",str);
				//解析 URL
				if(IAPResolveUrl(IAPStructValue.buff) ==0){
					//存储 url 到 flash
					iap_interface_set_update_url(IAPStructValue.buff,strlen(IAPStructValue.buff));
					cStringRestore();
					iap_interface_set_update_flage();//设置更新标志
					iap_interface_reset_mcu();//重启
				}
			}
			else
			{
				printf("\r\n版本已是最新,无需更新!\r\n");
			}
		}
	}
	
	ConfigModuleRunNext(CompareValue-CompareValue);//最长等待 (CompareValue)ms 然后强制执行下一条
}


/**
* @brief  发送指令配置模块,非阻塞版
* @waring 
* @param  None 
* @param  None
* @param  None
* @retval None
* @example 
**/
void ConfigModuleNoBlock(void)
{
	int len;
	if(ConfigModuleNoBlockCnt>CompareValue && ConfigModuleNoBlockFlage==0)
	{
		ConfigModuleNoBlockCnt=0;
		if(DataReturnFlage == 1)//上一条指令是OK的
		{
			Cnt=0;
			DataReturnFlage = 0;
			ConfigModuleNoBlockCaseValue ++;//执行下一条
		}
		else
		{
			Cnt ++;
			if(Cnt>=3)//超过3次重新执行
			{
				Cnt=0;
				ConfigModuleNoBlockCaseValue = 0;
			}
		}
		switch(ConfigModuleNoBlockCaseValue)
		{
			case 0://关闭GPRS模块 ,延时500ms
				network_module_rst_set(0); ConfigModuleRunNext(CompareValue-1500); break;
			case 1://启动GPRS模块 ,延时3000ms
				network_module_rst_set(1); ConfigModuleRunNext(CompareValue-3000); break;
			case 2://发送AT
				SendConfigFunction("AT\r\n",NULL,"OK",NULL,FunctionParseCompare,CompareValue);break;
			case 3://关闭回显
				SendConfigFunction("ATE0\r\n",NULL,"OK",NULL,FunctionParseCompare,CompareValue);break;
			case 4://读取SIM状态正常
				SendConfigFunction("AT+CPIN?\r\n",NULL,"+CPIN: READY",NULL,FunctionParseCompare,CompareValue);break;
			case 5://GPRS注册状态			
				SendConfigFunction("AT+CREG?\r\n",NULL,"+CREG: 0,1",NULL,FunctionParseCompare,CompareValue);break;
			case 6://是否附着了GPRS  
				SendConfigFunction("AT+CGREG?\r\n",NULL,"+CGREG: 0,1",NULL,FunctionParseCompare,CompareValue);break;
			case 7://断开移动场景
				SendConfigFunction("AT+QIDEACT=1\r\n",NULL,"OK",NULL,FunctionParseCompare,CompareValue);break;
			case 8://激活移动场景
				SendConfigFunction("AT+QIACT=1\r\n",NULL,"OK",NULL,FunctionParseCompare,CompareValue);break;
			case 9://SSL   AT+QSSLOPEN=<PDP_ctxID>,<SSL_ctxID>,<clientID>,<serveraddr>,<server_port>[,<access_mode>]
				if(IAPStructValue.SSLEN==1){//使用SSL
					len = sprintf(ConfigModuleNoBlockBuff,"AT+QSSLOPEN=1,0,%d,\"%s\",%d,1\r\n",0, IAPStructValue.IP, IAPStructValue.Port);
					ConfigModuleNoBlockBuff[len]=0;
					SendConfigFunction(ConfigModuleNoBlockBuff,NULL,"+QSSLOPEN: 0,0",NULL,FunctionParseCompare,CompareValue);break;
				}
				else{ //连接TCP 服务器 (发送/接收数据方式为直图模式)
					len = sprintf(ConfigModuleNoBlockBuff,"AT+QIOPEN=1,%d,\"TCP\",\"%s\",%d,0,1\r\n",0, IAPStructValue.IP, IAPStructValue.Port);
					ConfigModuleNoBlockBuff[len]=0;
					SendConfigFunction(ConfigModuleNoBlockBuff,NULL,"+QIOPEN: 0,0",NULL,FunctionParseCompare,CompareValue);break;
				}
				
			case 10://发送数据命令
				len = sprintf(ConfigModuleNoBlockBuff,"GET %s HTTP/1.1\r\nHost: %s\r\n\r\n",IAPStructValue.Path,IAPStructValue.IP);
				
				if(IAPStructValue.SSLEN ==1 ){//使用的SSL
					len = sprintf(ConfigModuleNoBlockBuff, "AT+QSSLSEND=%d,%d\r\n", 0, len);
				}
				else{
					len = sprintf(ConfigModuleNoBlockBuff, "AT+QISEND=%d,%d\r\n", 0, len);
				}
				ConfigModuleNoBlockBuff[len]=0;
				SendConfigFunction(ConfigModuleNoBlockBuff,NULL,NULL,NULL,NULL,CompareValue);
				ConfigModuleRunNext(CompareValue-500);//延时 500ms  后执行下一条
			break;
			
			case 11://发送get指令,获取固件信息
				len = sprintf(ConfigModuleNoBlockBuff,"GET %s HTTP/1.1\r\nHost: %s\r\n\r\n",IAPStructValue.Path,IAPStructValue.IP);
				ConfigModuleNoBlockBuff[len]=0;
				SendConfigFunction(ConfigModuleNoBlockBuff, NULL, NULL, NULL, tcp_http_into_data, CompareValue);
			break;
			
			case 12://关闭
				if(IAPStructValue.SSLEN==1){//使用SSL

					SendConfigFunction("AT+QSSLCLOSE=0\r\n",NULL,"OK","ERROR",FunctionParseCompare,CompareValue);
				}
				else{ //连接TCP 服务器 (发送/接收数据方式为直图模式)
					SendConfigFunction("AT+QICLOSE=0\r\n",NULL,"OK","ERROR",FunctionParseCompare,CompareValue);
				}
			break;
				
				
			default: 
				SendConfigFunction(NULL,NULL,NULL,NULL,NULL,CompareValue);//这句必须加,清除所有的执行函数
				DataReturnFlage=0; 
				ConfigModuleNoBlockFlage=1; break;
		}
	}
}


/**
* @brief  执行下一条
* @param  delay 延时多少时间再执行下一条
* @param  
* @retval 
* @example 
延时1000ms再执行下一条
ConfigModuleRunNext(CompareValue-1000);
立即执行下一条
ConfigModuleRunNext(CompareValue);
**/
void ConfigModuleRunNext(int delay){
	SendNextDelay = delay;
	DataReturnFlage=1;
	ConfigModuleNoBlockCnt = (SendNextDelay == 0 ? ConfigModuleNoBlockCnt:SendNextDelay);
}


/**
* @brief  发送配置指令函数
* @param  order          发送数据(字符串)
* @param  FunctionSend   发送数据(运行发送数据函数)
* @param  HopeReturn1    接收数据(希望返回的字符串1)
* @param  HopeReturn2    接收数据(希望返回的字符串2)
* @param  FunctionParse  数据处理函数
* @param  ConfigFunctionValue  控制下一条数据的发送时间,取值为 ConfigFunctionCntCom:下一条立即发送
* @retval 
* @example 
**/
void SendConfigFunction(char *order,void (*FunctionSend)(),char *HopeReturn1,char *HopeReturn2,void (*FunctionParse)(char *data,int len),uint32_t ConfigFunctionValue)
{
	memset(HopeReturnData1,NULL,strlen(HopeReturnData1));
	memset(HopeReturnData2,NULL,strlen(HopeReturnData2));
	if(HopeReturn1!=NULL)  sprintf(HopeReturnData1,"%s",HopeReturn1);//拷贝数据到数组 HopeReturn1,希望返回的数据1
	if(HopeReturn2!=NULL)  sprintf(HopeReturnData2,"%s",HopeReturn2);//拷贝数据到数组 HopeReturn1,希望返回的数据2
	if(FunctionSend!=NULL) FunctionSend();//调用一个函数发送指令
	ConfigConnectDispose = FunctionParse;//传递处理函数指针
	SendNextDelay = ConfigFunctionValue;//如果上一条数据处理成功,控制发送下一条数据的时间
	
	if(order!=NULL){
		usart2_send(order, strlen(order));
	}
}


/**
* @brief  处理配置返回数据:判断是否返回想要的数据
* @param  data
* @param  
* @retval 
* @example 
**/
void FunctionParseCompare(char *data,int len)
{
	if(strlen(HopeReturnData1) != 0 && strstr(data, HopeReturnData1))
	{
		DataReturnFlage=1;
		ConfigModuleNoBlockCnt = (SendNextDelay == 0 ? ConfigModuleNoBlockCnt:SendNextDelay);
	}
	if(strlen(HopeReturnData2) != 0 && strstr(data, HopeReturnData2))
	{
		DataReturnFlage=1;
		ConfigModuleNoBlockCnt = (SendNextDelay == 0 ? ConfigModuleNoBlockCnt:SendNextDelay);
	}
}


