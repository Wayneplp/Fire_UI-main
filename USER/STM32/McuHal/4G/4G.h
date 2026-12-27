#ifndef __4G_H
#define __4G_H

#include "cJSON.h"
#include "swgGlobals.h"

void json_queue_init(void);
uint8_t json_enqueue(char *str);
uint8_t json_dequeue(void);
extern int rssi;
extern char connect_4G_cmd[200];

// JSON数据处理函数
void getJsonData_updata(void);              // 设备上送运行数据
void getJsonData_PC(void);                  // 仓内主机(主板)上传运行数据
void getJsonData_sensor(uint8_t ID);        // 外接传感器上传运行数据
void getJsonData_ziban(uint8_t ID);        // 子板运行数据
void getJsonData_journal(void);             // 设备上送日志
void getJsonData_setok(void);               // 配置响应报文
void getJsonData_setfail(void);               // 配置响应报文
void getJsonData_firmwareok(void);          // 固件升级响应报文
void getJsonData_emergency(uint8_t cmd,uint16_t value);          // 紧急事件报文

BOOLEAN module_4G_reconnect(void);          // 4G模块重连
BOOLEAN send_4G_task_PC(void);                 // 4G模块发送任务_PC
BOOLEAN send_4G_task_PC_emergency(void);                 // 4G模块发送任务_PC 紧急
BOOLEAN send_4G_task_update(void);                 // 4G模块发送任务_更新
BOOLEAN send_4G_task_ziban(void);                 // 4G模块发送任务_子板
BOOLEAN send_4G_task_ziban_emergency(void);       // 4G模块发送任务_子板 紧急
BOOLEAN send_4G_task_sensor(void);                 // 4G模块发送任务_传感器
BOOLEAN send_4G_task_sensor_emergency(void);                 // 4G模块发送任务_传感器 紧急

enum{
    fire_4G = 1,
    gass_warning_4G = 2,
    faults_4G = 3,
    reset_4G = 4,
    selfcheck_4G = 5,
    isauto_4G = 6,
    emergency_start_4G = 7,
    emergency_stop_4G = 8,
    manual_alarm_4G = 9,
};

#endif /* __4G_H */
