#include "swgBoard.h"

int error_display = 1;	//用于打开部分测试口显示日志
int log_display = 1;	//用于打开部分测试口显示日志

int log_display_u5 = 0;	//用于打开打印机打印显示日志
//各设备的功能性IO初始化，不做长时间延时用
void swgInitIO(void)	
{
#if 1
//配置为上拉输出模式时，在配置完应当手动配置为拉高

	
	GPIO_InitTypeDef GPIO_InitStructure;
	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	//DBGMCU->CR |= DBGMCU_CR_DBG_SW_DISABLE; 

	#if 0

	GPIOA->ODR |= 0xffff;
	GPIOB->ODR |= 0xffff;
	GPIOC->ODR |= 0xffff;
	#endif

	#if 1
	//GPIOA 4,5,6,7配置为推挽输出
	GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_7+	GPIO_Pin_6+GPIO_Pin_5+GPIO_Pin_4; 
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_Init(GPIOA, &GPIO_InitStructure);	

	GPIO_SetBits(GPIOA,GPIO_Pin_6); 
	GPIO_SetBits(GPIOA,GPIO_Pin_7); 
	GPIO_SetBits(GPIOA,GPIO_Pin_5); 
	GPIO_SetBits(GPIOA,GPIO_Pin_4); 


  
	GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_8 + GPIO_Pin_15 ; 
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	
	//GPIOB
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_0+GPIO_Pin_1+GPIO_Pin_8;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_Init(GPIOB, &GPIO_InitStructure);	
		
	GPIO_SetBits(GPIOB,GPIO_Pin_1); 
	GPIO_SetBits(GPIOB,GPIO_Pin_0); 
	GPIO_ResetBits(GPIOB,GPIO_Pin_8); 

	//GPIOB input
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_14+GPIO_Pin_15;  //hv av
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP; 
	GPIO_Init(GPIOB, &GPIO_InitStructure);	
	
	//GPIOC  PC13-15最高2MHz
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_13+GPIO_Pin_14+GPIO_Pin_15;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP; 
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_ResetBits(GPIOC,GPIO_Pin_13); 
	GPIO_ResetBits(GPIOC,GPIO_Pin_14); 
	GPIO_ResetBits(GPIOC,GPIO_Pin_15); 

	
//	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_1+GPIO_Pin_4+GPIO_Pin_5;  
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_0+GPIO_Pin_1+GPIO_Pin_4+GPIO_Pin_5;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP; 
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_SetBits(GPIOC,GPIO_Pin_0); 
	GPIO_SetBits(GPIOC,GPIO_Pin_1); 
	GPIO_SetBits(GPIOC,GPIO_Pin_4); 
	GPIO_SetBits(GPIOC,GPIO_Pin_5); 

	//GPIOC INPUT
	GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_8+GPIO_Pin_9+GPIO_Pin_10+GPIO_Pin_11;
	// GPIO_InitStructure.GPIO_Pin   =	GPIO_Pin_8+GPIO_Pin_9+GPIO_Pin_10+GPIO_Pin_11+GPIO_Pin_2+GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP; 
	GPIO_Init(GPIOC, &GPIO_InitStructure);	

	#if 0
	//GPIOH
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_0;  
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP; 
	GPIO_Init(GPIOH, &GPIO_InitStructure);
	GPIO_SetBits(GPIOH,GPIO_Pin_0); 
	#endif
	
	#endif
	#if 0
	while(1){
			relay_control(0x0);
			swgPrt("0x00");
			swgDelay1s(2);
			LAMP_TOG;
			relay_control(0xFFFF);
		swgPrt("0xFFFF");
			swgDelay1s(2);
		
	}
	
	
	#endif
	
	#if 0
	
	while(1){
		swgDelay1ms(100);
		relay_control(0x0);
		swgDelay1ms(100);
		relay_control(0xFFF);
		LAMP_TOG;
	}
	#endif
	
#endif	
}
//##############################################################################
//初始化中断向量
//##############################################################################
void swgInitInt(void)
{
	#if 1
	NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x20000); 		//自然启动	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);		//将优先级组配置为1位优先级和3位子优先级
	#endif
}
//##############################################################################


void swgInitIO(void);
void utInitUart(void);

//系统指示灯、prt外的板子初始化
//char str[100];
//INT8U dat;


//uint8_t ID_Onlinelist[MAX_ID_NUM]={0};
uint8_t ID_Onlinelist[Extern_ID_num]={0};//目前接了2,5,6号
uint8_t ID_Onlinelist_ziban[ziban_ID_num + 1]={0};//

void update_Onlinelist(){
	for(int i=0;i<Extern_ID_num;i++){
		if(all_sensor_params[i].alive){
			ID_Onlinelist[i]=1;
			}
		}
    for (int i = 1; i <= ziban_ID_num; ++i) {
        ID_Onlinelist_ziban[i] = i <= all_default_config.ziban_default_num &&
                                  can_ziban_data[i].alive != 0;
    }
}

void module_4G_init(void){
    // 发送AT指令初始化4G模块
	swgPrt("4G初始化...\n");
    UART6_DMA_Send((uint8_t*)"AT\r\n", strlen("AT\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"ATE0\r\n", strlen("ATE0\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"AT+CPIN?\r\n", strlen("AT+CPIN?\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"AT+CREG?\r\n", strlen("AT+CREG?\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"AT+CGREG?\r\n", strlen("AT+CGREG?\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"AT+QIDEACT=1\r\n", strlen("AT+QIDEACT=1\r\n"));
    swgDelay1ms(200);	
    
    UART6_DMA_Send((uint8_t*)"AT+QIACT=1\r\n", strlen("AT+QIACT=1\r\n"));
    swgDelay1ms(200);
    
    UART6_DMA_Send((uint8_t*)"AT+QIOPEN=?\r\n", strlen("AT+QIOPEN=?\r\n"));
    swgDelay1ms(200);
    
		sprintf(connect_4G_cmd,"AT+QIOPEN=1,0,\"TCP\",\"%s\",%d,0,1\r\n",all_BL_default_config.data_communicate_addr,all_BL_default_config.data_communicate_port);
// Local network example omitted.
// Local network example omitted.
    UART6_DMA_Send((uint8_t*)connect_4G_cmd, 
                   strlen(connect_4G_cmd));
		swgPrt("connect_4G_cmd:%s",connect_4G_cmd);
	swgDelay1ms(200);
	
	swgTimeQuery();
  	swgDelay1s(1);
		swgPrt("4Ginit end\n");
}

void InitStarting(void){//开机启动勾选模块
	screen_reset_task();		//迪文屏初始化
	LED_task_send(0xFFFF);
	swgPrt("开机初始化...\n");
	swgEnInt;  
	module_4G_init();
	swgPrt("检测在线模块...\n");
	int time=3;//倒计时3s
	while(time--){
		swgDelay1s(1);
		LAMP_TOG;
		}
	update_Onlinelist();
	swgPrt("\n检测完成\n");
	swgPrt("在线模块ID: \t外采传感器\t");
	for(int i=0;i<Extern_ID_num;i++){
		if(ID_Onlinelist[i]){
			swgPrt("%d\t",i);
			}
		}
	ptb1('\n');
	swgPrt("\t\t分区控制器\t\t");
	for(int i=1;i<=ziban_ID_num;i++){
		if(ID_Onlinelist_ziban[i]){
			swgPrt("%d\t",i);
//			can_ziban_data[i].input_tmp[0]=1;
//			can_ziban_data[i].input_tmp[1]=1;
//			can_ziban_data[i].input_tmp[2]=1;
//			can_ziban_data[i].relay_tmp[0]=1;
//			
//			can_ziban_data[i].relay_tmp[0]=1;
			}
		}
	ptb1('\n');
	LED_task_send(0x0);//熄灭所有灯
	
	Init_out_trig();	//任意绑定的初始化
	//初始化时间为上次关闭时间
}

void swgInitKey()
{}




void swgInitBoard()
{	

	//初始化主板ID
	Config_Init();
	Config_BL_Init();
	Init_Sys_Version_Info();//获取固件版本信息及经纬度
	swgPrt("download_addr%s\n",all_BL_default_config.firmware_update_addr);
	swgPrt("主板ID=%d\n",GetBoardId());
	swgPrt("IMSI:%llu\r\n",all_BL_default_config.imsi);
	swgPrt("设备经纬度位置:%f,%f\r\n",all_BL_default_config.lon,all_BL_default_config.lat);
	//swgInitUart();//在初始化打印中已完成
	swgInitUart2();
//	swgInitUart3();
	swgInitUart4();
	swgInitUart5();
	swgInitUart6();
	CAN1_Init();
	CAN2_Init();
//	swgInitPrtClk();//软串口只需要初始化时钟，具体收发在收发前在作配置
	//swgInitPrtIO_OUT();
	//swgInitKey();
	
	InitAllClk();		//IO及外设要用到的AHB1使能
	#if 1
	swgInitIO();		//给继电器输出的
	#endif
	ADC_DMA_Init();
	ADC_DMA_Init();
	swgDelay1ms(100);
}

