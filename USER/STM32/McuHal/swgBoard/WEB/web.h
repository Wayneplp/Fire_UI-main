#ifndef __WEB_H
#define __WEB_H
#include "swgGlobals.h"


void Lamp_web_send(void);

void sensor_data_send_can(void);


//主板外接所有探测器状况
void sensor_status_upload(void);

//子板数据上传
void sensor_2_send(uint8_t ID);

//传感器硬件状态及五种指数状态
void sensor_data_send(uint8_t ID);
//刷新实时数据显示
void sensor_state_data_send(uint8_t ID);

//五种3传感器，需要如果有数据需要立即上传
void sensor_warning_data_send(uint8_t ID);
void can2_web_upload(uint8_t cmd,uint8_t *data,uint8_t len,uint32_t EX_ID);

#endif
