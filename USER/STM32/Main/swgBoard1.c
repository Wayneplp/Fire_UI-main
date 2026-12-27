#include "swgBoard1.h"

void swgInit1us(void)
{
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	//下述代码原来在STM32F205上(TIM4->CNT)每1ms增加1,满了归零会自动循环。现在要在407上改为初始化为每个(TIM4->CNT)增加1us的，这样(TIM4->CNT)每us增加1！！！！！！

	#if 0
	INT16U psc=84-1;				//
	INT16U arr=65536-1;				//
	#endif

	INT16U psc=60-1;				//
	INT32U arr=0xFFFFFFFF;			//(INT32U)(-1);		//
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	TIM_DeInit(TIM5);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE); 	//AHB1经过了4分频为30M，再倍频实际为60M 2024.05.10
	TIM_TimeBaseStructure.TIM_Period = arr; 
	TIM_TimeBaseStructure.TIM_Prescaler = psc; 
	//时钟分频因子 ，基本定时器没有，不用管
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;//0x0;
	//计数器计数模式，基本定时器只能向上计数，没有计数模式的设置
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	TIM_TimeBaseInit( TIM5, &TIM_TimeBaseStructure); // Time base configuration  
	
	TIM_ARRPreloadConfig(TIM5, ENABLE); 	//自动装载
	TIM_Cmd(TIM5, ENABLE); 
}

#if 0
const nrfx_timer_t TIMER_SEND   = NRFX_TIMER_INSTANCE(3);	//主循??
const nrfx_timer_t TIMER_SYNC   = NRFX_TIMER_INSTANCE(2);	//误差大时给主循环清一??
const nrfx_timer_t TIMER_OS  = NRFX_TIMER_INSTANCE(1);		//SYS时钟

#if !SYS_DWT
uint32_t get_timer_count(void)
{
	NRF_TIMER1->TASKS_CAPTURE[0] = 1;
	return NRF_TIMER1->CC[0];
}
#endif

#if 1
void swgInitOsTimer()
{
	#if SYS_DWT
	//DWT_Init();
    DEM_CR |= (1 << 24);     // 使能 DWT（设??DEMCR ??TRCENA 位）
    DWT_CYCCNT = 0;          // 计数器清零（可选）
    DWT_CTRL |= (1 << 0);    // 使能 CYCCNT（设??DWT_CTRL ??CYCCNTENA 位）	
	#else
	nrfx_timer_config_t timer_cfg = NRFX_TIMER_DEFAULT_CONFIG;	
	timer_cfg.frequency = NRF_TIMER_FREQ_1MHz;
	nrfx_timer_init(&TIMER_OS, &timer_cfg, NULL);

    // 启动定时器（开始计数）
    nrfx_timer_enable(&TIMER_OS);
	#endif
}
#else
void swgInitOsTimer()
{
	uint32_t err_code = NRF_SUCCESS;
	nrfx_timer_config_t timer_cfg = NRFX_TIMER_DEFAULT_CONFIG;	
	timer_cfg.frequency = NRF_TIMER_FREQ_1MHz;
	err_code = nrfx_timer_init(&TIMER_OS, &timer_cfg, NULL);
	APP_ERROR_CHECK(err_code);

    // 启动定时器（开始计数）
    nrfx_timer_enable(&TIMER_OS);
}
#endif

void clock_initialization()
{
    /* Start 16 MHz crystal oscillator */
	//启动16M晶振
    NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_HFCLKSTART    = 1;

    /* Wait for the external oscillator to start up */
	//等待晶振启动
    while (NRF_CLOCK->EVENTS_HFCLKSTARTED == 0)
    {
        // Do nothing.
    }

    /* Start low frequency crystal oscillator for app_timer(used by bsp)*/
	//开启低频晶振，估计??2768的那??
    NRF_CLOCK->LFCLKSRC            = (CLOCK_LFCLKSRC_SRC_Xtal << CLOCK_LFCLKSRC_SRC_Pos);
    NRF_CLOCK->EVENTS_LFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_LFCLKSTART    = 1;

    while (NRF_CLOCK->EVENTS_LFCLKSTARTED == 0)
    {
        // Do nothing.
    }
}
#endif

