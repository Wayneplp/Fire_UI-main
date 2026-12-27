#include "web.h"
#include "swgGlobals.h"

//接收来自web的控制按钮信息
//分为阀控制按钮 子板控制按钮 阀门开关




//发送两个传感器的数据，报警灯数据
float sensor_2[5]={0};				//传感器2数据
uint8_t Lamp_web1=0x0;				//灯和按键板对应的按键信息
uint8_t Lamp_web2=0x0;				//子板对应的输入信息


void can2_web_upload(uint8_t cmd,uint8_t *data,uint8_t len,uint32_t EX_ID){
	//cmd=0x01上传探测器信息
	//cmd=0x02上传子板信息
	//cmd=0x03上传主板所有探测器信息
	//cmd=0x10上传历史记录信息
	uint32_t ID=(cmd<<24)|(GetBoardId()<<16)|(0xF5<<8)|EX_ID;		//+优先级高于<<
	can2_Qtx(ID,data,len);

}


//主板外接所有探测器状况
void sensor_status_upload(){
	zhuban_status[7]=get_auto_mode_signal();
	can2_web_upload(0x01,zhuban_status,8,0x0);
}

//子板数据上传
void sensor_2_send(uint8_t ID){
	uint8_t data[8]={0};
	data[0]=can_ziban_data[ID].alive;
	data[1]=can_ziban_data[ID].relay[0];
	data[2]=can_ziban_data[ID].relay[1];
	data[3]=can_ziban_data[ID].input[0];
	data[4]=can_ziban_data[ID].input[1];
	data[5]=can_ziban_data[ID].input[2];
	can2_web_upload(0x02,data,8,ID);
}

//传感器硬件状态及五种指数状态
void sensor_data_send(uint8_t ID){
	uint8_t data[8]={0};
	data[0]=all_sensor_params[ID].alive;
	data[1]=all_sensor_params[ID].faults;
	data[2]=all_sensor_params[ID].warning;
	data[3]=all_sensor_params[ID].co_alarm_level;
	data[4]=all_sensor_params[ID].smoke_alarm_level;
	data[5]=all_sensor_params[ID].temp_alarm_level;
	data[6]=all_sensor_params[ID].voc_alarm_level;
	data[7]=all_sensor_params[ID].H2_alarm_level;
	//can2_sensor_data(data,8,ID);
	can2_web_upload(0x03,data,8,ID);//
}
//刷新实时数据显示
void sensor_state_data_send(uint8_t ID){
	uint8_t data[8]={0};
	data[0]=all_sensor_params[ID].sensor_enable_state;
	data[1]=all_sensor_params[ID].sensor_enable_state_VOC;
	data[2]=all_sensor_params[ID].temp0;
	data[3]=all_sensor_params[ID].co_concentration;
	data[4]=all_sensor_params[ID].smoke;
	data[5]=all_sensor_params[ID].H2;
	data[6]=all_sensor_params[ID].VOC;
	data[7]=0;
	can2_web_upload(0x04,data,8,ID);//
}

//五种3传感器，需要如果有数据需要立即上传
void sensor_warning_data_send(uint8_t ID){
	uint8_t data[8]={0};
	data[0]=all_sensor_params[ID].temp_rise_alarm;
	data[1]=all_sensor_params[ID].temp_exceed_alarm;
	data[2]=all_sensor_params[ID].smoke_detected;
	data[3]=all_sensor_params[ID].smoke_exceed_alarm;
	data[4]=all_sensor_params[ID].co_rise_alarm;
	data[5]=all_sensor_params[ID].co_exceed_alarm;
	data[6]=all_sensor_params[ID].H2_rise_alarm<<4|all_sensor_params[ID].H2_exceed_alarm;
	data[7]=all_sensor_params[ID].voc_rise_alarm<<4|all_sensor_params[ID].voc_exceed_alarm;
	can2_web_upload(0x05,data,8,ID);//
}

void Lamp_web_send(){
	swgPrt("L %d %d\n",Lamp_web1,Lamp_web2);
	//swgPrt("L %d %d\n",1,4);
}


uint8_t sensor_can[5]={1,1,1,1,1};				//传感器1数据

void sensor_data_send_can(){
	
	#if 1
	can_Prt2("S1 %d %d %d %d %d\n",all_sensor_params[6].temp0,all_sensor_params[6].co_concentration,all_sensor_params[6].smoke,all_sensor_params[6].H2,all_sensor_params[6].VOC);
	can_Prt2("S2 %d %d %d %d %d\n",all_sensor_params[2].temp0,all_sensor_params[2].co_concentration,all_sensor_params[2].smoke,all_sensor_params[2].H2,all_sensor_params[2].VOC);
	#endif
}

