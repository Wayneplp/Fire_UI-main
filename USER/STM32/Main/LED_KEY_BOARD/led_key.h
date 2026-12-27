#ifndef __LED_KEY_H
#define __LED_KEY_H

#include"swgGlobals.h"

// LED状态枚举
typedef enum {
    LED_FAULT = 0,           // 故障
    LED_GAS_ALARM,          // 可燃气体报警
    LED_SELF_CHECK,          // 自检
    LED_SYSTEM_FAULT,        // 系统故障
    LED_SOUND_LIGHT_START,   // 声光启动
    LED_SOUND_LIGHT_FAULT,   // 声光故障
    LED_MUTE,                // 消音指示
    LED_MAIN_POWER,          // 主电工作
    LED_BACKUP_POWER,        // 备电工作
    LED_POWER_FAULT,         // 电源故障
    LED_FIRE                 // 火警
} LED_Type;

// 按键标志位枚举
typedef enum {
    KEY_CONFIRM = 0,     // 确定键 0x01
    KEY_RESET,           // 复位键 0x02
    KEY_MUTE,           // 消音键 0x04
    KEY_SELF_CHECK,     // 自检键 0x08
    KEY_UP,             // 上键 0x10
    KEY_DOWN            // 下键 0x20
} KEY_Type;

// LED控制函数声明
void LED_On(LED_Type led);
void LED_Off(LED_Type led);
void LED_Tog(LED_Type led);
void LED_task_send(uint16_t message);
uint8_t LED_IsOn(LED_Type led);
// 按键标志位控制函数声明
void KEY_SetFlag(KEY_Type key);
void KEY_ClearFlag(KEY_Type key);
uint8_t KEY_GetFlag(KEY_Type key);

// 按键检测函数声明
void KEY_Check(void);
// void self_check_task(void);
BOOLEAN self_check_task(void);
extern uint8_t screen_current_page_temp;//用于存储当前在哪一页，便于薄膜按键控制
extern uint16_t Lamp_message;
extern uint32_t Key_flags;

extern uint8_t KEY_screen_dir;

#endif /* __LED_H */

