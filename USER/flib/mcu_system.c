#include "mcu_system.h"
#include "swgGlobals.h"

#if 1 //是否打印日志
#define debug_printf printf
#else
#define debug_printf(...)
#endif

/*复位芯片*/
void mcu_system_reset(void)
{
  __disable_fault_irq();   
	NVIC_SystemReset();
}


uint32_t idAddr[]={
	0x1FFFF7AC,/*STM32F0唯一ID起始地址*/
	0x1FFFF7E8,/*STM32F1唯一ID起始地址*/
	0x1FFF7A10,/*STM32F2唯一ID起始地址*/
	0x1FFFF7AC,/*STM32F3唯一ID起始地址*/
	0x1FFF7A10,/*STM32F4唯一ID起始地址*/
	0x1FF0F420,/*STM32F7唯一ID起始地址*/
	0x1FF80050,/*STM32L0唯一ID起始地址*/
	0x1FF80050,/*STM32L1唯一ID起始地址*/
	0x1FFF7590,/*STM32L4唯一ID起始地址*/
	0x1FF0F420 /*STM32H7唯一ID起始地址*/
}; 

/*获取MCU唯一ID*/
void mcu_system_get_id(uint32_t *MCUID,char AddrID)
{
	if(MCUID!=NULL)
	{
		MCUID[0]=*(uint32_t*)(idAddr[AddrID]);
		MCUID[1]=*(uint32_t*)(idAddr[AddrID]+4);
		MCUID[2]=*(uint32_t*)(idAddr[AddrID]+8);
		debug_printf("mcu_system_get_id: %X-%X-%X\r\n",MCUID[0],MCUID[1],MCUID[2]);   
	}
}

