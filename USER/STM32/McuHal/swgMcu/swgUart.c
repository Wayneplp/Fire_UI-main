#include "swgUart.h"
INT32UV *GPIOX_PT;
INT16U GPIOX_PPIN;

//------------------------------------------------------------------------------
char scb1(void)
{	
	if((USART1->SR & USART_FLAG_RXNE))
	{
		return ((char)(USART1->DR));
	}

	return 0;
}

//------------------------------------------------------------------------------
void ptb1(char c) 						//串口1输出一个字节
{
	USART1->DR = c;
	while(!(USART1->SR & BIT7));		//等待传输空标志位,写入数据后该位会变为0
}

//------------------------------------------------------------------------------
void ptc1(char c)		
{
	if(c == '\n')		
	{
		ptb1('\r');		
	}

	ptb1(c);	
}
//------------------------------------------------------------------------------
#if 0
void ptn1(char *str)
{
	char *p = str;
	
	while(*p)
	{
		ptc1(*p);
		p++;
	}
}
#else
void ptn1(char *str)
{
	UART1_DMA_Send((uint8_t*)str, strlen(str));

}

#endif

void ptb2(char c) 						//串口1输出一个字节
{
	USART2->DR = c;
	while(!(USART2->SR & BIT7));		//等待传输空标志位,写入数据后该位会变为0
}
//------------------------------------------------------------------------------
void ptc2(char c)		
{
	if(c == '\n')		
	{
		ptb2('\r');		
	}

	ptb2(c);	
}
//------------------------------------------------------------------------------
void ptn2(char *str)
{
	char *p = str;
	
	while(*p)
	{
		ptc2(*p);
		p++;
	}
}

void ptb3(char c) 						//串口1输出一个字节
{
	USART3->DR = c;
	while(!(USART3->SR & BIT7));		//等待传输空标志位,写入数据后该位会变为0
}
//------------------------------------------------------------------------------
void ptc3(char c)		
{
	if(c == '\n')		
	{
		ptb3('\r');		
	}

	ptb3(c);	
}
//------------------------------------------------------------------------------
void ptn3(char *str)
{
	char *p = str;
	
	while(*p)
	{
		ptc3(*p);
		p++;
	}
}

void ptb4(char c) 						//串口1输出一个字节
{
	UART4->DR = c;
	while(!(UART4->SR & BIT7));
	//等待传输空标志位,写入数据后该位会变为0
}

//------------------------------------------------------------------------------
void ptc4(char c)		
{
	if(c == '\n')		
	{
		ptb4('\r');		
	}

	ptb4(c);	
}



//------------------------------------------------------------------------------
void ptn4(char *str)
{
	char *p = str;
	while(*p)
	{
		ptc4(*p);
		p++; 
	}
}


void ptb5(char c) 						//串口1输出一个字节
{
	UART5->DR = c;
	while(!(UART5->SR & BIT7));
	//等待传输空标志位,写入数据后该位会变为0
}

//------------------------------------------------------------------------------
void ptc5(char c)		
{
	if(c == '\n')		
	{
		ptb5('\r');		
	}

	ptb5(c);	
}


//------------------------------------------------------------------------------
void ptn5(char *str)
{//这里延迟100ms是为了避免数据丢失，专门针对打印机
	char *p = str;
	while(*p)
	{
		ptc5(*p);
		p++; 
	}
}


void ptb6(char c) 						//串口1输出一个字节
{
	USART6->DR = c;
	while(!(USART6->SR & BIT7));
	//等待传输空标志位,写入数据后该位会变为0
}

//------------------------------------------------------------------------------
void ptc6(char c)		
{
	if(c == '\n')		
	{
		ptb6('\r');		
	}

	ptb6(c);	
}



//------------------------------------------------------------------------------
void ptn6(char *str)
{
	char *p = str;
	while(*p)
	{
		ptc6(*p);
		p++; 
	}
}


//这是软串口
void swgInitUartX(void) 			//使用定时器PT_TIM作为prt时钟
{
	swgInitPrtClk();
	//swgInitPrtIO();
}

//------------------------------------------------------------------------------
//*				RCC_APB2PeriphClockCmd(RCC_APB2Periph_USARTx, ENABLE) for USART1 and USART6 
//*             RCC_APB1PeriphClockCmd(RCC_APB1Periph_USARTx, ENABLE) for USART2, USART3, UART4 or UART5.


void judgePLL(void)
{
	
	INT32U tmp = 0, pllsource = 0;//, pllp = 2, presc = 0, pllvco = 0, pllm = 2
	
	/* Get SYSCLK source -------------------------------------------------------*/
	tmp = RCC->CFGR & RCC_CFGR_SWS;
	
	switch (tmp)
	{
	  case 0x08:  /* PLL used as system clock  source */
	
		/* PLL_VCO = (HSE_VALUE or HSI_VALUE / PLLM) * PLLN
		   SYSCLK = PLL_VCO / PLLP
		   */	 
		pllsource = (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) >> 22;
		//pllm = RCC->PLLCFGR & RCC_PLLCFGR_PLLM;
		
		if (pllsource != 0)
		{
		  /* HSE used as PLL clock source */
		  //pllvco = (HSE_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);
		  swgPrt("使用了外部晶振\n");
		}
		else
		{
		  /* HSI used as PLL clock source */
		  //pllvco = (HSI_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);
		  swgPrt("使用了内部晶振\n");
		}
	}

}


void swgInitUart1(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;				//配置推挽输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;					//配置为上拉
    GPIO_Init(GPIOA,&GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate = 921600;				//设置波特率
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(USART1,&USART_InitStructure);
    USART_ITConfig(USART1,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(USART1,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭
	
	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(USART1, USART_IT_RXNE); 			//难道上来就进了中断?
	USART_ClearITPendingBit(USART1, USART_IT_TXE);				//难道上来就进了中断?
	USART_ClearITPendingBit(USART1, USART_IT_TC);				//难道上来就进了中断? 不要清TC
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);	   			//接收中断使能
	
	//使能串口
	USART_Cmd(USART1, ENABLE);									//使能串口1 

	#if 0	//检测系统时钟问题
    RCC_ClocksTypeDef rcc_clocks;
    RCC_GetClocksFreq(&rcc_clocks);
    swgPrt("\nSYSCLK_Frequency = %d MHz\n",rcc_clocks.SYSCLK_Frequency/1000000);
    swgPrt("HCLK_Frequency = %d MHz\n",rcc_clocks.HCLK_Frequency/1000000);
    swgPrt("PCLK1_Frequency = %d MHz\n",rcc_clocks.PCLK1_Frequency/1000000);
    swgPrt("PCLK2_Frequency = %d MHz\n\n",rcc_clocks.PCLK2_Frequency/1000000);
	judgePLL();
	swgDelay1ms(100);
	LAMP_TOG;
	#endif
	
	//DMA串口1
	UART1_DMA_Config();
	
	#if 0
	while(1)
	{
		ptn1("X0123456789ABCDEF\n");
		//ptn1("DMA发送完成\n");
		LAMP_TOG;
		swgDelay1ms(100);
	}
	#endif
}

void UART1_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;

    // 使能DMA2时钟（USART1的TX在DMA2 Stream7 Channel4）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    // 配置DMA Stream
    DMA_InitStructure.DMA_Channel = DMA_Channel_4; // USART1 TX使用通道4
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR; // 外设地址
    DMA_InitStructure.DMA_Memory0BaseAddr = 0; // 内存地址(后面设置)
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral; // 方向:从内存到外设
    DMA_InitStructure.DMA_BufferSize = 0; // 传输长度(后面设置)
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // 外设地址不增加
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; // 内存地址自增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; // 外设数据长度:8位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; // 内存数据长度:8位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal; // 普通模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium; // 中等优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable; // 禁用FIFO
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single; // 单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;

    DMA_Init(DMA2_Stream7, &DMA_InitStructure); // 初始化DMA Stream

    // 使能串口DMA发送
    USART_DMACmd(USART1, USART_DMAReq_Tx, ENABLE);
}

void UART1_DMA_Send(uint8_t* buffer, uint32_t size)
{
    // 等待上次发送完成
    while(DMA_GetCurrDataCounter(DMA2_Stream7) != 0);

    // 关闭 DMA
    DMA_Cmd(DMA2_Stream7, DISABLE);
    while(DMA_GetCmdStatus(DMA2_Stream7) != DISABLE);

    // 设置内存地址和发送大小
    DMA2_Stream7->M0AR = (uint32_t)buffer;
    DMA2_Stream7->NDTR = size;

    // 清除传输完成标志
    DMA_ClearFlag(DMA2_Stream7, DMA_FLAG_TCIF7);

    // 使能 DMA
    DMA_Cmd(DMA2_Stream7, ENABLE);
}

uint8_t UART1_DMA_TX_Completed(void)
{
    return (DMA_GetFlagStatus(DMA2_Stream7, DMA_FLAG_TCIF7) != RESET);
}

void UART2_DMA_Config(void);
void UART2_DMA_Send(uint8_t* buffer, uint32_t size);
uint8_t UART2_DMA_TX_Completed(void);

void swgInitUart2(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);		//注意这里几个串口可能在APB1或APB2上
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_OD;					//配置开漏输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOA,&GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2 );
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2 );    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate =128000;					//设置波特率,波特率设置为115200会出现采集数据偏晚问题
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(USART2,&USART_InitStructure);
    USART_ITConfig(USART2,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(USART2,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭
	
	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(USART2, USART_IT_RXNE); 		//难道上来就进了中断?
	USART_ClearITPendingBit(USART2, USART_IT_TXE);			//难道上来就进了中断?
	USART_ClearITPendingBit(USART2, USART_IT_TC);			//难道上来就进了中断? 不要清TC
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);	   //接收中断使能
	
	//使能串口
	USART_Cmd(USART2, ENABLE);								//使能串口4

    // 添加DMA初始化
    UART2_DMA_Config();

	#if 0
	while(1){
		swgEnInt;   
		swgPrt("DMA发送完成\n");
		static uint8_t send[4]={0x55};
		UART2_DMA_Send(send,4);
		LAMP_TOG;
		swgDelay1ms(100);
	}
	#endif
	
	#if 0
	while(1){
		swgEnInt;   
		// ptn2("0123456789ABCDEF\n");
		// ptb2(0x55);
		LAMP_TOG;
		swgDelay1ms(200);
	}
	#endif
	
}

// USART2 DMA配置函数
void UART2_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    // 使能DMA1时钟（USART2的TX在DMA1 Stream6 Channel4）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    DMA_DeInit(DMA1_Stream6); // 确保DMA流处于复位状态
    while(DMA_GetCmdStatus(DMA1_Stream6) != DISABLE); // 等待DMA可配置
    DMA_InitStructure.DMA_Channel = DMA_Channel_4; // USART2 TX使用通道4
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR; // 外设地址
    DMA_InitStructure.DMA_Memory0BaseAddr = 0; // 内存地址(后面设置)
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral; // 方向:从内存到外设
    DMA_InitStructure.DMA_BufferSize = 0; // 传输长度(后面设置)
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // 外设地址不增加
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; // 内存地址自增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; // 外设数据长度:8位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; // 内存数据长度:8位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal; // 普通模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium; // 中等优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable; // 禁用FIFO
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single; // 单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(DMA1_Stream6, &DMA_InitStructure); // 初始化DMA Stream
    // 使能串口DMA发送
    USART_DMACmd(USART2, USART_DMAReq_Tx, ENABLE);
}

// USART2 DMA发送函数
void UART2_DMA_Send(uint8_t* buffer, uint32_t size)
{
    // 等待上次发送完成
    while(DMA_GetCurrDataCounter(DMA1_Stream6) != 0);
    // 关闭 DMA
    DMA_Cmd(DMA1_Stream6, DISABLE);
    while(DMA_GetCmdStatus(DMA1_Stream6) != DISABLE);
    // 设置内存地址和发送大小
    DMA1_Stream6->M0AR = (uint32_t)buffer;
    DMA1_Stream6->NDTR = size;
    // 清除传输完成标志
    DMA_ClearFlag(DMA1_Stream6, DMA_FLAG_TCIF6);
    // 使能 DMA
    DMA_Cmd(DMA1_Stream6, ENABLE);
}

// USART2 DMA传输完成检查函数
uint8_t UART2_DMA_TX_Completed(void)
{
    return (DMA_GetFlagStatus(DMA1_Stream6, DMA_FLAG_TCIF6) != RESET);
}

void swgInitUart3(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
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
    USART_ITConfig(USART3,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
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
		ptn1("ptn1234567890");
		ptb3(0x55);
		LAMP_TOG;
		swgDelay1ms(100);
	}
	#endif
}

#if 1
void swgInitUart4(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);		//注意这里几个串口可能在APB1或APB2上
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOA,&GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource0,GPIO_AF_UART4 );
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource1,GPIO_AF_UART4 );    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate = 115200;					//设置波特率
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(UART4,&USART_InitStructure);
    USART_ITConfig(UART4,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(UART4,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭


	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(UART4, USART_IT_RXNE); 		//难道上来就进了中断?
	USART_ClearITPendingBit(UART4, USART_IT_TXE);			//难道上来就进了中断?
	USART_ClearITPendingBit(UART4, USART_IT_TC);			//难道上来就进了中断? 不要清TC
	USART_ITConfig(UART4, USART_IT_RXNE, ENABLE);	   //接收中断使能
	//使能串口
	USART_Cmd(UART4, ENABLE);								//使能串口4

	#if 0
	uint8_t monitor_test[30]={0x5A,0xA5,0x16,0x82,0x25,0x00,0x32,0x30,0x32,0x33,0x2d,0x30,0x31,0x2d,0x32,0x35,0x20,0x32,0x30,0x3a,0x31,0x32,0x3a,0x31,0x32};
	while(1){
		for(int i=0;i<30;i++){
			ptb1(monitor_test[i]);
			ptn4("hhh\n");
			}
		LAMP_TOG;
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
	}



	#endif
	
	#if 0
	while(1){
		ptn4("0123456789ABCDEF\n");
		ptb4(0x55);
		LAMP_TOG;
		swgDelay1ms(200);
	}
	#endif

    // DMA 初始化
    DMA_InitTypeDef DMA_InitStructure;
    
    // 使能 DMA1 时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    
    // 配置 DMA 通道
    DMA_DeInit(DMA1_Stream4);  // UART4_TX 使用 DMA1 Stream4
    while(DMA_GetCmdStatus(DMA1_Stream4) != DISABLE);  // 等待 DMA 可以被配置
    
    DMA_InitStructure.DMA_Channel = DMA_Channel_4;  // UART4 发送通道
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&UART4->DR;
    DMA_InitStructure.DMA_Memory0BaseAddr = 0;  // 后续发送时再指定
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    DMA_InitStructure.DMA_BufferSize = 0;  // 后续发送时再指定
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    
    DMA_Init(DMA1_Stream4, &DMA_InitStructure);
    
    // 使能 UART4 的 DMA 发送功能
    USART_DMACmd(UART4, USART_DMAReq_Tx, ENABLE);
}

// 添加 DMA 发送函数
void UART4_DMA_Send(uint8_t* buffer, uint32_t size) {
	if(size==0){
		// swgPrt("UART4_DMA_Send: size is 0\n");
		return;
	}
	// else if(log_display){
	// 	swgPrt("UART4_DMA_Send: size is %d\n", size);
	// }
    // 等待上次发送完成
    while(DMA_GetCurrDataCounter(DMA1_Stream4) != 0);
    
    // 关闭 DMA
    DMA_Cmd(DMA1_Stream4, DISABLE);
    while(DMA_GetCmdStatus(DMA1_Stream4) != DISABLE);
    
    // 设置内存地址和发送大小
    DMA1_Stream4->M0AR = (uint32_t)buffer;
    DMA1_Stream4->NDTR = size;
    
    // 清除传输完成标志
    DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4);
    
    // 使能 DMA
    DMA_Cmd(DMA1_Stream4, ENABLE);

	
    screen_send_data.send_len = 0;//发送完成清空
}

// 添加检查发送是否完成的函数
uint8_t UART4_DMA_TX_Completed(void) {
    return (DMA_GetFlagStatus(DMA1_Stream4, DMA_FLAG_TCIF4) != RESET);
}
#endif

// UART5 DMA配置和发送函数
void UART5_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    // 使能DMA1时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    
    // 配置DMA Stream
    DMA_InitStructure.DMA_Channel = DMA_Channel_4;                    // UART5 TX使用通道4
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&UART5->DR; // 外设地址
    DMA_InitStructure.DMA_Memory0BaseAddr = 0;                        // 内存地址(后面设置)
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;          // 方向:从内存到外设
    DMA_InitStructure.DMA_BufferSize = 0;                            // 传输长度(后面设置)
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // 外设地址不增加
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;          // 内存地址自增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; // 外设数据长度:8位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;  // 内存数据长度:8位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                    // 普通模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;            // 中等优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;          // 禁用FIFO
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;   
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;     // 单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    
    DMA_Init(DMA1_Stream7, &DMA_InitStructure);                     // 初始化DMA Stream
    
    // 使能串口DMA发送
    USART_DMACmd(UART5, USART_DMAReq_Tx, ENABLE);
}

// UART5 只由前台打印任务使用。DMA 完成前不能复用发送区。
static uint8_t printer_pending;
static uint32_t printer_sequence;

uint32_t UART5_PrintSequence(void)
{
    return printer_sequence;
}
static uint8_t printer_open_line;
static uint8_t printer_resync;
static volatile uint32_t printer_tx_errors;

// DMA 停止不等于最后一个停止位已发完。复位时还要等待 UART5 的 TC。
static uint8_t printer_wait(uint8_t wait_tc)
{
    uint16_t start = swg1ms;
    uint32_t guard = 500000;
    while (DMA_GetCmdStatus(DMA1_Stream7) != DISABLE) {
        if (swgNow1ms(start) >= 25 || --guard == 0) {
            DMA_Cmd(DMA1_Stream7, DISABLE);
            goto failed;
        }
    }
    if (!printer_resync && (DMA_GetCurrDataCounter(DMA1_Stream7) != 0 ||
        DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_TEIF7) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_DMEIF7) != RESET)) {
        if (wait_tc) goto failed;
        ++printer_tx_errors;
        printer_resync = 1;
    }
    if (wait_tc && printer_pending) {
        while (USART_GetFlagStatus(UART5, USART_FLAG_TC) == RESET) {
            if (swgNow1ms(start) >= 25 || --guard == 0) goto failed;
        }
        printer_pending = 0;
    }
    return 1;

failed:
    ++printer_tx_errors;
    printer_resync = 1;
    return 0;
}

uint8_t UART5_PrintText(const char *text, uint8_t begin_ticket)
{
#if PRINTER_USE_ESC_POS
    static const uint8_t setup[] = {
        0x1B, 0x40,             // ESC @ 初始化
        0x1C, 0x26,             // FS & 进入中文多字节模式
        0x1C, 0x53, 0x00, 0x00  // FS S 中文左右间距为零
    };
#endif
    uint32_t prefix = 0;
    static uint8_t tx[208];    // 最长 200 字节的文本和 8 字节指令
    uint32_t size;

    if (text == NULL || *text == 0) return 0;
    size = strlen(text);
    if (size > 200 || !printer_wait(0)) return 0;
    DMA_ClearFlag(DMA1_Stream7, DMA_FLAG_TCIF7 | DMA_FLAG_HTIF7 |
                  DMA_FLAG_TEIF7 | DMA_FLAG_DMEIF7 | DMA_FLAG_FEIF7);
#if PRINTER_USE_ESC_POS
    if (begin_ticket || printer_resync) {
        prefix = sizeof(setup);
        memcpy(tx, setup, prefix);
    }
#else
    (void)begin_ticket;
#endif
    printer_resync = 0;
    memcpy(tx + prefix, text, size);
    DMA1_Stream7->M0AR = (uint32_t)tx;
    DMA1_Stream7->NDTR = prefix + size;
    USART_ClearFlag(UART5, USART_FLAG_TC);
    ++printer_sequence;
    printer_pending = 1;
    printer_open_line = text[size - 1] != '\n';
    DMA_Cmd(DMA1_Stream7, ENABLE);
    return 1;
}

// 自检编号和换行可能分两次提交。复位只收尾当前行，不启动下一段自检。
uint8_t UART5_FinishPrint(void)
{
    if (!printer_wait(1)) return 0;
    if (!printer_open_line) return 1;
    return UART5_PrintText("\n", 0) && printer_wait(1);
}

// UART5 DMA传输完成检查函数
uint8_t UART5_DMA_TX_Completed(void)
{
    return (DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_TCIF7) != RESET);
}

// UART6 DMA配置和发送函数
void UART6_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    // 使能DMA2时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    
    // 配置DMA Stream
    DMA_InitStructure.DMA_Channel = DMA_Channel_5;                    // 通道选择
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART6->DR;// 外设地址
    DMA_InitStructure.DMA_Memory0BaseAddr = 0;                        // 内存地址(后面设置)
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;          // 方向:从内存到外设
    DMA_InitStructure.DMA_BufferSize = 0;                            // 传输长度(后面设置)
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // 外设地址不增加
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;          // 内存地址自增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; // 外设数据长度:8位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;  // 内存数据长度:8位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                    // 普通模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;            // 中等优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;          // 禁用FIFO
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;     // 单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    
    DMA_Init(DMA2_Stream6, &DMA_InitStructure);                     // 初始化DMA Stream
    
    // 使能串口DMA发送
    USART_DMACmd(USART6, USART_DMAReq_Tx, ENABLE);
}

void UART6_DMA_Send(uint8_t* buffer, uint32_t size)
{
    // 等待上次发送完成
    while(DMA_GetCurrDataCounter(DMA2_Stream6) != 0);
    
    // 关闭 DMA
    DMA_Cmd(DMA2_Stream6, DISABLE);
    while(DMA_GetCmdStatus(DMA2_Stream6) != DISABLE);
    
    // 设置内存地址和发送大小
    DMA2_Stream6->M0AR = (uint32_t)buffer;
    DMA2_Stream6->NDTR = size;
    
    // 清除传输完成标志
    DMA_ClearFlag(DMA2_Stream6, DMA_FLAG_TCIF6);
    
    // 使能 DMA
    DMA_Cmd(DMA2_Stream6, ENABLE);
}

uint8_t UART6_DMA_TX_Completed(void)
{
    return (DMA_GetFlagStatus(DMA2_Stream6, DMA_FLAG_TCIF6) != RESET);
}

void swgInitUart5(void)//PD2 ：RX5   PC12 : TX5
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);	
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOD,&GPIO_InitStructure);
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOC,&GPIO_InitStructure);

    GPIO_PinAFConfig(GPIOD,GPIO_PinSource2,GPIO_AF_UART5 );
    GPIO_PinAFConfig(GPIOC,GPIO_PinSource12,GPIO_AF_UART5 );    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate = 115200;					//设置波特率
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(UART5,&USART_InitStructure);
    USART_ITConfig(UART5,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(UART5,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭


	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(UART5, USART_IT_RXNE); 		//难道上来就进了中断?
	USART_ClearITPendingBit(UART5, USART_IT_TXE);			//难道上来就进了中断?
	USART_ClearITPendingBit(UART5, USART_IT_TC);			//难道上来就进了中断? 不要清TC
	USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);	   //接收中断使能
	//使能串口
	USART_Cmd(UART5, ENABLE);								//使能串口5
	
	// 添加DMA配置
	UART5_DMA_Config();
	
	#if 0
	while(1){
		ptn5("0123456789ABCDEF\n");
		LAMP_TOG;
		ptn1("hhh");
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
	}
	#endif
	
	#if 0
	while(1){
		UART5_PrintText("0123456789ABCDEF\n", 1);
		LAMP_TOG;
		ptn1("hhh");
		swgDelay1s(1);
	}
	#endif
}

void swgInitUart6(void)
{
    USART_InitTypeDef USART_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

	NVIC_InitTypeDef NVIC_InitStructure;	
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);

    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;				//设置为复用模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;					//配置推挽输出
	GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_UP;						//配置为上拉
    GPIO_Init(GPIOC,&GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_USART6);
    GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_USART6);    //只需配置第二功能, (第二功能表示复用功能)?

    USART_InitStructure.USART_BaudRate = 115200;				//设置波特率
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不进行硬件流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//同时开启收发模式
    USART_InitStructure.USART_Parity =USART_Parity_No;			//不进行奇偶校验
    USART_InitStructure.USART_StopBits = USART_StopBits_1 ;		//1位停止位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//单次发送长度8位
    USART_Init(USART6,&USART_InitStructure);
    USART_ITConfig(USART6,USART_IT_TC,DISABLE);//使用发送完成中断，TXE的发送寄存器空中断
    USART_ITConfig(USART6,USART_IT_RXNE,DISABLE);				//对于使用轮循方式的，可以采用直接读取寄存器的方式进行判断，对于实时性要求不高的可以直接关闭
	
	//(3)设置和开启中断
	NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);		
	USART_ClearITPendingBit(USART6, USART_IT_RXNE); 		//难道上来就进了中断?
	USART_ClearITPendingBit(USART6, USART_IT_TXE);			//难道上来就进了中断?
	USART_ClearITPendingBit(USART6, USART_IT_TC);			//难道上来就进了中断? 不要清TC
	USART_ITConfig(USART6, USART_IT_RXNE, ENABLE);	   //接收中断使能
	
	//使能串口
	USART_Cmd(USART6, ENABLE);								//使能串口1 
	
	// 添加DMA配置
	UART6_DMA_Config();
	
	#if 0
	while(1){

		ptn6("hello\n");
		ptn1("串口6正在打印，波特率115200\n");
		LAMP_TOG;
		swgDelay1ms(200);
	}
	#endif

	#if 0
	while(1){
		UART6_DMA_Send("6023456789ABCDEF\n",16);
		LAMP_TOG;
		ptn1("串口6正在打印，波特率115200\n");
		swgDelay1s(1);
	}
	#endif
}


//软串口
void swgInitPrtClk(void)
{
	//配置定时器
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE); 	//AHB1经过了4分频为30M，再倍频实际为60M 2024.05.10

	/* Time base configuration */
	//64M/256000=250			24.9.25测224~237 //这个参数可能受环境影响
	//60M/128000=468			24.9.25测456~496
	//256 000: 理论250	 -> 实际240 ， 234~255
	//460 800: 138.9 -> 130, 134~143
	//921 600: 69.44 -> 67-71, 用这个速率MC55 USB-232会经常死掉MC65可以
	TIM_TimeBaseStructure.TIM_Period = 470;//240;//69//139
	TIM_TimeBaseStructure.TIM_Prescaler = 0x00; 	  
	TIM_TimeBaseStructure.TIM_ClockDivision = 0x0;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	TIM_TimeBaseInit(PT_TIM, &TIM_TimeBaseStructure);  

	TIM_ARRPreloadConfig(PT_TIM, ENABLE);
	//使能串口定时器计数器
	TIM_Cmd(PT_TIM, ENABLE);
	swgInitPrtIO_OUT();
}

void swgInitPrtIO_OUT(void){
	GPIO_InitTypeDef   GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = PT_PIN;		
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;	 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_Init(PT_PORT, &GPIO_InitStructure); 
	GPIO_SetBits(PT_PORT,PT_PIN);					//手动拉高
	#if 0
	//目前联系子板4个字节，需要0.2ms
	while(1){
		swgDelay1ms(100);
		RTn("1234567890ABCDEF\n"); 
		LAMP_TOG;
		}
	#endif
	//swgCalClk();	//测试是否可以正常输出
}


void swgInitPrtIO_IN(void) 		//用定时器PT_TIM作为prt时钟
{
	swgEnterCrt;	
	EXTI_InitTypeDef   EXTI_InitStructure;
	GPIO_InitTypeDef   GPIO_InitStructure;
	NVIC_InitTypeDef   NVIC_InitStructure;
	//GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = PT_PIN;		
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;	 
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_Init(PT_PORT, &GPIO_InitStructure); 

	/* Enable SYSCFG clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	
	/* Connect EXTI Line4 to PB4 pin */
	/* Configure EXTI Line15 */
	//EXTI_InitTypeDef   EXTI_InitStructure;	
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOB, EXTI_PinSource4);
	EXTI_InitStructure.EXTI_Line = EXTI_Line4;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);
	
	//NVIC_InitTypeDef   NVIC_InitStructure;	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x0F;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x0F;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	swgExitCrt;
}



// 计算单字节的CRC
uint8_t crc8_update(uint8_t crc, uint8_t data) {
    crc ^= data;
    for (int i = 0; i < 8; ++i) {
        if (crc & 0x80) {
            crc = (crc << 1) ^ CRC_POLY;
        } else {
            crc <<= 1;
        }
    }
    return crc;
}
// 计算整个数据包的CRC
uint8_t calculateCRC(const uint8_t *data, uint8_t length) {
	//含报头
    uint8_t crc = 0x00;
    for (uint8_t i = 0; i < length; ++i) {
        crc = crc8_update(crc, data[i]);
    }
    return crc;
}

//======================发送一个字节======================================================
void swgRTbx(char c){ 		
	INT8U i;
	swgEnterCrt;	
	while (!IS_TXF);		//同步	
	TXF_OFF;				//清除先前的标志位
	//(1)至少多了一个bit,宁慢不快，主要是等待最后一位的问题，连续时一位也不会多
	//起始位
	while (!IS_TXF);		//同步
	TXP_LOW;
	TXF_OFF;				//清除标志位

	//8位数据
	for (i = 0; i < 8; i++)
	{
		while (!IS_TXF);	//同步
	#if 1
		if (c & BIT0)		//先传低位
			TXP_HIGH;		//不能加分号
		else
			TXP_LOW;		//不能加分号
	#endif
		c >>= 1;			//右移一位
		TXF_OFF;			//清除标志位
	}

	//终止位
	while (!IS_TXF);
	TXP_HIGH;				//结束位
	TXF_OFF;				//清除标志位

	//如果(1)处不等待，此处就要等待

	swgExitCrt;
}

void RTc(char c)		
{
	if(c == '\n')		
	{
		swgRTbx('\r');		
	}
	swgRTbx(c);
}
void RTn(char *str)
{
	char *p = str;
	while(*p)
	{
		RTc(*p);
		p++;
	}
}
//------------------------------发送两字节------------------------------------------------

uint32_t wrong_flag=0 ;//接收错误标志位


#if 0 //软串口
void Prt2bx(uint8_t c1, uint8_t c2){ 
	static uint8_t send[4]={0x55} ;
	if(wrong_flag)
		c1=c1|0x80;
	else
		c1=c1&0x7F;
	//wrong_flag=0;
	send[1]=c1;
	send[2]=c2;
	send[3]=calculateCRC(send,3);
	for(int i=0;i<4;i++){
		swgRTbx(send[i]);
		}
	swgInitPrtIO_IN();
}
#else //串口2作为灯按键板通信线
void Prt2bx(uint8_t c1, uint8_t c2){ 
	static uint8_t send[4]={0x55} ;
	if(wrong_flag)
		c1=c1|0x80;
	else
		c1=c1&0x7F;
	//wrong_flag=0;
	send[1]=c1;
	send[2]=c2;
	send[3]=calculateCRC(send,3);
	//发送前将串口2的中断关了
	USART_ITConfig(USART2, USART_IT_RXNE, DISABLE);
	// for(int i=0;i<4;i++){
	// 	ptb2(send[i]);
	// 	// swgPrt("%x ",send[i]);
	// 	}
	UART2_DMA_Send(send,4);
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
	//开启串口2接收中断
}
#endif

void self_check_key(){
	
	swgInitPrtIO_OUT();
	swgDelay1ms(200);
	Prt2bx(0, 4);
	swgDelay1ms(200);
	ptn5("用户点击：自检\n");
	swgDelay1ms(200);
	uint32_t esr = CAN1->ESR;
	char str[30];
	swgDelay1ms(200);
	esr=CAN2->ESR;
	if(esr){//如果esr不为0，则说明有错误	
		swgPrt5("can2总线错误\n");
	}
	else{
		swgPrt5("can2总线正常\n");
	}
	swgPrt5("主板ID=%d\n",GetBoardId());
	swgPrt5("探测器在线数量:%d\n",zhuban_status[0]);
	swgPrt5("分区控制器在线数量:%d\n",zhuban_status[1]);
	swgPrt5("故障数量:%d\n",zhuban_status[2]); 
	swgPrt5("报警数量:%d\n",zhuban_status[3]);
	swgPrt5("最高报警等级:%d\n",zhuban_status[4]);
	swgPrt5("\n\n");
	
	Prt2bx(0, 0);

}

//-------------------------收两字节并校验------------------------------------------------------
uint8_t RT_data[4];
//uint32_t true_cnt;
extern uint8_t Lamp_web2;				//灯和按键板对应的按键信息
//接收2个字节数据
void RT_store(char c){
    static uint8_t i=0;
    static uint8_t crc=0x00;
    RT_data[i]=c;
    if(RT_data[0]==0x66){
        i=i+1;
        if(i>3){
            i=0;
            crc = calculateCRC(RT_data, 3);
            if(crc==RT_data[3] || (RT_data[1]==0x01&&RT_data[3]==0xae)){
                switch(RT_data[1]){
                    case 0x01: KEY_SetFlag(KEY_CONFIRM); break;
                    case 0x02: KEY_SetFlag(KEY_RESET); break;
                    case 0x04: KEY_SetFlag(KEY_MUTE); break;
                    case 0x08: KEY_SetFlag(KEY_SELF_CHECK); break;
                    case 0x10: KEY_SetFlag(KEY_UP); break;
                    case 0x20: KEY_SetFlag(KEY_DOWN); break;
                }
            }
            else if(log_display){
				swgPrt("receive: ");
				for(int i=0;i<4;i++){
					swgPrt("%x ",RT_data[i]);
				}
                swgPrt("crc=%d\n",crc);
                swgPrt("RT_data[3]=%d\n",RT_data[3]);
            }
        }
    }
}

char swgRT_Rbx(void)			//通过定时器得到一个字符
{
	static INT8U i=0;
	static INT8U c=0x00;
	//static INT16U bkCnt;
	//bkCnt = PT_CNT;
	swgEnterCrt;			//进入临界区
	//while(((INT16U)(PT_CNT-bkCnt))<1);
	PT_CNT=0;				//定时器要先清零
	TXF_OFF;				//清除标志，等待第1位（低位）		
	c = 0;
	for (i = 0; i < 8; i++)
	{
		while (!IS_TXF);	//等待标志位??
		TXF_OFF;
		c>>=1;
		if ((PT_PORT->IDR)&(PT_PIN))
			c|=BIT7;
	}
	while (!IS_TXF);		//等待标志位??
	TXF_OFF;
	RT_store(c);  
	//ptb1(c);
	swgExitCrt;				//退出临界区
	return c;
}






