#include "can.h"
//#include "swgOsal.h"
#include <stdlib.h>
CAN_InitTypeDef 	   CAN_InitStructure;
CAN_FilterInitTypeDef  CAN_FilterInitStructure;
CanTxMsg TxMessage;



void CAN1_Init(void)
{
    /* Step 1: CAN GPIOs configuration **************************************************/
    GPIO_InitTypeDef       GPIO_InitStructure;

    /* Enable GPIO clock */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    /* Connect CAN pins to AF9 */
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource11, GPIO_AF_CAN1); // CAN1_RX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_CAN1); // CAN1_TX

    /* Configure CAN RX and TX pins */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11 | GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* Step 2: CAN configuration *********************************************************/
	
    /* Enable CAN clock */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);

    /* CAN register init */
    CAN_DeInit(CAN1);
	CAN_StructInit(&CAN_InitStructure);//把CAN_InitStruct中的每一个参数按缺省值填入

    /* CAN cell init */
    CAN_InitStructure.CAN_TTCM = DISABLE;		//时间触发通信模式
    CAN_InitStructure.CAN_ABOM = DISABLE;		//自动退出总线关闭状态
    CAN_InitStructure.CAN_AWUM = DISABLE;		//自动唤醒模式
    CAN_InitStructure.CAN_NART = ENABLE;		//自动重发
    CAN_InitStructure.CAN_RFLM = DISABLE;		//处理fifo是接收覆盖还是丢弃
    CAN_InitStructure.CAN_TXFP = DISABLE;		//发送fifo优先级
    CAN_InitStructure.CAN_Mode = CAN_Mode_Normal;
    CAN_InitStructure.CAN_SJW = CAN_SJW_1tq;
    CAN_InitStructure.CAN_BS1 = CAN_BS1_6tq;
    CAN_InitStructure.CAN_BS2 = CAN_BS2_8tq;
    //CAN_InitStructure.CAN_Prescaler = 4;  //  30MHz APB1 clock  波特率 500kbps    4
    //CAN_InitStructure.CAN_Prescaler = 8;	//  30MHz APB1 clock  波特率 250kbps      8
    //理论是30MHz但是没有晶振，实际是29.28MHz，所以重新配成了1 6 6 9，原本应该是1 6 8 8
    CAN_InitStructure.CAN_Prescaler = 8;	//  30MHz APB1 clock  波特率 250kbps      8  
	
    CAN_Init(CAN1, &CAN_InitStructure);
    /* Step 3: CAN filter init **********************************************************/


	#if 1
	uint32_t id_2=((uint32_t)0x18E9F4C8)<<3;		//0x18EFF4C8+ID为实际扩展帧ID
	uint32_t id_mask_2=((uint32_t)0x1FFFF000)<<3;
	//uint32_t id_mask_2=((uint32_t)0x1F000000)<<3;
	
	//配置用于接收预警和校时报文的过滤器
    /* CAN filter init */
	//过滤器
    CAN_FilterInitStructure.CAN_FilterNumber = 1;
    CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
    CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
		
		
    CAN_FilterInitStructure.CAN_FilterIdHigh = id_2>>16;
    CAN_FilterInitStructure.CAN_FilterIdLow = id_2&0xFFFF;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = id_mask_2>>16;
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = id_mask_2&0xFFFF;

    CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FIFO0;
    CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
    //CAN_FilterInit(CAN1, &CAN_FilterInitStructure);
    CAN_FilterInit(&CAN_FilterInitStructure);
	#endif
	/* Enable FIFO 0 message pending Interrupt */
	//
	//配置用于查询数据返回报文的过滤器

	#if 1
	uint32_t id_3=((uint32_t)0x1A0500F5)<<3;
	uint32_t id_mask_3=((uint32_t)0x1F00FFFF)<<3;
	//id_mask_2=0x0;
	/* CAN filter init */
	//过滤器
	CAN_FilterInitStructure.CAN_FilterNumber =2;
	CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
	CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
    CAN_FilterInitStructure.CAN_FilterIdHigh = id_3>>16;
    CAN_FilterInitStructure.CAN_FilterIdLow = id_3&0xFFFF;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = id_mask_3>>16;
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = id_mask_3&0xFFFF;
	CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FIFO0;
	CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
	//CAN_FilterInit(CAN1, &CAN_FilterInitStructure);
	CAN_FilterInit(&CAN_FilterInitStructure);
	//配置用于查询数据返回报文的过滤器

	//子板过滤器
	uint32_t id_4=((uint32_t)0x1E0500F5)<<3;
	uint32_t id_mask_4=((uint32_t)0x1F00FFFF)<<3;
	//id_mask_2=0x0;
	/* CAN filter init */
	//过滤器
	CAN_FilterInitStructure.CAN_FilterNumber =3;
	CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
	CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
    CAN_FilterInitStructure.CAN_FilterIdHigh = id_4>>16;
    CAN_FilterInitStructure.CAN_FilterIdLow = id_4&0xFFFF;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = id_mask_4>>16;
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = id_mask_4&0xFFFF;
	CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FIFO0;
	CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
	//CAN_FilterInit(CAN1, &CAN_FilterInitStructure);
	CAN_FilterInit(&CAN_FilterInitStructure);

	#endif
#if 1
// NVIC_Config
  NVIC_InitTypeDef  NVIC_InitStructure;
  NVIC_InitStructure.NVIC_IRQChannel = CAN1_RX0_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x0;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

    // 使能发送邮箱空中断
    CAN1->IER |= CAN_IER_TMEIE;  
#endif

	CAN_ITConfig(CAN1, CAN_IT_FMP0, ENABLE);	
#if 0
//修改ID号
uint8_t data[8]={0xa1,0x01,0x01,0x00,0x00,0x00,0x00,0x00};
		can_tx1_extend(0x1a64f500,data,8);//直接这么发没有应答有问题
		swgPrt("1\n");
		while(1){
			swgDelay1ms(500);
			LAMP_TOG;
		}
#endif

#if 0                                                                                                                                                                                                                                              
	uint8_t i=0;
	uint8_t data[8]={0,1,2,0,0,0,0,0};
	while(1)
		{
			i++;
			data[0]=i;
			can_tx1_extend(0x1e02f500,data,8);//直接这么发没有应答有问题
			swgPrt("%d\n",i);
			swgDelay1ms(500);
			LAMP_TOG;
		}
#endif 
}


void CAN2_Init(void)
{
    /* Step 1: CAN GPIOs configuration **************************************************/
    GPIO_InitTypeDef       GPIO_InitStructure;

    /* Enable GPIO clock */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    /* Connect CAN pins to AF9 */
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource12, GPIO_AF_CAN2); // CAN2_RX
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_CAN2); // CAN2_TX

    /* Configure CAN RX and TX pins */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* Step 2: CAN configuration *********************************************************/
	
    /* Enable CAN clock */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN2, ENABLE);

    /* CAN register init */
    CAN_DeInit(CAN2);
	CAN_StructInit(&CAN_InitStructure);//把CAN_InitStruct中的每一个参数按缺省值填入

    /* CAN cell init */
    CAN_InitStructure.CAN_TTCM = DISABLE;
    CAN_InitStructure.CAN_ABOM = DISABLE;
    CAN_InitStructure.CAN_AWUM = DISABLE;
    CAN_InitStructure.CAN_NART = ENABLE;		//can有自动重发机制，如果这里不禁止自动重发，如果总线上没有结点回复就会一直发送
    CAN_InitStructure.CAN_RFLM = DISABLE;
    CAN_InitStructure.CAN_TXFP = DISABLE;
    CAN_InitStructure.CAN_Mode = CAN_Mode_Normal;
    CAN_InitStructure.CAN_SJW = CAN_SJW_1tq;
    CAN_InitStructure.CAN_BS1 = CAN_BS1_6tq;
    CAN_InitStructure.CAN_BS2 = CAN_BS2_8tq;
    //CAN_InitStructure.CAN_Prescaler = 4;  //  30MHz APB1 clock  波特率 500kbps
    CAN_InitStructure.CAN_Prescaler = 8;  //  30MHz APB1 clock  波特率 250kbps
    CAN_Init(CAN2, &CAN_InitStructure);
    /* Step 3: CAN filter init **********************************************************/
    /* CAN filter init */
	#if 0
	//子板id设置为0x00**
	uint32_t id=0x00A1;//参考id
	//uint32_t id_mask=0x7F0;//严格匹配前两位
	uint32_t id_mask=0x0;//严格匹配前两位
	//过滤器
    CAN_FilterInitStructure.CAN_FilterNumber = 14;
    CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
    CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
    CAN_FilterInitStructure.CAN_FilterIdHigh = id<<5;
    CAN_FilterInitStructure.CAN_FilterIdLow = 0x0000;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = id_mask<<5;
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = 0x0000;
    CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FIFO0;
    CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
    //CAN_FilterInit(CAN2, &CAN_FilterInitStructure);
    CAN_FilterInit(&CAN_FilterInitStructure);
	#endif
    // 添加新的过滤器配置
		uint32_t MY_CANID=GetBoardId();
    uint32_t new_id = ((uint32_t)0x010000F5)<<3;      // 参考ID
		new_id=new_id|((uint32_t)MY_CANID<<19);
		
		
    //uint32_t new_mask = 0; 
//    uint32_t new_mask = ((uint32_t)0x00FFFFFF)<<3;    // 严格匹配后3字节
    uint32_t new_mask = ((uint32_t)0x0)<<3;    // 严格匹配后3字节
		swgPrt("new_id=%x\n",new_id>>3);

    CAN_FilterInitStructure.CAN_FilterNumber = 14;     // 使用新的过滤器编号
    CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
    CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
    CAN_FilterInitStructure.CAN_FilterIdHigh = new_id>>16;
    CAN_FilterInitStructure.CAN_FilterIdLow = new_id&0xFFFF;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = new_mask>>16;
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = new_mask&0xFFFF;
    CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FIFO0;
    CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
    CAN_FilterInit(&CAN_FilterInitStructure);

	/* Enable FIFO 0 message pending Interrupt */

	
	CAN2->IER |= CAN_IER_TMEIE;  // 启用CAN2的发送邮箱空闲中断

	NVIC_SetPriority(CAN2_TX_IRQn, 1);   // 设置CAN2发送中断优先级
	NVIC_EnableIRQ(CAN2_TX_IRQn);        // 启用CAN2发送中断

#if 1
// NVIC_Config
  NVIC_InitTypeDef  NVIC_InitStructure;
  NVIC_InitStructure.NVIC_IRQChannel = CAN2_RX0_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  
	CAN_ITConfig(CAN2, CAN_IT_FMP0, ENABLE);
#endif

	//初始化can2发送队列
	can_initQueue(&can2_queue);

#if 0
			swgEnInt;
	uint8_t i=0;
	uint8_t data[8]={0,1,2,0,0,0,0,0};
	while(1)
		{
			i++;
			data[0]=i;
			//can_tx2_extend(0x1e05f500,data,8);//直接这么发没有应答有问题
			sensor_data_send(i);
			swgPrt("can2_send:%d\n",i);
			can2_dequeue();
			swgDelay1s(1);
			LAMP_TOG;
		}


#endif 

}

void can_tx1_std(uint32_t Id, uint8_t* data, uint8_t len)
	{
		uint8_t i;
	
  	TxMessage.StdId=Id;	//标准标识符为0x00
  	TxMessage.ExtId=0; 	//扩展标识符0x0000
  	TxMessage.IDE=CAN_ID_STD;//使用标准标识符
  	TxMessage.RTR=CAN_RTR_DATA;//为数据帧
		
		// 设置数据长度（最大8字节）
		if (len > 8) {
			len = 8;  // 如果数据长度超过8字节，限制为8字节
		}
		TxMessage.DLC = len;  // 数据长度码（0到8）
	
		// 填充数据数组
		for (i = 0; i < len; i++) {
			TxMessage.Data[i] = data[i];  // 将数据填入发送消息的数据字段
		}
	    // 发送消息
    	CAN_Transmit(CAN1, &TxMessage);
	}

void can_tx2_std(uint32_t Id, uint8_t* data, uint8_t len)
	{
		uint8_t i;
	
  	TxMessage.StdId=Id;	//标准标识符为0x00
  	TxMessage.ExtId=0; 	//扩展标识符0x0000
  	TxMessage.IDE=CAN_ID_STD;//使用标准标识符
  	TxMessage.RTR=CAN_RTR_DATA;//为数据帧
		
		// 设置数据长度（最大8字节）
		if (len > 8) {
			len = 8;  // 如果数据长度超过8字节，限制为8字节
		}
		TxMessage.DLC = len;  // 数据长度码（0到8）
	
		// 填充数据数组
		for (i = 0; i < len; i++) {
			TxMessage.Data[i] = data[i];  // 将数据填入发送消息的数据字段
		}
	    // 发送消息
    	CAN_Transmit(CAN2, &TxMessage);
	}



void can_tx1_extend(uint32_t extId, uint8_t* data, uint8_t len)
	{
		uint32_t tsr = CAN1->TSR;
		uint32_t esr = CAN1->ESR;
		uint32_t msr = CAN1->MSR;
		static uint16_t can1_err_reset_time=0;
		if(esr>0x4F00000){//如果esr不为0，则说明有错误	
			if(error_display){
				swgPrt("can_tx1_extend esr=%x\n",esr);
			}
			can_err|=0x01;
			}
			else{
				can_err&=0xFE;
			}
		if(esr & CAN_ESR_BOFF) {
			if(error_display){	
				swgPrt("can1总线错误\n");
				swgPrt("can_tx1_extend tsr=%x\n",tsr);
				swgPrt("can_tx1_extend msr=%x\n",msr);
			}
			#if 1 //重启总线
			if((can1_err_reset_time+65535 -swg1ms)%65535 > 5000){
				can1_err_reset_time = swg1ms;
				CAN_DeInit(CAN1);
				CAN_Init(CAN1, &CAN_InitStructure);
				return;
			}
			if(CAN1->MSR & CAN_MSR_SLAK){
				swgPrt("can1重置后，总线正常\n");
			}
			else{
				swgPrt("can1重置后，总线异常\n");
				return;
			}
			#endif
			}
		uint8_t i;
		//如果can1忙，则重置can1
		TxMessage.ExtId = extId;   // 扩展帧标识符，范围 0x00000000 到 0x1FFFFFFF
		TxMessage.IDE = CAN_ID_EXT;  // 使用扩展帧（IDE = 1）
		TxMessage.RTR = CAN_RTR_DATA;  // 设置为数据帧（非远程帧）
		
		// 设置数据长度（最大8字节）
		if (len > 8) {
			len = 8;  // 如果数据长度超过8字节，限制为8字节
		}
		TxMessage.DLC = len;  // 数据长度码（0到8）
	
		// 填充数据数组
		for (i = 0; i < len; i++) {
			TxMessage.Data[i] = data[i];  // 将数据填入发送消息的数据字段
		}
	    // 发送消息
		//如果can1忙，则重置can1    // 检查发送是否成功启动
    	CAN_Transmit(CAN1, &TxMessage);
	}
/* 发送两个字节的数据*/
void can_tx1(uint8_t Data1,uint8_t Data2)
{   
  /* Transmit Structure preparation */
  TxMessage.StdId=0xA1;	//标准标识符为0x00
  TxMessage.ExtId=0; 	//扩展标识符0x0000
  TxMessage.IDE=CAN_ID_STD;//使用标准标识符
  TxMessage.RTR=CAN_RTR_DATA;//为数据帧
  TxMessage.DLC=4;	//	消息的数据长度为2个字节
  
  TxMessage.Data[0]=Data1; //第一个字节数据
  TxMessage.Data[1]=Data2; //第二个字节数据 
  TxMessage.Data[2]=0x13;
  TxMessage.Data[3]=0x10;
  CAN_Transmit(CAN1,&TxMessage); //发送数据
}


void can_tx2_extend(uint32_t extId, uint8_t* data, uint8_t len)
	{
		uint8_t i;
		uint32_t tsr = CAN2->TSR;
		uint32_t esr = CAN2->ESR;
		uint32_t msr = CAN2->MSR;
		static uint16_t can2_err_reset_time=0;
		if(esr>0x4F000000){//如果esr不为0，则说明有错误	
			if(error_display){
				swgPrt("can_tx2_extend esr=%x\n",esr);
			}
			can_err|=0x02;
			}
			else{
				can_err&=0xFD;
			}
		
		 if(esr & CAN_ESR_BOFF) {
			if(esr){//如果esr不为0，则说明有错误
				swgPrt("can_tx2_extend esr=%x\n",esr);
				swgPrt("can2总线错误\n");
				swgPrt("can_tx2_extend tsr=%x\n",tsr);
				swgPrt("can_tx2_extend msr=%x\n",msr);
			 }
			}
	
		if(!(CAN2->TSR & CAN_TSR_TME0) && !(CAN2->TSR & CAN_TSR_TME1) && !(CAN2->TSR & CAN_TSR_TME2)) {
			if((can2_err_reset_time+65535 -swg1ms)%65535 > 5000){	
				can2_err_reset_time = swg1ms;
				CAN_DeInit(CAN2);
				CAN_Init(CAN2, &CAN_InitStructure);
				return;
			}
		}
		// 设置扩展ID
		TxMessage.ExtId = extId;   // 扩展帧标识符，范围 0x00000000 到 0x1FFFFFFF
		TxMessage.IDE = CAN_ID_EXT;  // 使用扩展帧（IDE = 1）
		TxMessage.RTR = CAN_RTR_DATA;  // 设置为数据帧（非远程帧）
		
		// 设置数据长度（最大8字节）
		if (len > 8) {
			len = 8;  // 如果数据长度超过8字节，限制为8字节
		}
		TxMessage.DLC = len;  // 数据长度码（0到8）
	
		// 填充数据数组
		for (i = 0; i < len; i++) {
			TxMessage.Data[i] = data[i];  // 将数据填入发送消息的数据字段
		}
	
		// 发送CAN消息
		CAN_Transmit(CAN2, &TxMessage);  // CAN1为你使用的CAN通道
		if(extId==0x1001F504){
//		swgPrt("发送%x\n",extId);
//		swgPrt("D1:%d,D2:%d\n",data[0],data[1]);
	}
	}





void can_tx2(uint8_t Data1,uint8_t Data2)
{ 
  
  /* Transmit Structure preparation */
  TxMessage.StdId=0xA2;	//标准标识符为0x00
  TxMessage.ExtId=0; 	//扩展标识符0x0000
  TxMessage.IDE=CAN_ID_STD;//使用标准标识符
  TxMessage.RTR=CAN_RTR_DATA;//为数据帧
  TxMessage.DLC=7;	//	消息的数据长度为2个字节
  
  TxMessage.Data[0]=Data1; //第一个字节数据
  TxMessage.Data[1]=Data2; //第二个字节数据 
  TxMessage.Data[2]=0x13;
  TxMessage.Data[3]=0x10;
  TxMessage.Data[4]=0x10;
  TxMessage.Data[5]=0x10;
  TxMessage.Data[6]=0x10;
  TxMessage.Data[7]=0x10;
  CAN_Transmit(CAN2,&TxMessage); //发送数据
}



//===========can1通信实际功能函数定义============
//查询传感器数值
void Query_Sensor(uint32_t ID,uint8_t* data){
	ID=(ID<<16)|0x1A00F500;
	
	can1_Qtx(ID, data,8);
}

//向子板发送输出信息
void ziban_OUT(uint32_t ID,uint8_t* data){
	ID=(ID<<16)|0x1E00F500;
	can1_Qtx(ID, data,2);
}
//===========can1通信实际功能函数定义============


//===========can2通信实际功能函数定义============
void Submodule(uint8_t data){
  /* Transmit Structure preparation */
  TxMessage.StdId=0x100;	//主板ID号
  TxMessage.ExtId=0; 	//扩展标识符0x0000
  TxMessage.IDE=CAN_ID_STD;//使用标准标识符
  TxMessage.RTR=CAN_RTR_DATA;//为数据帧
  TxMessage.DLC=1;	//	消息的数据长度为1个字节
  
  TxMessage.Data[0]=data; //第一个字节数据
  CAN_Transmit(CAN2,&TxMessage); //发送数据
}


//===========can2通信实际功能函数定义============


sensor_Params all_sensor_params[Extern_ID_num]={0};
ziban_Params can_ziban_data[ziban_ID_num + 1]={0};



//自定义的can发送字符串协议
//由于can每次最多存储3个，所以超过3个会被丢掉
uint8_t can_ptb2_data[8]={0};
uint8_t can_ptb2_len=0;
uint32_t can2_ID=0x10F500;	//一共29位，前5位表示帧类型，6-13位表示ID号，F5 00表示发 00F5表示收	
void can_ptb2(char c){
		can_ptb2_data[can_ptb2_len++]=c;
	if(can_ptb2_len==8){
		can2_Qtx(can2_ID, can_ptb2_data, can_ptb2_len);
		can_ptb2_len=0;
		}
		
}
void can_ptc2(char c)		
{
	if(c == '\n')		
	{
		can_ptb2('\r');		
	}

	can_ptb2(c);	
}


void can_ptn2(char *str){
	
	char *p = str;
	
	while(*p)
	{
		can_ptc2(*p);
		p++;
	}
	if(can_ptb2_len){//说明还有字节没有发送
		can2_Qtx(can2_ID,can_ptb2_data,can_ptb2_len);
		can_ptb2_len=0;
		}
}
#if 1

can_send_queue can1_queue;//建立can1队列
can_send_queue can2_queue;//建立can2队列

int can2_mail=3;

//初始化队列
void can_initQueue(can_send_queue *q) {
    q->head=0; 
	q->tail=0;
	q->len=0;
}

void can1_enqueue(uint32_t ID,uint8_t* data,uint8_t len){  
	can_send_queue* q=&can1_queue;
    if (len > sizeof(q->node[0].data)) return;
	if(q->len==can_queue_maxsize){
		swgPrt("队列1满%d\n",q->len);
		return;
		}
	//swgPrt("进队%d\n",ID);
	q->node[q->tail].ID=ID;
	q->node[q->tail].len=len;
    // 分区控制命令只有两个字节，不能固定读取八字节。
    memcpy(q->node[q->tail].data, data, len);
	q->tail=(q->tail+1)%can_queue_maxsize;//tail后移一位并存储新节点
	q->len++;
}
BOOLEAN can1_dequeue(){
	can_send_queue* q=&can1_queue;
	if(q->len==0){
		//swgPrt("空\n");
		return 0;
		}
	//执行发送操作
    can_send_Node *node = &q->node[q->head];
    // 等待发送期间可能已切换模式、急停或复位。只撤销失效的开命令。
    if ((node->ID & 0xFF00FFFFu) == 0x1E00F500u && node->len == 2) {
        unsigned id = (node->ID >> 16) & 0xFFu;
        for (unsigned j = 0; j < 2; ++j) {
            if (node->data[j] && (!ziban_output_allowed(id, j) || !can_ziban_data[id].relay[j]))
                node->data[j] = 0;
        }
    }
    can_tx1_extend(node->ID, node->data, node->len);
	q->head=(q->head+1)%can_queue_maxsize;
	q->len--;
	return true;
}


void can2_enqueue(uint32_t ID,uint8_t* data,uint8_t len){  
//	return;
	can_send_queue* q=&can2_queue;
	if(q->len==can_queue_maxsize){
		swgPrt("队列2满%d\n",q->len);
		return;
		}
//	if(ID==0x1001F504){
//		swgPrt("进队%x\n",ID);
//		swgPrt("D1:%d,D2:%d\n",data[0],data[1]);
//	}
	q->node[q->tail].ID=ID;
	q->node[q->tail].len=len;
    for (int i = 0; i < 8; i++) {
        q->node[q->tail].data[i] = data[i];
    }
	q->tail=(q->tail+1)%can_queue_maxsize;//tail后移一位并存储新节点
	q->len++;
}

BOOLEAN can2_dequeue(){
	can_send_queue* q=&can2_queue;
	if(q->len==0){
		//swgPrt("空\n");
		return 0;
		}
	can_tx2_extend(q->node[q->head].ID,q->node[q->head].data,q->node[q->head].len);
	q->head=(q->head+1)%can_queue_maxsize;
	q->len--;
	return true;
}

//实际发送函数，不要直接用can_tx1_extend
void can1_Qtx(uint32_t ID,uint8_t* data,uint8_t len){
	can1_enqueue(ID,data,len);
}

//实际发送函数，不要直接用can_tx2_extend
void can2_Qtx(uint32_t ID,uint8_t* data,uint8_t len){
	can2_enqueue(ID,data,len);
}





#endif


