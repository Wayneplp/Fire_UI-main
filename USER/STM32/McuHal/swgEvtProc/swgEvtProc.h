#ifndef _swgEVTPROC_H
#define _swgEVTPROC_H

#include "swgGlobals.h"

void swg1msProc(void);	
void swg10msProc(void);	
void swg50msProc(void);
void swg100msProc(void);
void swg1sProc(void);
void swg10sProc(void);

/**
 * @brief 5分钟定时处理函数
 * @details 每5分钟执行一次，主要用于历史记录的Flash存储
 */
void swg5minProc(void);

#if 0
#define MAX_ID_NUM			252
#define MAX_ID_extern		200//外接传感器模块最多200个			1-200号
							//relay共10个
#define MAX_ID_ziban	252//子板id范围211至252
#define MIN_ID_ziban	210		//211-252号
#define MAX_ziban_num	42
#endif
#define Extern_ID_num	200		//外接传感器数量
// #define Extern_ID_num	all_default_config.detector_default_num		//外接传感器数量
#define ziban_ID_num	40	//分区地址为 1..40，以地址索引的数组须保留 0 号槽

extern uint16_t MAX_TEMP;
extern uint16_t MAX_CO;
extern uint16_t MAX_H2;
extern uint16_t MAX_SMOKE;
extern uint16_t MAX_VOC;



enum
{
	F_PCCmdOk=0,
	F_Task1,
	F_Task2,
	F_Task3,
	F_T5160Arr1,
	BIND_CMD_OK,
	CMD_FLAG,
	BIND_RESET,
	self_check_flag,
	reset_key_flag,
	silent_flag,
	extern_selected,// 开机勾选模块等待标志位
	TEMP_EXCEEDED,
	CO_EXCEEDED,
	H2_EXCEEDED,
	SMOKE_EXCEEDED,
	VOC_EXCEEDED,

	ziban_input1_flag,
	ziban_input2_flag,
	ziban_input3_flag,

	touch_monitor,		//触摸屏接收标志位

	web_received_flag,	//屏幕接收完成标志位


	flash_write_flag,
	save_history_log_to_flash,//正在将历史记录写入flash
	_4G_RECONNECT_FLAG,
	print_wait_flash_flag  //打印机等待flash写入完成标志位
	
};//各个标志位

extern uint8_t data_u4[];//串口4收到的关于小屏的信息
extern uint8_t data_u4_send[];//串口4准备发送的信息
extern uint8_t data_u1[];	

extern uint8_t zhuban_status[];//主板用于上传所有探测器及子板状态的数组

BOOLEAN swgTest(void);

extern uint8_t ziban_warning_num;
void ziban_receive_inputs(uint8_t id, const uint8_t *inputs);
void ziban_repeat_active_alarms(uint8_t id);
void warning_message_task(void);	//处理外接传感器报警信息以及子板输入作为trig

//------------------------------------------------------------------------------

#endif

