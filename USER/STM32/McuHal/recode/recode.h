#ifndef __RECODE_H
#define __RECODE_H

#include "stm32f2xx.h"
#include "swgGlobals.h"
// 字符编码结构体
typedef struct {
    uint8_t bytes[6];  // 最多2个汉字(4字节)加结束符，预留6字节
    uint8_t len;       // 实际字节长度
} char_code_t;

// 字符编码数组
extern const char_code_t CHAR_CODES[];
extern const uint16_t CHAR_CODES_SIZE;

// 字符索引定义
enum {
    // 双字汉字
    guzhang_t = 0,        // "故障"
    jinggao_t,          // "警告"
    kongzhi_t,          // "控制"
    guanganqi_t,          // "传感"
    chufa_t,          // "触发"
    shuchu_t,           // "输出"
    wendu_t,            // "温度"
    yanwu_t,           // "烟雾"
    chuxian_t,          // "出现"
    xiaoshi_t,       // "消失"
    kaiqi_t,              // "开启"
    guanbi_t,             // "关闭"
    shijian_t,            // "时间"
    zhuangtai_t,          // "状态"
    
    // ASCII字符
    id_t,              // "ID"
    maohao_t,           // ":"
    xiegang_t,           // "/"
    kongge_t,           // " "
    huiche_t,         // "\n"
    hao_t,           // "号"

    tanceqi_t,           // "探测器"
    jingbao_t,           // "报警"
    yonghu_t,           // "用户"
    dianji_t,           // "点击"
    fuwei_t,           // "复位"
    zijian_t,           // "自检"
    xiaoyin_t,           // "消音"
    anjian_t,           // "按键"
    huoqing_t,           // "火情"
    cangnei_t,           // "仓内"
    zhuji_t,           // "主机"
    zhengchang_t,       // "正常"
    miehuoqi_t,         // "灭火器"
    qidong_t,           // "启动"
    yingjian_t,         // "硬件"
    chushihua_t,        // "初始化"

    // 数组大小
    CHAR_CODE_COUNT
};

#define MAX_STRING_LENGTH 50  // 全局数组最大长度

// 定义输出缓冲区长度
#define ASCII_BUFFER_LEN 14  // ASCII码缓冲区长度
#define GBK_BUFFER_LEN   22  // GBK码缓冲区长度

// 函数声明
uint8_t AppendCharCode(uint8_t index);//增加一个字符编码
void ClearStringBuffer(void);        // 清空全局数组
uint8_t GetCurrentLength(void);      // 获取当前数组已使用长度

// 全局变量声明
extern uint8_t time_buffer[MAX_STRING_LENGTH];
extern uint8_t time_buffer_length;
extern uint8_t gbk_buffer[MAX_STRING_LENGTH];
extern uint8_t gbk_buffer_length;


void parse_history_to_codes(history_unit* record);

// 在已有定义后添加
#define SCREEN_HEADER1 0x5A
#define SCREEN_HEADER2 0xA5
#define SCREEN_CMD     0x82

// 函数声明
void send_to_screen(uint16_t addr, uint8_t* data);
void send_to_screen_not_str(uint16_t addr, uint8_t* data, uint8_t len);

#endif
