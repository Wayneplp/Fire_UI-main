#include "relay.h"
#include "adc.h"
#include "can.h"
#include "web.h"
#include "swgTime.h"

#include "iap_interface.h"
#include "iap.h"
#include "timer.h"
#include "ConfigModuleNoBlock.h"

//#################################################################################################
//此系统为上海大学高守玮老师编写的swgOS操作系统，只在课题组内部使用，不得外传。不要改变系统函数名！
//2024.09.03 For STM32F205RF
//#################################################################################################

/*
5.17 中断里将探测器故障的初始化类型屏蔽了


*/

//4g模块隔离芯片地没有接通

//主板10个继电器输出，子板2个输出
//主板8个输入来自灯按键板，子板3个输入
//调用relay_control 4-13位，两个字节
// extern  uint8_t data_u1[3];	//存储web发来的3个字节按键信息
//依次是|  空7    子板2|||子板1 控4-1 阀11-9|||阀8-1|


//1.22 将alive设置成0-20
//		每次收到新的探测器会更新在线列表
//		屏蔽了故障触发信号的情况

#include "swgPrt1.h"


void testPrt(void);

void STM32F205_ReadUID()
{
		swgPrt("\n==========\n");
		swgPrt("%x\t",* ( uint32_t * ) ( 0x1fff7a10 ));
		swgPrt("\n==========\n");
}



// int len=0;



int main(void)
{	
	SCB->VTOR = FLASH_BASE | FLASH_APP1_ADDR;//????????
	
	swgDisInt; 					//?????,??????
	swgInitInt();				//????,??????
	swgInitSys();				//CPU硬件、灯、prt、系统

	swgInitBoard();				//先初始化整个硬件电路板
	//swgEnInt;   
	swgDelay1s(1);		//充分接收can报文并排除初始化干扰
	swgPrt("swgInitBoard\n");
	
	swgTimeInit();			//初始化时间和历史记录
	//打印固件信息
	swgPrt("\r\n\r\n*********开始运行用户程序*********\r\n");
	swgPrt("LOCAL:lab,LOCAL:88探测器，LOCAL:4探测器 本机imei:%d\n",* ( uint32_t * ) ( 0x1fff7a10 ));
	swgPrt("硬件版本号：%d\r\n",iap_interface_get_hardware_version());
	swgPrt("设备型号:%s\r\n",DeviceModel);
	swgPrt("固件版本:%s\r\n",FirmwareVersion);
//	timer2_config();
	uart_init(0,0);
	IAPInfoPathInit();//解析info.txt文件的地址  
	
	//把以下函数放到感觉用户程序运行没有问题的地方执行下
	IAPUpdateDispose();//处理更新状态变量
	swgPrt("start\r\n");
	ConfigModuleNoBlockCaseValue=2;//直接执行AT,第一次执行配置命令不需要复位

	
	while(1){//软件上重新读取flash得到绑定关系
		InitStarting();				//等待勾选完成启动
		swgDelay1s(1);
		swgPrt("start swgOS\n\n");
		
		LED_task_send(0);
//		set_manual_mode_signal();
		swgPrt("\n--------main-version-------------------\n");
		iap_printf("IP%s\n", all_BL_default_config.data_communicate_addr);
		iap_printf("PORT%hu\n", all_BL_default_config.data_communicate_port);
		swgPrt("Ver: %s %s\n",__TIME__,__DATE__);	
		swgPrt("Firmware version number %s\n",sys_version_info);
		swgPrt("\n---------------------------------------\n");
		
		swgStartOS();				//OS开始，不会再返回
		}
}				

