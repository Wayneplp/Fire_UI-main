#include "swgMot5160.h"

typedef   signed short     int int16_t;
typedef   signed           int int32_t;
//typedef   signed       __INT64 int64_t;

/* exact-width unsigned integer types */
typedef unsigned          char uint8_t;
typedef unsigned short     int uint16_t;
typedef unsigned           int uint32_t;
//typedef unsigned       __INT64 uint64_t;



void uartWriteDatagram(uint8_t SLAVEADDR, uint8_t registerAddress, unsigned long datagram);
void uartRead (uint8_t SALVEADDR, uint8_t registerAddress);
void UartMotorInit(uint8_t SLAVEADDR);
unsigned char NextCRCSingle (unsigned char Crc, unsigned char Data, unsigned char Gen, unsigned char Bit);
unsigned char NextCRC (unsigned char Crc, unsigned char Data, unsigned char Gen);

void Emm_Vel_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc);
void Emm_Pos_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc, unsigned long pos, uint8_t posflag, uint8_t syn);
void Emm_Stop(uint8_t addr, uint8_t syn);
void Emm_Set_Zero(uint8_t addr);
void Emm_Read_States(uint8_t addr);
void Emm_Config(uint8_t addr);

u8 Emm_Event_Finish(uint8_t SLAVEADDR);

extern unsigned char Sendbuf [8];
extern unsigned char Receivebuf [16];
extern unsigned char EmmSendbuf [33];
extern unsigned char EmmReceivebuf [16];


#define CRC8_GEN 0x07

unsigned char Sendbuf [8];
unsigned char Receivebuf [16];
unsigned char EmmSendbuf [33];
unsigned char EmmReceivebuf [16];




void usart3_SendCmd(__IO uint8_t *cmd, uint8_t len)
{
	__IO uint8_t i = 0;
	for(i=0; i < len; i++) { ptb3(cmd[i]); }
}

void usart4_SendCmd(__IO uint8_t *cmd, uint8_t len)
{
	__IO uint8_t i = 0;
	for(i=0; i < len; i++) { ptb4(cmd[i]); }
}

//uartWriteDatagram (0x00, 0xAD, 0xFFFCE000);
void uartWriteDatagram(uint8_t SLAVEADDR, uint8_t registerAddress, unsigned long datagram) { //步进电机发送指仿

	uint8_t CRC1 = 0;
	uint8_t temp1;
	
	CRC1 = NextCRC (CRC1, 0x05, CRC8_GEN);
	CRC1 = NextCRC (CRC1, SLAVEADDR, CRC8_GEN);
	CRC1 = NextCRC (CRC1, registerAddress | 0x80, CRC8_GEN);
	CRC1 = NextCRC (CRC1, (datagram >> 24) & 0xff, CRC8_GEN);
	CRC1 = NextCRC (CRC1, (datagram >> 16) & 0xff, CRC8_GEN);
	CRC1 = NextCRC (CRC1, (datagram >> 8) & 0xff, CRC8_GEN);
	CRC1 = NextCRC (CRC1, datagram & 0xff, CRC8_GEN);
	swgPrt("CRC is : %02X ", CRC1);
	swgPrt("\n");
	
	Sendbuf [0] = 0x05;
	Sendbuf [1] = SLAVEADDR;
	Sendbuf [2] = registerAddress | 0x80;
	Sendbuf [3] = (datagram >> 24) & 0xff;
	Sendbuf [4] = (datagram >> 16) & 0xff;
	Sendbuf [5] = (datagram >> 8) & 0xff;
	Sendbuf [6] = datagram & 0xff;
	Sendbuf [7] = CRC1;
	
	swgPrt("send: ");
	for(temp1 = 0; temp1 < 8; temp1++){
		swgPrt("%02X", Sendbuf[temp1]);
	}
	swgPrt("\n");
	
	#if 1
	ptb3(0x05);
	ptb3(Sendbuf[1]);
	ptb3(Sendbuf[2]);
	ptb3(Sendbuf[3]);
	ptb3(Sendbuf[4]);
	ptb3(Sendbuf[5]);
	ptb3(Sendbuf[6]);
	ptb3(Sendbuf[7]);
	
	#else

	USART_DMACmd(USART3,USART_DMAReq_Rx,DISABLE);	
	USART_DMACmd(USART3,USART_DMAReq_Tx,ENABLE); //使能串口3的DMA发逿     
	DMA_Cmd(DMA1_Stream0, ENABLE);//开始一次DMA传输＿  
	#endif
	
	swgDelay1ms(100);

}

void uartRead(uint8_t SALVEADDR, uint8_t registerAddress) { // 步进电机读取状态指仿

	uint8_t CRC1=0;
	uint8_t temp1;
	unsigned long dataBytes;

	CRC1= NextCRC (CRC1, 0x05, CRC8_GEN);
	CRC1= NextCRC (CRC1, SALVEADDR, CRC8_GEN);
	CRC1= NextCRC (CRC1, registerAddress, CRC8_GEN);
	
	for(temp1 = 0; temp1 < 8; temp1++)
	{
		Sendbuf[temp1] = 0;
	}
	
	Sendbuf[0]=0x05;
	Sendbuf[1]=SALVEADDR;
	Sendbuf[2]=registerAddress;
	Sendbuf[3]=CRC1;
	
//  	swgPrt("send: ");
//	for(temp1 = 0; temp1 < 4; temp1++){
//		swgPrt("%02X", Sendbuf[temp1]);
//	}
//	swgPrt("\n");
	
	
	#if 1
	usart3_SendCmd(Sendbuf, 4);
	#else
	DMA1_Channel2->CNDTR = 4;
	USART_DMACmd(USART3,USART_DMAReq_Tx,ENABLE); //使能串口3的DMA发逿     
	MYDMA_Enable(DMA1_Channel2, 4);//开始一次DMA传输＿
	swgDelay1ms(1);
//	DMA_Cmd(DMA1_Channel2, DISABLE);
	#endif

	//swgPrt("Received: 0x");
//	for(temp1 = 0; temp1 < 12; temp1++)
//	{
//		swgPrt("%02X", Receivebuf[temp1]);
//		
//	}
//	swgPrt("\n");

}

unsigned char NextCRCSingle (unsigned char Crc, unsigned char Data, unsigned char Gen, unsigned char Bit) 
{
    unsigned char Compare;

    Compare = Data <<(7 - Bit);
    Compare &=0x80;

    if ((Crc & 0x80)^ (Compare))
    return (Crc << 1)^ Gen;
    else
    return (Crc << 1);
}

unsigned char NextCRC (unsigned char Crc, unsigned char Data, unsigned char Gen)
{
    unsigned char Temp;
    int i;

    Temp=Crc;
    for(i=0; i <=7; i++)
    {
        Temp=NextCRCSingle (Temp, Data, Gen, i);
    }

    return Temp;
}


void swgInitUart3X(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

//    GPIO_StructInit(&GPIO_InitStructure);
//	//USART3的Tx---GPIO----PB.10----开漏输出
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为输出模式
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
//	GPIO_InitStructure.GPIO_OType=GPIO_OType_OD;					//配置开漏输出
//	
//	//USART3的Rx---GPIO----PB.11----上拉输入
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;				//设置为输入模式
//	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;
//    GPIO_Init(GPIOB,&GPIO_InitStructure);
	  GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
		GPIO_InitStructure.GPIO_OType=GPIO_OType_OD;					//配置推挽输出
		GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOB,&GPIO_InitStructure);
	
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource11,GPIO_AF_USART3);
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource10,GPIO_AF_USART3);    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate = 115200;				//设置波特率
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(USART3,&USART_InitStructure);
    //USART_ITConfig(USART3,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(USART3,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭
	
	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(USART3, USART_IT_RXNE); 		//难道上来就进了中断?
	USART_ClearITPendingBit(USART3, USART_IT_TXE);			//难道上来就进了中断?
	USART_ClearITPendingBit(USART3, USART_IT_TC);			//难道上来就进了中断? 不要清TC
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);	   //接收中断使能
	
	//使能串口
	USART_Cmd(USART3, ENABLE);								//使能串口1 
	
	#if 0
	while(1){
		ptn3("0123456789ABCDEF\n");
		ptb3(0x55);
		LAMP_TOG;
		swgDelay1ms(100);
	}
	#endif
}

void UartMotorInit(uint8_t SLAVEADDR){ // 步进电机初始匿

	swgInitUart3X();


//	uartWriteDatagram(SLAVEADDR, 0xEC, 0x000100C5);
	uartWriteDatagram(SLAVEADDR, 0xEC, 0x0001C5D3);
	uartWriteDatagram(SLAVEADDR, 0x90, 0x00010902);
	uartWriteDatagram(SLAVEADDR, 0xA0, 0x00000000);
	uartWriteDatagram(SLAVEADDR, 0x91, 0x0000000A);
	uartWriteDatagram(SLAVEADDR, 0x93, 0x000001F4);
	uartWriteDatagram(SLAVEADDR, 0xA3, 0x0000D3E8);
	uartWriteDatagram(SLAVEADDR, 0xA4, 0x000003E8);
	uartWriteDatagram(SLAVEADDR, 0xA5, 0x0000C5D3);
	uartWriteDatagram(SLAVEADDR, 0xA6, 0x000001F4);
	uartWriteDatagram(SLAVEADDR, 0xA7, 0x0003C5D3);
	uartWriteDatagram(SLAVEADDR, 0xA8, 0x000002BC);
	uartWriteDatagram(SLAVEADDR, 0xAA, 0x00000578);
	uartWriteDatagram(SLAVEADDR, 0xAB, 0x000003E8);
	uartWriteDatagram(SLAVEADDR, 0x80, 0x00000004);
	uartWriteDatagram(SLAVEADDR, 0xAD, 0x00005800);
	//uartWriteDatagram(SLAVEADDR, 0xAD, 0x00000000);
	
	#if 0
	uartWriteDatagram(SLAVEADDR, 0xB4, 0x0000004F);
	//uartWriteDatagram(SLAVEADDR, 0xB4, 0x00000045);	// 0:stop_l_enable 5:latch_l_active
	uartWriteDatagram(SLAVEADDR, 0xB5, 0x00000080);	// 7:event_pos_reached 
	#endif
}

//Emm_Pos_Control(0x01, 0x01, 0x0005, 0x01, 0x00000320, 0x00, 0x00);

#if 0
void Emm_Pos_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc, unsigned long pos, uint8_t posflag, uint8_t syn) // 张大头电机位置控刿
{
  //uint8_t cmd[16] = {0};
	uint8_t CRC1 = 0;
	
	CRC1 = NextCRC (CRC1, addr, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0xFD, CRC8_GEN);
	CRC1 = NextCRC (CRC1, dir, CRC8_GEN);
	CRC1 = NextCRC (CRC1, (uint8_t)(vel >> 8), CRC8_GEN);
	CRC1 = NextCRC (CRC1, (uint8_t)(vel >> 0), CRC8_GEN);
	CRC1 = NextCRC (CRC1, acc, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x00, CRC8_GEN);

	//swgPrt("to send %d\n",Emm_Speed);
    // 装载命令
    EmmSendbuf[0] =  addr;                       // 地址
    EmmSendbuf[1] =  0xFD;                       // 功能砿
    EmmSendbuf[2] =  dir;                        // 方向
    EmmSendbuf[3] =  (vel >> 8) & 0xff;         // 加速度(RPMs)髿位字芿
    EmmSendbuf[4] =  vel & 0xff;                // 加速度(RPMs)使位字芿
    EmmSendbuf[5] =  acc;         // 减速度(RPMs)髿位字芿
    EmmSendbuf[6] = (pos >> 24) & 0xff;          // 位置
		EmmSendbuf[7] = (pos >> 16) & 0xff;
		EmmSendbuf[8] = (pos >> 8) & 0xff;
		EmmSendbuf[9] = pos & 0xff;
		EmmSendbuf[10] = posflag;                    // 位置标志（相寿0，绝寿1＿
		EmmSendbuf[11] = syn;                        // 同步标志
    EmmSendbuf[12] =  0x6B;                       // 校验字节
  
    // 发送命仿
    usart4_SendCmd(EmmSendbuf, 13);
		
		

    //swgPrt("send ok\n");
}
#endif

void Emm_Vel_Control(uint8_t addr, uint8_t dir, uint16_t vel, uint8_t acc) // 张大头速度控制
{
	uint8_t CRC1 = 0;
	
	CRC1 = NextCRC (CRC1, addr, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0xF6, CRC8_GEN);
	CRC1 = NextCRC (CRC1, dir, CRC8_GEN);
	CRC1 = NextCRC (CRC1, (uint8_t)(vel >> 8), CRC8_GEN);
	CRC1 = NextCRC (CRC1, (uint8_t)(vel >> 0), CRC8_GEN);
	CRC1 = NextCRC (CRC1, acc, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x00, CRC8_GEN);

	//swgPrt("to send %d\n",Emm_Speed);
    // 装载命令
    EmmSendbuf[0] =  addr;                       // 地址
    EmmSendbuf[1] =  0xF6;                       // 功能砿
    EmmSendbuf[2] =  dir;                        // 方向
    EmmSendbuf[3] =  (uint8_t)(vel >> 8);        // 速度(RPM)髿位字芿
    EmmSendbuf[4] =  (uint8_t)(vel >> 0);        // 速度(RPM)使位字芿
    EmmSendbuf[5] =  acc;                        // 加速度，注意：0是直接启势
    EmmSendbuf[6] =  false;                      // 多机同步运动标志
    EmmSendbuf[7] =  0x6B;                       // 校验字节
  
    // 发送命仿
    usart4_SendCmd(EmmSendbuf, 8);
    //swgPrt("send ok\n");
}

void Emm_Stop(uint8_t addr, uint8_t syn){ // 张大头急停
	uint8_t CRC1 = 0;
	
	CRC1 = NextCRC (CRC1, addr, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0xFE, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x98, CRC8_GEN);
	CRC1 = NextCRC (CRC1, syn, CRC8_GEN);
	
	//swgPrt("to send %d\n",Emm_Speed);
    // 装载命令
    EmmSendbuf[0] =  addr;                       // 地址
    EmmSendbuf[1] =  0xFE;                       // 功能砿
    EmmSendbuf[2] =  0x98;                       // 功能砿
    EmmSendbuf[3] =  syn;        				  // 同步状怿
    EmmSendbuf[4] =  0x6B;                       // 校验字节
  
    // 发送命仿
    usart4_SendCmd(EmmSendbuf, 5);
    //swgPrt("send ok\n");
}

void Emm_Set_Zero(uint8_t addr){ // 张大头设置当前为零点
	uint8_t cmd[16] = {0};
	uint8_t CRC1 = 0;
	
	CRC1 = NextCRC (CRC1, addr, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x93, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x88, CRC8_GEN);
	CRC1 = NextCRC (CRC1, 0x01, CRC8_GEN);
	
	//swgPrt("to send %d\n",Emm_Speed);
    // 装载命令
    cmd[0] =  addr;                       // 地址
    cmd[1] =  0x93;                       // 功能砿
    cmd[2] =  0x88;                       // 功能砿
    cmd[3] =  0x01;        				  // 是否储存
    cmd[4] =  0x6B;                       // 校验字节
  
    // 发送命仿
    usart4_SendCmd(cmd, 5);
    //swgPrt("send ok\n");
}

void Emm_Read_States(uint8_t addr){ // 张大头读取状怿
	uint8_t dataBytes;
	uint8_t i;
	
	// 装载命令
    EmmSendbuf[0] =  addr;                       // 地址
    EmmSendbuf[1] =  0x3A;                       // 功能砿
    EmmSendbuf[2] =  0x6B;                       // 校验字节
  
    // 发送命仿
    usart4_SendCmd(EmmSendbuf, 3);
	
	  dataBytes = EmmReceivebuf[2]&0x02; // bit 15...8
	  swgPrt("%02X", dataBytes);
//	for(i = 0; i < 12; i++)
//	{
//		swgPrt("%02X", EmmReceivebuf[i]);
//		
//	}

}

void Motor_Event_Finish(uint8_t SLAVEADDR){ // 步进电机到位标志
	u8 flag = 0;
	swgClrFlag(F_T5160Arr1);
	
	uartRead(SLAVEADDR, 0x35);
//	swgDelay1ms(100);
//	uartRead(SLAVEADDR, 0x35);
	flag = Receivebuf[2]&0x02;
	if(flag != 0){
		swgSetFlag(F_T5160Arr1);
	}
//	swgPrt("%02X", flag);
//	for(flag = 0; flag < 12; flag++)
//	{
//		swgPrt("%02X", Receivebuf[flag]);
//		
//	}
//	swgPrt("\n");

}

u8 Emm_Event_Finish(uint8_t SLAVEADDR){ // 张大头到位标忿
	u8 flag = 0;
	Emm_Read_States(SLAVEADDR);
//	swgDelay1ms(100);
//	uartRead(SLAVEADDR, 0x35);
	flag = EmmReceivebuf[2]&0x02;
	if(flag != 0){
		return 1;
	}
//	swgPrt("%02X", flag);
//	for(flag = 0; flag < 12; flag++)
//	{
//		swgPrt("%02X", Receivebuf[flag]);
//		
//	}
//	swgPrt("\n");
	return 0;
}
u8 slave = 0x01;
#if 0
void Dispens_Motor_task(void) // 串行流程
{
	static u8 Task_step=1, Task_Mode=Task_work, Event_Mode;
	static u16 tenmsec;
	u8 flag;
  //swgPrt("slave = %02X", slave);
	if(Task_Mode){
		//xdPrt("Task_work\r\n");
		switch (Task_step)
		{
			case 0:
				break;

//			case 6:
//				swgPrt("%d", 1);

//				Event_Mode = Event_EmmFinish;
//				Task_Mode = Task_event;
//				break;

			case 1:
				swgPrt("%d", 2);
				uartWriteDatagram (0x01, 0xAD, 0xFFFFFF00);
			  slave = 0x01;
			  Event_Mode = Event_MotorFinish;
//			  Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//				Event_Mode = Event_EmmFinish;
				Task_Mode = Task_event;
				break;
			
			case 2:
//			Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//			slave = 0x04;
			Emm_Pos_Control(0x01, 0x00, 0x0005, 0x01, 0x00000320, 0x00, 0x00);
			slave = 0x01;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 3:
				swgPrt("%d", 3);
				uartWriteDatagram (0x01, 0xAD, 0xFFF9C000);
			  slave = 0x01;
			  Event_Mode = Event_MotorFinish;
//			  Emm_Pos_Control(0x04, 0x01, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//				Event_Mode = Event_EmmFinish;
				Task_Mode = Task_event;
				break;
			
			case 4:
//			Emm_Pos_Control(0x04, 0x01, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//			slave = 0x04;
			Emm_Pos_Control(0x01, 0x01, 0x0005, 0x01, 0x00000320, 0x00, 0x00);
			slave = 0x01;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 5:
				swgPrt("%d", 2);
				uartWriteDatagram (0x01, 0xAD, 0x00000000);
			  slave = 0x01;
			  Event_Mode = Event_MotorFinish;
//			  Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//				Event_Mode = Event_EmmFinish;
				Task_Mode = Task_event;
				break;
			
			case 6:
				uartWriteDatagram (0x00, 0xAD, 0xFFFDA800);
			  slave = 0x00;
			  Event_Mode = Event_MotorFinish;
//			  Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x000003A0, 0x00, 0x00);
//				Event_Mode = Event_EmmFinish;
				Task_Mode = Task_event;
				break;
			
			case 7:
			Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x00000BA0, 0x00, 0x00);
			slave = 0x04;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 8:
			Emm_Pos_Control(0x03, 0x01, 0x0170, 0x01, 0x00008CA0, 0x00, 0x00);
			slave = 0x03;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 9:
			Emm_Pos_Control(0x03, 0x00, 0x0170, 0x01, 0x00008CA0, 0x00, 0x00);
			slave = 0x03;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 10:
			Emm_Pos_Control(0x04, 0x01, 0x0050, 0x01, 0x00000BA0, 0x00, 0x00);
			slave = 0x04;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 11:
			Emm_Pos_Control(0x02, 0x01, 0x0050, 0x01, 0x00001650, 0x00, 0x00);
			slave = 0x02;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 12:
			Emm_Pos_Control(0x04, 0x00, 0x0050, 0x01, 0x000005A0, 0x00, 0x00);
			slave = 0x04;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 13:
			Emm_Pos_Control(0x03, 0x01, 0x0170, 0x01, 0x00008CA0, 0x00, 0x00);
			slave = 0x03;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 14:
			Emm_Pos_Control(0x03, 0x00, 0x0170, 0x01, 0x00008CA0, 0x00, 0x00);
			slave = 0x03;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 15:
			Emm_Pos_Control(0x04, 0x01, 0x0050, 0x01, 0x000005A0, 0x00, 0x00);
			slave = 0x04;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 16:
			Emm_Pos_Control(0x02, 0x00, 0x0050, 0x01, 0x00001650, 0x00, 0x00);
			slave = 0x02;
			Event_Mode = Event_EmmFinish;
			Task_Mode = Task_event;
			break;
			
			case 17:
			uartWriteDatagram (0x00, 0xAD, 0xFFF8F800);
			slave = 0x00;
			Event_Mode = Event_MotorFinish;
			Task_Mode = Task_event;
			break;
			
			case 18:
			uartWriteDatagram (0x00, 0xAD, 0x00000000);
			slave = 0x00;
			Event_Mode = Event_MotorFinish;
			Task_Mode = Task_event;
			break;
			
			case 19:
			Task_step = 0;
			break;

			default:
				//Task_step = 0;
			break;
		}
	}
	else{
		//xdPrt("Task_Event\r\n");
		switch(Event_Mode)
		{
			case Event_None:
				Task_Mode = Task_work;
				Task_step++;
				break;
			case Event_MotorFinish:
			  
			  swgPrt("temp = %d", temp);
			  flag = Motor_Event_Finish(slave);
			  
			  swgPrt("flag = %d", flag);
				if(flag==1&&temp==0){
					Task_Mode = Task_work;
					Task_step++;
					//Motor_status = 0;
					//all_motor_state[2] = Motor_status&0x0f;
				}
				temp = flag;
				break;
			case Event_EmmFinish:
				swgPrt("temp = %d", temp);
				flag = Emm_Event_Finish(slave);
			  swgPrt("flag = %d", flag);
				if(flag==1&&temp==0){
					Task_Mode = Task_work;
					Task_step++;
					//Motor_status = 0;
					//all_motor_state[2] = Motor_status&0x0f;
				}
				temp = flag;
				break;
			case Event_Wait:
				//flag = Motor_Event_wait(tenmsec);
				if(flag){
					Task_Mode = Task_work;
					Task_step++;
				}				
				break;
			default:
				break;
		}
	}
}
#endif

void UartMotorZeroInit(uint8_t SLAVEADDR)
{
	
	uartWriteDatagram(SLAVEADDR, 0xAD, 0xFFF000C5);
	uartWriteDatagram(SLAVEADDR, 0xA1, 0x00000000);
	
	#if 0
	uartWriteDatagram(SLAVEADDR, 0xB4, 0x0000004F);
	//uartWriteDatagram(SLAVEADDR, 0xB4, 0x00000045);	// 0:stop_l_enable 5:latch_l_active
	uartWriteDatagram(SLAVEADDR, 0xB5, 0x00000080);	// 7:event_pos_reached 
	#endif
}

#if 1
void swgZero5160(uint8_t SLAVEADDR)
{
	uartWriteDatagram(SLAVEADDR, 0xAD, 0xFFF000C5);
	uartWriteDatagram(SLAVEADDR, 0xA1, 0x00000000);
}

void swgPos5160(uint8_t SLAVEADDR,INT32U pos)
{
	uartWriteDatagram(SLAVEADDR, 0xAD, pos);
}
#endif


