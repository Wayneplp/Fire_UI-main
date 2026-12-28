#ifndef __DIWEN_H
#define __DIWEN_H

#include "stm32f2xx.h"
#include "swgStore.h"
#include "recode.h"

// 屏幕界面基址定义
#define SCREEN_PAGE1_BASE 0x1000
#define SCREEN_PAGE2_BASE 0x2000
#define SCREEN_PAGE3_BASE 0x3000
#define SCREEN_PAGE4_BASE 0x4000

// 界面编号宏定义
#define huozai_m    1  // 火灾报警界面 - warning_type
#define guzhang_m   2  // 故障记录界面 - fault_type
#define qiti_m      3  // 气体报警界面 - sensor_type
#define liandong_m  4  // 联动控制界面 - control_type

// 列偏移定义
#define SCREEN_COL_LEFT  0x00
#define SCREEN_COL_RIGHT 0x50

// 列编号宏定义
#define left_m      0
#define right_m     1

// 屏幕缓存大小计算
#define SCREEN_PAGES     4    // 4个页面
#define SCREEN_ROWS      6    // 每页6行
#define SCREEN_COLS      2    // 每行2列
#define BYTES_PER_CELL  32    // 每个单元格32字节

// 总缓存大小
#define SCREEN_BUFFER_SIZE (SCREEN_PAGES * SCREEN_ROWS * SCREEN_COLS * (BYTES_PER_CELL+6)+40)

// 界面操作标志
#define PAGE_ENTER_FLAG1  0x01  // 进入第1界面
#define PAGE_ENTER_FLAG2  0x02  // 进入第2界面
#define PAGE_ENTER_FLAG3  0x03  // 进入第3界面
#define PAGE_ENTER_FLAG4  0x04  // 进入第4界面

#define PAGE_UP_FLAG1     0x10  // 第1界面上翻
#define PAGE_UP_FLAG2     0x20  // 第2界面上翻
#define PAGE_UP_FLAG3     0x30  // 第3界面上翻
#define PAGE_UP_FLAG4     0x40  // 第4界面上翻

#define PAGE_DOWN_FLAG1   0x11  // 第1界面下翻
#define PAGE_DOWN_FLAG2   0x21  // 第2界面下翻
#define PAGE_DOWN_FLAG3   0x31  // 第3界面下翻
#define PAGE_DOWN_FLAG4   0x41  // 第4界面下翻
#define SCREEN_SAVE_FIRE_DELAY 0x07  // 内部操作标志，仅保存延时，不请求复位

// 屏幕缓存数组
extern uint8_t screen_buffer[SCREEN_BUFFER_SIZE];

// 全局变量声明
extern uint8_t screen_current_page;  // 当前屏幕页码
extern uint8_t screen_operation_flag;  // 屏幕操作标志
extern uint32_t global_dir;
// 函数声明
uint16_t get_screen_addr(uint8_t page, uint8_t row, uint8_t col);
void refresh_page(uint8_t page);
void refresh_all_pages(void);
void screen_send(void);
void screen_touch_task(void);


// 蜂鸣器控制函数声明
void BUZZER_Send(uint16_t value);
void BUZZER_On(uint8_t status);
void BUZZER_Check(void);
#if 0
void BUZZER_Off(void);
void BUZZER_Tog(void);
#endif

// 屏幕发送数据结构体
typedef struct {
    uint8_t buffer[SCREEN_BUFFER_SIZE];  // 发送缓冲区,按照之前的115200一次发送所有的界面的数据会出问题，但是现在好在一次只发送一个界面的数据了，DMA就能来得及发送
    uint16_t send_len;                   // 实际发送长度
}  screen_send_t;

// 全局发送结构体声明
extern screen_send_t screen_send_data;
extern uint32_t local_dir;

// 函数声明
void screen_DMA_add_byte(uint8_t data); //添加一个字节到发送缓冲区
void screen_DMA_add_data(uint8_t* data, uint16_t len); //添加一段数据到发送缓冲区
void screen_DMA_send(void); //发送数据

void send_to_diwen_1s(void);
void screen_reset_task(void);
void change_screen_page(uint8_t page);
void screen_task(uint32_t global_dir,uint8_t key_dir);
void screen_finger_task(uint8_t data1,uint8_t data2);
extern uint8_t arrows_dir[2];
#endif
