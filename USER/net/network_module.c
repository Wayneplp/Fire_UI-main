#define network_module_c_

#include "network_module.h"
#include "swgGlobals.h"

void network_module_pwr_set(int value)
{
	static char f=0;
	GPIO_InitTypeDef  GPIO_InitStructure;
	if(f==0)
	{
		f=1;
		//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);
		GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_15; 
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
		GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;	 
		GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
		GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
		GPIO_Init(GPIOB, &GPIO_InitStructure);
	}
	switch(value)
	{
		case 1:
			GPIO_SetBits(GPIOB, GPIO_Pin_15);
		break;
		case 0:
			GPIO_ResetBits(GPIOB, GPIO_Pin_15);
		break;
	}
}



/**
* @brief  network_module_rst_set
* @param  value 1:ON; 0:OFF
* @param  None
* @param  None
* @retval None
* @example 
**/
void network_module_rst_set(int value)
{
	static char f=0;
	GPIO_InitTypeDef  GPIO_InitStructure;
	if(f==0)
	{
		f=1;
		
		//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);
		GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_8; 
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
		GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
		GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
		GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
		GPIO_Init(GPIOA, &GPIO_InitStructure);
	}
	switch(value)
	{
		case 1:
			GPIO_SetBits(GPIOA, GPIO_Pin_8);
		break;
		case 0:
			GPIO_ResetBits(GPIOA, GPIO_Pin_8);
		break;
	}
}





/**
* @brief  链接TCP服务器
* @param  ip_addr IP地址,字符串
* @param  port 端口号
* @param  https 0:http  1:https
* @param  None
* @retval 1:连接成功
* @example 
**/
char network_module_buff[100];
char network_module_connect_tcp(char *ip_addr,int port,char https)
{
	char len;
	char flag=0;
	memset(network_module_buff, 0, 100);
	//重启模块
	network_module_rst_set(0);
	iap_interface_delay_ms(500);
	//delay_ms(500);
	network_module_rst_set(1);
	//delay_ms(3000);
	iap_interface_delay_ms(3000);
	ConfigModuleBlock("AT\r\n",4,"OK",NULL,NULL);
	ConfigModuleBlock("ATE0\r\n",6,"OK",NULL,NULL);
	ConfigModuleBlock("AT+CPIN?\r\n",10,"+CPIN: READY",NULL,NULL);//读取SIM状态正常
	ConfigModuleBlock("AT+CREG?\r\n",10,"+CREG: 0,1",NULL,NULL);//GPRS注册状态
	ConfigModuleBlock("AT+CGREG?\r\n",11,"+CGREG: 0,1",NULL,NULL);//是否附着了GPRS
	
	ConfigModuleBlock("AT+QIDEACT=1\r\n",14,"OK",NULL,NULL);//断开移动场景
	
	ConfigModuleBlock("AT+QIACT=1\r\n",12,"OK",NULL,NULL);//启动移动场景
	
	/*连接TCP服务器*/
	if(https==1)
	{
		len = sprintf((char*)network_module_buff, "AT+QSSLOPEN=1,0,%d,\"%s\",%d,1\r\n", 0, ip_addr, port);
		network_module_buff[len]=0;
		flag = ConfigModuleBlock(network_module_buff, len, "+QSSLOPEN: 0,0", NULL,NULL);
	}
	else
	{
		len = sprintf((char*)network_module_buff, "AT+QIOPEN=1,%d,\"TCP\",\"%s\",%d,0,1\r\n", 0, ip_addr, port);
		network_module_buff[len]=0;
		flag = ConfigModuleBlock(network_module_buff, len, "+QIOPEN: 0,0", NULL, NULL);
	}
	return flag;
}




//
char NETRECV_FLAG = 0;
char NETRECV_CNT = 0;
char NETRECV_CNT2 = 0;
char NETRECV_COUNT = 0;
char NETRECV_START=0;
char NETRECV_ID=0;
char NETRECV_BUFF[20];
char NETRECV_BUFF_LEN=0;
int  NETRECV_DATA_LEN=0;//

/**
* @brief  解析NB模组返回的网络数据
* @param  Res 模组返回的数据
* @param  return_data 返回解析之后的数据(只保留网络数据)
* @param  return_id 消息id(socket 编号)
* @retval 1: 解析成功
* @example 
**/
char network_module_extract_data(char Res,char* return_data,char *return_id)
{
	char value = 0;
	/*返回网络数据*/
	if(NETRECV_FLAG == 1){
		if(NETRECV_DATA_LEN>0){//还没结束
			NETRECV_DATA_LEN--;
			value = 1;
			* return_data = Res;
		}
		else{//数据结束
			NETRECV_FLAG = 0;
			NETRECV_DATA_LEN = 0;
			NETRECV_START=0;
		}
	}
	
	/****接到的数据个数****/
	if(NETRECV_START==1){
		//if(NETRECV_COUNT>=0 && NETRECV_COUNT<=5){
		if(NETRECV_COUNT<=5){
			NETRECV_COUNT++;
			if(Res=='\n'){
				NETRECV_START=0;
				NETRECV_COUNT = 0;
				NETRECV_FLAG = 1;
			}
			else{
				if(Res>='0' && Res<='9'){
					NETRECV_DATA_LEN = NETRECV_DATA_LEN * 10;
					NETRECV_DATA_LEN = NETRECV_DATA_LEN + (Res - 0x30);
				}
			}
		}
		else{
			NETRECV_COUNT=0;
		}
	}
	
	/*检测数据开头, 非SSL*/
	if(Res=='+'	&& NETRECV_CNT==0)NETRECV_CNT++;
	else if(Res=='Q'	&& NETRECV_CNT==1)NETRECV_CNT++;
	else if(Res=='I'	&& NETRECV_CNT==2)NETRECV_CNT++;
	else if(Res=='U'	&& NETRECV_CNT==3)NETRECV_CNT++;
	else if(Res=='R'	&& NETRECV_CNT==4)NETRECV_CNT++;
	else if(Res=='C'	&& NETRECV_CNT==5)NETRECV_CNT++;
	else if(Res==':'	&& NETRECV_CNT==6)NETRECV_CNT++;
	else if(Res==' '	&& NETRECV_CNT==7)NETRECV_CNT++;
	else if(Res=='"'	&& NETRECV_CNT==8)NETRECV_CNT++;
	else if(Res=='r'	&& NETRECV_CNT==9)NETRECV_CNT++;
	else if(Res=='e'	&& NETRECV_CNT==10)NETRECV_CNT++;
	else if(Res=='c'	&& NETRECV_CNT==11)NETRECV_CNT++;
	else if(Res=='v'	&& NETRECV_CNT==12)NETRECV_CNT++;
	else if(Res=='"'	&& NETRECV_CNT==13)NETRECV_CNT++;
	else if(Res==','	&& NETRECV_CNT==14)NETRECV_CNT++;
	else if(Res>='0'	&& Res<='9' && NETRECV_CNT==15){NETRECV_CNT++;NETRECV_ID=Res;if(return_id!=NULL)*return_id=NETRECV_ID;}
	else if(Res==','	&& NETRECV_CNT==16){NETRECV_CNT=0; NETRECV_START=1; NETRECV_COUNT=0; NETRECV_DATA_LEN=0;}
	else{
		if(Res=='+'	&&  NETRECV_CNT==1) NETRECV_CNT=1;
		else NETRECV_CNT=0;
	}
	
	
	/*检测数据开头 SSL*/
	if(Res=='+'	&& NETRECV_CNT2==0)NETRECV_CNT2++;
	else if(Res=='Q'	&& NETRECV_CNT2==1)NETRECV_CNT2++;
	else if(Res=='S'	&& NETRECV_CNT2==2)NETRECV_CNT2++;
	else if(Res=='S'	&& NETRECV_CNT2==3)NETRECV_CNT2++;
	else if(Res=='L'	&& NETRECV_CNT2==4)NETRECV_CNT2++;
	else if(Res=='U'	&& NETRECV_CNT2==5)NETRECV_CNT2++;
	else if(Res=='R'	&& NETRECV_CNT2==6)NETRECV_CNT2++;
	else if(Res=='C'	&& NETRECV_CNT2==7)NETRECV_CNT2++;
	else if(Res==':'	&& NETRECV_CNT2==8)NETRECV_CNT2++;
	else if(Res==' '	&& NETRECV_CNT2==9)NETRECV_CNT2++;
	else if(Res=='"'	&& NETRECV_CNT2==10)NETRECV_CNT2++;
	else if(Res=='r'	&& NETRECV_CNT2==11)NETRECV_CNT2++;
	else if(Res=='e'	&& NETRECV_CNT2==12)NETRECV_CNT2++;
	else if(Res=='c'	&& NETRECV_CNT2==13)NETRECV_CNT2++;
	else if(Res=='v'	&& NETRECV_CNT2==14)NETRECV_CNT2++;
	else if(Res=='"'	&& NETRECV_CNT2==15)NETRECV_CNT2++;
	else if(Res==','	&& NETRECV_CNT2==16)NETRECV_CNT2++;
	else if(Res>='0'	&& Res<='9' && NETRECV_CNT2==17){NETRECV_CNT2++;NETRECV_ID=Res;if(return_id!=NULL)*return_id=NETRECV_ID;}
	else if(Res==','	&& NETRECV_CNT2==18){NETRECV_CNT2=0; NETRECV_START=1; NETRECV_COUNT=0; NETRECV_DATA_LEN=0;}
	else{
		if(Res=='+'	&&  NETRECV_CNT2==1) NETRECV_CNT2=1;
		else NETRECV_CNT2=0;
	}
	
	return value;
}

/*检测模组返回 SEND OK*/
char SEND_OK_CNT=0;
//检测到返回1
char network_module_send_ok(char Res)
{
	char value=0;
	if(Res=='S'	&& SEND_OK_CNT==0)SEND_OK_CNT++;
	else if(Res=='E'	&& SEND_OK_CNT==1)SEND_OK_CNT++;
	else if(Res=='N'	&& SEND_OK_CNT==2)SEND_OK_CNT++;
	else if(Res=='D'	&& SEND_OK_CNT==3)SEND_OK_CNT++;
	else if(Res==' '	&& SEND_OK_CNT==4)SEND_OK_CNT++;
	else if(Res=='O'	&& SEND_OK_CNT==5)SEND_OK_CNT++;
	else if(Res=='K'	&& SEND_OK_CNT==6)SEND_OK_CNT++;
	else if(Res=='\r'	&& SEND_OK_CNT==7)SEND_OK_CNT++;
	else if(Res=='\n'	&& SEND_OK_CNT==8){SEND_OK_CNT=0; value=1;}
	else{
		if(Res=='S'	&&  SEND_OK_CNT==1) SEND_OK_CNT=1;
		else SEND_OK_CNT=0;
	}
	return value;
}


