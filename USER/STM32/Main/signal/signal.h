#ifndef __SIGNAL_H__
#define __SIGNAL_H__

#include "stdint.h"
#include "swgGlobals.h"

extern uint8_t can_err;
extern uint8_t sensor_fire_signal;//传感器火灾报警
extern uint8_t sensor_gas_signal;//传感器可燃气体报警
extern uint8_t manual_alarm_signal;//手动报警
extern uint8_t global_alarm_signal;  // 用于表示系统中存在任何类型的报警
extern uint8_t global_fire_signal;   // 用于表示系统中存在火灾报警
extern uint8_t global_fault_signal;  // 用于表示系统中存在故障  

// 紧急启动和停止信号量
extern uint8_t emergency_start_signal;  // 紧急启动信号量
extern uint8_t emergency_stop_signal;   // 紧急停止信号量

// 自动/手动模式信号量
extern uint8_t auto_mode_signal;  // 自动模式信号量，1表示自动模式，0表示手动模式

// 声光报警器启用状态
extern uint8_t sound_light_enable;  // 声光报警器启用状态，1表示启用，0表示禁用

// 火灾延时启动标志位
extern uint8_t fire_delay_started;  // 火灾延时启动标志位，1表示延时已启动，0表示未启动
extern uint8_t fire_extinguisher_start;// 灭火器启动标志位，1表示启动，0表示未启动
// can总线错误信号量
extern uint8_t can1_err_signal;
extern uint8_t can2_err_signal;

extern uint8_t main_power_flag;
extern uint8_t battery_fault_flag;

void update_global_signals(void);           //更新总信号量
uint8_t get_global_alarm_signal(void);      //获取总报警信号量
uint8_t get_global_fire_signal(void);       //获取总火灾信号量
uint8_t get_global_fault_signal(void);      //获取总故障信号量
void clear_global_alarm_signal(void);       //清除总报警信号量
void clear_global_fault_signal(void);       //清除总故障信号量

// 紧急启动和停止信号量相关函数
void set_emergency_start_signal(void);      //设置紧急启动信号量
void set_emergency_stop_signal(void);       //设置紧急停止信号量
void clear_emergency_start_stop_signal(void); //清除紧急启动和停止信号量
uint8_t get_emergency_start_signal(void);   //获取紧急启动信号量
uint8_t get_emergency_stop_signal(void);    //获取紧急停止信号量

// 自动/手动模式信号量相关函数
void toggle_auto_mode_signal(void);         //切换自动/手动模式
uint8_t get_auto_mode_signal(void);         //获取当前模式（1:自动，0:手动）
void set_manual_mode_signal(void);         //设置手动模式

// 手动报警信号量相关函数
void set_manual_alarm_signal(void);         //设置手动报警信号量
uint8_t get_manual_alarm_signal(void);     //获取手动报警信号量
void clear_manual_alarm_signal(void);     //清除手动报警信号量

// 声光报警器启用状态相关函数
void enable_sound_light(void);             //启用声光报警器
void disable_sound_light(void);            //禁用声光报警器
void toggle_sound_light(void);             //切换声光报警器状态
uint8_t get_sound_light_status(void);      //获取声光报警器状态

// 按键信号量定义
extern uint32_t key_signal;  // 按键信号量，低8位对应8个按键，BIT8对应AD口输入改成的按钮

/**
 * @brief 探测器报警情况结构体
 * 用于存储探测器的五种传感器报警情况
 */
typedef struct {
    uint8_t temp_alarm;    // 温度报警标志
    uint8_t co_alarm;      // 一氧化碳报警标志
    uint8_t smoke_alarm;   // 烟雾报警标志
    uint8_t h2_alarm;      // 氢气报警标志
    uint8_t voc_alarm;     // VOC报警标志
} detector_alarm_t;

// 探测器报警情况数组，用于存储所有探测器的报警状态
extern detector_alarm_t detector_alarms[200];

// 继电器状态更新函数
void update_relay_state(void);

// 服务器指令相关变量   
extern char server_cmd_content[100];  // 服务器下发的指令具体内容
extern uint8_t server_cmd_signal;  // 服务器指令信号量

void process_server_cmd(void);

// 火灾延时启动标志位相关函数
void set_fire_delay_started(void);      // 设置火灾延时启动标志位
void clear_fire_delay_started(void);    // 清除火灾延时启动标志位
uint8_t get_fire_delay_started(void);   // 获取火灾延时启动标志位状态
uint8_t fire_delay_elapsed(void);

// 灭火器启动标志位相关函数
void set_fire_extinguisher_start(void);
void clear_fire_extinguisher_start(void);
uint8_t get_fire_extinguisher_start(void);

// 系统复位信号量相关函数
void set_reset_system_signal(void);
void clear_reset_system_signal(void);
uint8_t get_reset_system_signal(void);

extern uint8_t zhuban_key_status[8];//仓内主机按键状态


extern volatile uint8_t web_signal_fire;
void cancel_remote_fire_request(void);

#endif

