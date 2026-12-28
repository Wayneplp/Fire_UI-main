#ifndef __RELAY_CONTROL_h
#define __RELAY_CONTROL_h

#include "stm32f2xx.h"
#include "swgGlobals.h"

//各种类型数量
#define 	state_max 	3		//状况类型
#define		can_max		10		//can信息类型
#define		input_max	1024	//输入类型


extern const uint16_t output_select[state_max][can_max][input_max];
uint16_t access_out_select(u8 state,u8 can_data,u8 input_data);

void relay_control(uint16_t relay_state);
void readkey(void);
uint8_t emergency_start_keys(uint8_t *released);
void request_ziban_emergency(unsigned key);
void clear_ziban_emergency(unsigned id);

//BOOLEAN checkKey(void);
extern uint16_t relay_state;

extern INT8U fKey;
//extern INT8U valKey;


//关于输入和输出的任意绑定
//	1级  	|	2级			|	3级			|
//	界面		|	任一触发		|	多个触发		|
typedef struct{
	uint8_t Is_auto;//自动0或手动1
	uint8_t web;	//网页控制
	uint8_t l2_cnt;	//2级触发数量
	uint8_t	l3_cnt;	//3级触发数量
	uint8_t threshold;//3级阈值
	uint8_t Is_opened;//记录继电器是否开启
}OUT_Config;

typedef struct{//数组内部存储对应输出的编号
	uint8_t l1_relay[10];
	uint8_t l2_relay[10];
	uint8_t l3_relay[10];
	uint8_t cnt1;//记录网页触发
	uint8_t cnt2;//记录有多少个相关输出关系
	uint8_t cnt3;//记录有多少个相关输出关系
	uint8_t IS_trig;//记录是否已触发
}IN_Mapping;

#define l1_base	0
#define l2_base	0
#define l3_base	10

#define max_out 100			//输出种类限定为max_out个
#define main_OUT_base 1		//主板输出ID起始
#define ziban_OUT_base 11	//子板输出ID起始，（实际从11开始向后排，一个子板占用两个输出）

#define web_IN_base 0		//网页输入ID起始
#define web_IN_num	32

#define main_IN_base 32		//主板输入ID起始
#define main_IN_num	8

#define sensor_IN_base 100	//五合一输入ID起始
#define sensor_IN_num	200

#define ziban_IN_base 300	//子板输入ID起始
#define ziban_IN_num  200

extern OUT_Config out_configs[];
extern IN_Mapping trig_maps[];


//=======任意绑定==============
//初始化数组
//||================|===================================||
//||   \trigID		|				|					||
//||    \			|	0~31号		|	32~max_trig-1	||	
//|| outID	\		|	留给网页		|	留给其他			||	
//||----------------|---------------|-------------------||
//||	  输出ID		|l1所有相关输出	|	l2所有相关输出ID			||
//||（0~l_max_num-1)	|的ID			|					||
//||----------------|---------------|-------------------||
//||	l_max_num~	|				|					||
//||2l_max_num-1	|		空		|	l3所有相关输出ID|		|
//||-===============|===================================||
//||threshold		|	1-max_out

// 备注：j=0可以，代表的是存储空间，出现0就表示已经没有后续，所以不要出现ID为0的输出（行为0或者列为0没关系，但是一定不要有为0的元素）
//行可以相应减少到每个输出对应的最大触发条件数
void Init_out_trig(void);
//根据网页控制信息设置输出是否自动
void web_control_lock(uint8_t ID,uint8_t data);
//判断来自网页的触发信息，后期可以根据ID号将网页控制和2、3级触发条件分区
void web_trig(uint8_t ID,uint8_t data);

//通过trig更新输出的2级，3级触发数量

void set_trig(uint32_t ID);

void clr_trig(uint32_t ID);

//更新输出开启状况
void OUT_judge(void);
//输出执行
uint8_t ziban_output_allowed(unsigned id, unsigned channel);
void OUT_execute(void);

// Add with other function declarations
uint8_t CheckArrayFlashValid(uint32_t address);


#endif

