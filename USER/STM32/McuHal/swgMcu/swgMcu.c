#include "swgMCU.h"
#include "stm32f2xx_gpio.h"
#include "stm32f2xx_rcc.h"
#include "stm32f2xx.h"
#include "stm32f2xx_tim.h"
#include "stm32f2xx_usart.h"
#include "misc.h"

GPIO_TypeDef *GPIOX; 

INT32UV *GPIOX_LP;
INT16U GPIOX_LPIN;

//------------------------------------------------------------------------------
//校正时钟
void swgDelay1us(INT8U x)
{
	INT8U i;
	
	while(x--)
	{
		i = 29;		//对于120MHz HSI F205进行了校正 2024.05.10
		while(i--);
	}
}

//------------------------------------------------------------------------------
void swgDelay1ms(INT8U x)
{
	INT8U i;

	//KICK_AND_REOPEN_WDG;
	
	while(x--)
	{
		i = 20;
		while(i--)
			swgDelay1us(50);
	}
}

//------------------------------------------------------------------------------
void swgDelay1s(INT8U x)
{	
	while(x--)
	{
		swgDelay1ms(250);
		swgDelay1ms(250);
		swgDelay1ms(250);
		swgDelay1ms(250);
	}
}

//------------------------------------------------------------------------------
//(1)首先初始化CPU时钟
//------------------------------------------------------------------------------
void swgInitLamp(void);		//放在初始化cpu后
void InitAllClk(void)
{
//	#if 0	//时钟全打开
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB|RCC_APB2Periph_GPIOC, ENABLE); 
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD|RCC_APB2Periph_GPIOE|RCC_APB2Periph_GPIOF, ENABLE);
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 |RCC_APB2Periph_AFIO, ENABLE);  
////	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	//注意PA2作为PWM输出时，不能开启这个时钟.
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);
//	
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1|RCC_APB1Periph_TIM3, ENABLE);

//	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
//	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);
//	#endif

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOH, ENABLE);
}

#include "system_stm32f2xx.h"



void swgInitCpuClk(void)
{ 
	#if 1//内部晶振
	#define PLLM 8		//16MHz/16=1
	#define PLLN 240	//1*240=240
	#define PLLP 2		//240/2=120 SYSCLK=HCLK
	#define PLLQ 5		//240/5=48  USB/SD
	//RCC_HSEConfig(RCC_HSE_OFF);

	//配置PLL时钟，用内部HSI，也可以120MHz
    RCC_PLLConfig(RCC_PLLSource_HSE, PLLM, PLLN, PLLP, PLLQ);	//
    RCC_PLLCmd(ENABLE);  										//PLL时钟使能
    while((RCC->CR & RCC_CR_PLLRDY) == 0);						//等待PLL时钟准备好

	//一定要有，没有的话，后续无法执行程序了。此问题花费了一天时间
	FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_3WS;

	//配置并等待PLL作为SYSCLK=HCLK时钟源 120MHz
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
	while ((RCC->CFGR & (uint32_t)RCC_CFGR_SWS ) != RCC_CFGR_SWS_PLL){};	//可以没有，最好有

    RCC_HCLKConfig(RCC_SYSCLK_Div1); 			//内核 AHB = SYSCLK 不分频 120M
    RCC_PCLK1Config(RCC_HCLK_Div4);  			//外设 APB1=PCLK1 4分频 = 30M
    RCC_PCLK2Config(RCC_HCLK_Div2);  			//外设 APB2=PCLK2 2分频 = 60M	
	
	InitAllClk();		//IO及外设要用到的AHB1使能
	#else//外部晶振，8M

	#define PLLM 8		//16MHz/16=1
	#define PLLN 240	//1*240=240
	#define PLLP 2		//240/2=120 SYSCLK=HCLK
	#define PLLQ 5		//240/5=48  USB/SD
	RCC_HSEConfig(RCC_HSE_ON);
	#if 0
	    // 2. 等待外部晶振启动稳定
    if (RCC_WaitForHSEStartUp() == ERROR) {
        // 错误处理，外部晶振启动失败
        while (1) {
            // 持续等待或者闪灯指示错误
            
        }
    }
	#endif

	//配置PLL时钟，用内部HSI，也可以120MHz
    RCC_PLLConfig(RCC_PLLSource_HSE, PLLM, PLLN, PLLP, PLLQ);	//
    RCC_PLLCmd(ENABLE);  										//PLL时钟使能
    while((RCC->CR & RCC_CR_PLLRDY) == 0);						//等待PLL时钟准备好

	//一定要有，没有的话，后续无法执行程序了。此问题花费了一天时间
	FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_3WS;

	//配置并等待PLL作为SYSCLK=HCLK时钟源 120MHz
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
	while ((RCC->CFGR & (uint32_t)RCC_CFGR_SWS ) != RCC_CFGR_SWS_PLL){};	//可以没有，最好有

    RCC_HCLKConfig(RCC_SYSCLK_Div1); 			//内核 AHB = SYSCLK 不分频 120M
    RCC_PCLK1Config(RCC_HCLK_Div4);  			//外设 APB1=PCLK1 4分频 = 30M
    RCC_PCLK2Config(RCC_HCLK_Div2);  			//外设 APB2=PCLK2 2分频 = 60M	
	
	InitAllClk();		//IO及外设要用到的AHB1使能
	#endif
	
	
	//IO需要配置才能真正输出
	swgInitLamp();
}


//------------------------------------------------------------------------------
//(2)初始化系统指示灯，并校正Delay
//------------------------------------------------------------------------------
void swgInitLamp()
{
	GPIO_InitTypeDef GPIO_InitStructure;

	//AFIO->MAPR |= BIT26;	//PB4需要
	//GPIOX = LP_PORT;
	//GPIOX_LPIN = LP_PIN;	
	//swgPrt("type:\n");
	//ptb1('U');
	#if 0
	//PWR_BackupAccessCmd(ENABLE);	//???? 用不着 ??? 允许修改RTC 和后备寄存器 
	RCC_LSEConfig(RCC_LSE_OFF); 	//关闭外部低速外部时钟信号功能 后，PC13 PC14 PC15 才可以当普通IO用。
	#endif

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	//swgPrt("type: %d\n", LP_PORT->ODR);
	//while(1);
	//GPIOX_LP = &(LP_PORT->ODR);//这里取地址有问题，注释了就好了，暂且直接赋值
	GPIO_InitStructure.GPIO_Pin =	LP_PIN;  
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LP_PORT, &GPIO_InitStructure);	


		
	LAMP_ON;

	#if 0
	while(1)
	{
		LAMP_TOG;
		swgDelay1ms(500);
	}
	#endif
}


//------------------------------------------------------------------------------
//(3)其次初始化prt时钟，包括选择哪种prt方式
//------------------------------------------------------------------------------
void swgInitDebug(void)
{
	#if 1	
	//使用串口1
	swgpPtb = ptb1;				//挂接具体输出函数
	swgpScb = scb1;				//挂接具体输入函数
	swgInitUart1();
	#endif

	#if 0
	while(1)
	{
		//swgPtn("0123456789\n");
		swgDelay1ms(200);
		LAMP_TOG;
	}
	#endif
}


//------------------------------------------------------------------------------
//(4)初始化1ms发生一次的系统时钟。sysTick中断中占用了几个周期，效果不好，TMR1不能自动装载
//------------------------------------------------------------------------------
void swgInitOSCounter(void)
{
#if 1
	//INT16U psc=64000/2-1;	//只有0.5ms。用1ms会溢出
	INT16U psc=60000-1;		//只有0.5ms。用1ms会溢出 120 000 /2 = 60 000 （120M）
	INT16U arr=65536-1;		//本意是65536ms一直循环，这个一定用作循环

	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	#if 1	//TIM4
	TIM_DeInit(TIM4);
	//TIM4->CR2 |= 0x10;	//CNT_EN输出使能，而不是CEN(CR1中)，定时器使能。这个无所谓		
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE); 	//AHB1经过了4分频为30M，再倍频实际为60M 2024.05.10
	TIM_TimeBaseStructure.TIM_Period = arr; 
	TIM_TimeBaseStructure.TIM_Prescaler = psc; 
	//时钟分频因子 ，基本定时器没有，不用管
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV4;//0x0;
	//计数器计数模式，基本定时器只能向上计数，没有计数模式的设置
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	TIM_TimeBaseInit( TIM4, &TIM_TimeBaseStructure); // Time base configuration  
	
	TIM_ARRPreloadConfig(TIM4, ENABLE); 	//自动装载
	TIM_Cmd(TIM4, ENABLE); 
	#else	//TIM7
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM7, ENABLE); 
	TIM_DeInit(TIM7);
	//TIM7->CR2 |= 0x10;	//CNT_EN输出使能，而不是CEN(CR1中)，定时器使能。这个无所谓		
	TIM_TimeBaseStructure.TIM_Period = arr; 
	TIM_TimeBaseStructure.TIM_Prescaler = psc; 
	//时钟分频因子 ，基本定时器没有，不用管
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV4;//0x0;
	//计数器计数模式，基本定时器只能向上计数，没有计数模式的设置
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	TIM_TimeBaseInit(TIM7, &TIM_TimeBaseStructure); // Time base configuration  
	
	TIM_ARRPreloadConfig(TIM7, ENABLE); 	//自动装载
	TIM_Cmd(TIM7, ENABLE); 	
	#endif

#endif
}

void swgInitOsalClk(void)
{
	swgInitOSCounter();
}



