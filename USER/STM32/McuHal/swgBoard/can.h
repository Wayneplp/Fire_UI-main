#ifndef __CAN_H
#define __CAN_H

#define FIFO_LEN_TYPE INT8U

/* Includes ------------------------------------------------------------------*/

#include "swgGlobals.h"

void CAN1_Init(void);
void CAN2_Init(void);


/* 发送两个字节的数据*/

void can_tx1(u8 Data1,u8 Data2);
void can_tx2(u8 Data1,u8 Data2);


void can_tx1_std(uint32_t Id, uint8_t* data, uint8_t len);
void can_tx2_std(uint32_t Id, uint8_t* data, uint8_t len);				


void can_tx1_extend(uint32_t extId, uint8_t* data, uint8_t len);
void can_tx2_extend(uint32_t extId, uint8_t* data, uint8_t len);		////一共29位，前5位表示帧类型，6-13位表示ID号，F5 00表示发 00F5表示收

//can1
//查询传感器数值
void Query_Sensor(uint32_t ID, uint8_t* data);	//这里的ID号不是地址，而是设备ID

//向子板发送信息
void ziban_OUT(uint32_t ID,uint8_t* data);

//can2
//发送子模块输出信息
void Submodule(uint8_t data);


extern CanTxMsg TxMessage;

//============================================================================
//定义一个结构体数组用于存储所有探测器对应的值
typedef struct{
	uint8_t alive;				//检测是否在线标志，接收到can通信对应id号就置此位为1
	uint8_t faults;				//故障   0 正常； 1 灭火器启动 ；2 传感器故障；3 硬件故障；4 传感器正在初始化
	uint8_t warning;			//预警或报警 0，正常 ；1~3预警；4 报警
	uint8_t co_concentration;	//real=num*0.1 单位ppm
	uint8_t temp0;				//real=num-40
	uint8_t smoke_detected;		//0或1
	uint8_t smoke;				//real=0.001*num
	uint8_t temp1;				//real=num-40
	uint8_t temp2;				//real=num-40
	uint8_t temp3;				//real=num-40
	uint8_t temp4;				//real=num-40
	uint8_t H2;					//real=num*10  ppm
	uint8_t VOC;				//real=num*10 ppm

	uint8_t co_rise_alarm;             // 一氧化碳上升报警标志位
    uint8_t co_exceed_alarm;           // 一氧化碳超标标志位
    uint8_t smoke_exceed_alarm;        // 烟雾超标报警标志位
    uint8_t temp_rise_alarm;           // 温度上升报警标志位
    uint8_t temp_exceed_alarm;         // 温度超标报警标志位
    uint8_t H2_rise_alarm;           // H2上升报警标志位
    uint8_t H2_exceed_alarm;         // H2超标报警标志位
    
    uint8_t voc_rise_alarm;           // voc上升报警标志位
    uint8_t voc_exceed_alarm;         // voc超标报警标志位

	//报警等级  CO 烟雾 温度 氢气 VOC 
	uint8_t co_alarm_level; 
    uint8_t smoke_alarm_level;   
    uint8_t temp_alarm_level;       
    uint8_t H2_alarm_level;  
    uint8_t voc_alarm_level;        

	uint8_t sensor_enable_state;	//传感器启用状态 0-7bit依次是 CO 烟雾 temp0 temp1 temp2 temp3 temp4 h2 
	uint8_t sensor_enable_state_VOC;//VOC启用状态
	uint32_t sensor_state;
	
	uint8_t temp0_tmp;				//real=num-40
	uint8_t smoke_tmp;				//real=0.001*num
	uint8_t H2_tmp;					//real=num*10  ppm
	uint8_t VOC_tmp;				//real=num*10 ppm
	uint8_t co_concentration_tmp;	//real=num*0.1 单位ppm
}sensor_Params;


#if 0  //变化才上传需要的东西
typedef struct{
	uint8_t alive;
	uint8_t relay[2];
	uint8_t input[3];
	uint8_t relay_tmp[2];
	uint8_t input_tmp[3];
}ziban_Params;

#else
typedef struct{
	uint8_t alive;
	uint8_t relay[2];
	uint8_t input[3];
}ziban_Params;
#endif

extern sensor_Params all_sensor_params[];	//存储所有传感器数据//加入数组长度max_ID_num会出未定义错误
extern ziban_Params can_ziban_data[];


void can_ptn2(char *str);

//一个8字节数据帧扩展帧，需要135位0.54ms时间发送
#define can_Prt2(format, args...)	{sprintf(str,format, ##args);can_ptn2(str);}


//can_mail发送队列
//队列结点定义
typedef struct can_wait_Node{
	uint32_t ID;
	uint8_t data[8];
	uint8_t len;
}can_send_Node;
//队列定义
#define can_queue_maxsize 200
typedef struct can_wait_queue{
	uint8_t head;
	uint8_t tail;
	can_send_Node node[can_queue_maxsize];
	uint8_t len;
}can_send_queue;

void can_initQueue(can_send_queue *q);//队列初始化

void can1_Qtx(uint32_t ID,uint8_t* data,uint8_t len);//can1发送函数
void can2_Qtx(uint32_t ID,uint8_t* data,uint8_t len);//can2发送函数


extern can_send_queue can1_queue;
extern can_send_queue can2_queue;

extern int can2_mail;
BOOLEAN can1_dequeue(void);
BOOLEAN can2_dequeue(void);



#endif


