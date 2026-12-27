#include "recode.h"

// 字符编码数组定义
const char_code_t CHAR_CODES[] = {
    // 双字汉字 (GBK编码)
    {{0xB9, 0xCA, 0xD5, 0xCF, 0x00, 0x00}, 4},  // 0: "故障"
    {{0xBE, 0xAF, 0xB8, 0xE6, 0x00, 0x00}, 4},  // 1: "警告"
    {{0xBF, 0xD8, 0xD6, 0xC6, 0x00, 0x00}, 4},  // 2: "控制"
    {{0xB4, 0xAB, 0xB8, 0xD0, 0x00, 0x00}, 4},  // 3: "传感"
    {{0xB4, 0xA5, 0xB7, 0xA2, 0x00, 0x00}, 4},  // 4: "触发"
    {{0xCA, 0xE4, 0xB3, 0xF6, 0x00, 0x00}, 4},  // 5: "输出"
    {{0xCE, 0xC2, 0xB6, 0xC8, 0x00, 0x00}, 4},  // 6: "温度"
    {{0xD1, 0xCC, 0xCE, 0xED, 0x00, 0x00}, 4},  // 7: "烟雾"
    {{0xB3, 0xF6, 0xCF, 0xD6, 0x00, 0x00}, 4},  // 8: "出现"
    {{0xCF, 0xFB, 0xCA, 0xA7, 0x00, 0x00}, 4},  // 9: "消失"
    {{0xBF, 0xAA, 0xC6, 0xF4, 0x00, 0x00}, 4},  // 10: "开启"
    {{0xB9, 0xD8, 0xB1, 0xD5, 0x00, 0x00}, 4},  // 11: "关闭"
    {{0xCA, 0xB1, 0xBC, 0xE4, 0x00, 0x00}, 4},  // 12: "时间"
    {{0xD7, 0xB4, 0xCC, 0xAC, 0x00, 0x00}, 4},  // 13: "状态"
    
    // ASCII字符
    {{0x49, 0x44, 0x00, 0x00, 0x00, 0x00}, 2},  // 14: "ID"
    {{0x3A, 0x00, 0x00, 0x00, 0x00, 0x00}, 1},  // 15: ":"
    {{0x2F, 0x00, 0x00, 0x00, 0x00, 0x00}, 1},  // 16: "/"
    {{0x20, 0x00, 0x00, 0x00, 0x00, 0x00}, 1},  // 17: " "
    {{0x0A, 0x00, 0x00, 0x00, 0x00, 0x00}, 1},  // 18: "\n"
    {{0xBA, 0xC5, 0x00, 0x00, 0x00, 0x00}, 2},  // 19: "号"
    {{0xCC, 0xBD, 0xB2, 0xE2, 0xC6, 0xF7}, 6},  // 20: "探测器"
    {{0xBE, 0xAF, 0xB1, 0xA8, 0x00, 0x00}, 4},  // 21: "警报"
    {{0xD3, 0xC3, 0xBB, 0xA7, 0x00, 0x00}, 4},  // 22: "用户"
    {{0xB5, 0xE3, 0xBB, 0xF7, 0x00, 0x00}, 4},  // 23: "点击"
    {{0xB8, 0xB4, 0xCE, 0xBB, 0x00, 0x00}, 4},  // 24: "复位"
    {{0xD7, 0xD4, 0xBC, 0xEC, 0x00, 0x00}, 4},  // 25: "自检"
    {{0xCF, 0xFB, 0xD2, 0xF4, 0x00, 0x00}, 4},  // 26: "消音"
    {{0xB0, 0xB4, 0xBC, 0xFC, 0x00, 0x00}, 4},  // 27: "按键"
    {{0xBB, 0xF0, 0xC7, 0xE9, 0x00, 0x00}, 4},  // 28: "火情" 
    {{0xB2, 0xD6, 0xC4, 0xDA, 0x00, 0x00}, 4},  // 29: "仓内"
    {{0xD6, 0xF7, 0xBB, 0xFA, 0x00, 0x00}, 4},  // 30: "主机"
    {{0xD5, 0xFD, 0xB3, 0xA3, 0x00, 0x00}, 4},  // 31: "正常"
    {{0xC3, 0xF0, 0xBB, 0xF0, 0xC6, 0xF7}, 6},  // 32: "灭火器"
    {{0xC6, 0xF4, 0xB6, 0xAF, 0x00, 0x00}, 4},  // 33: "启动"
    {{0xD3, 0xB2, 0xBC, 0xFE, 0x00, 0x00}, 4},  // 34: "硬件"
    {{0xB3, 0xF5, 0xCA, 0xBC, 0xBB, 0xAF}, 6},  // 35: "初始化"
};

// 数组大小
const uint16_t CHAR_CODES_SIZE = sizeof(CHAR_CODES) / sizeof(CHAR_CODES[0]);

// 全局变量定义
uint8_t time_buffer[MAX_STRING_LENGTH] = {0};  // 存储字节串的数组
uint8_t time_buffer_length = 0;                      // 当前数组已使用长度

uint8_t gbk_buffer[MAX_STRING_LENGTH] = {0};  // 存储字节串的数组
uint8_t gbk_buffer_length = 0;                      // 当前数组已使用长度


/**
 * @brief 向全局数组添加指定索引的字符编码
 * @param index: 字符索引
 * @return 1:成功 0:失败(溢出或索引无效)
 */
uint8_t AppendCharCode(uint8_t index)
{
    // 检查索引是否有效
    if(index >= CHAR_CODE_COUNT) {
        return 0;
    }
    
    // 检查是否会溢出
    if(time_buffer_length + CHAR_CODES[index].len > MAX_STRING_LENGTH) {
        return 0;
    }
    
    // 复制字节串
    for(uint8_t i = 0; i < CHAR_CODES[index].len; i++) {
        time_buffer[time_buffer_length + i] = CHAR_CODES[index].bytes[i];
    }
    
    // 更新长度
    time_buffer_length += CHAR_CODES[index].len;
    
    return 1;
}

/**
 * @brief 清空字符串缓冲区
 */
void ClearStringBuffer(void)
{
    time_buffer_length = 0;
    for(uint8_t i = 0; i < MAX_STRING_LENGTH; i++) {
        time_buffer[i] = 0;
    }
}

/**
 * @brief 获取当前缓冲区使用长度
 * @return 当前使用的字节数
 */
uint8_t GetCurrentLength(void)
{
    return time_buffer_length;
}
//迪文屏专用
void add_gbk_code(uint8_t index) {
    memcpy(&gbk_buffer[gbk_buffer_length], &CHAR_CODES[index].bytes, CHAR_CODES[index].len);
    gbk_buffer_length += CHAR_CODES[index].len;
}

void parse_history_to_codes(history_unit* record) {
    uint8_t* ASCII_BIT = time_buffer; 
    uint8_t* GBK_BIT = gbk_buffer;
    uint16_t year;
    uint8_t month, day, hour, minute, second;
    uint8_t ascii_pos = 0;
    gbk_buffer_length = 0;
    
    // 1. 清空输出缓冲区
    memset(ASCII_BIT, 0, ASCII_BUFFER_LEN);
    memset(GBK_BIT, 0, GBK_BUFFER_LEN);
    
    // 2. 转换时间戳
    swgTimestampToTime(record->timestamp, &year, &month, &day, &hour, &minute, &second);
    
    // // 3. 添加ASCII时间信息
    sprintf((char*)ASCII_BIT, "%02d/%02d/%02d %02d:%02d", year-2000, month, day, hour, minute);
    ascii_pos = strlen((char*)ASCII_BIT);
    
    // 4. 添加ID信息到GBK
    switch(record->source) {
        case fault_type:
            // 故障类型ID处理
            if(record->ID==41&&record->data[0]==41){
                switch(record->data[1]){
                    case 41:
                        sprintf((char*)gbk_buffer,"主电故障\n");
                        break;
                    case 40:
                        sprintf((char*)gbk_buffer,"恢复主电工作\n");
                        break;
                    case 42:
                        sprintf((char*)gbk_buffer,"备电故障\n");
                        break;
                }
                break;                
            }
            if(record->ID <= 200&&record->data[0]==0) {
                // 根据data[1]判断故障类型
                switch(record->data[1]) {
                    case 0:
                        sprintf((char*)gbk_buffer, "探测器%d号正常", record->ID);
                        break;
                    case 1:
                        sprintf((char*)gbk_buffer, "探测器%d灭火启动", record->ID);
                        break;
                    case 2:
                        sprintf((char*)gbk_buffer, "探测器%d故障", record->ID);
                        break;
                    case 3:
                        sprintf((char*)gbk_buffer, "探测器%d硬件故障", record->ID);
                        break;
                    case 4:
                        sprintf((char*)gbk_buffer, "探测器%d初始化", record->ID);
                        break;
                    default:
                        break;
                }
            }
            if(record->ID<=200&&record->data[0]==1){
                sprintf((char*)gbk_buffer, "探测器%d离线", record->ID);
                break;
            }
            else if(record->ID<200 &&record->ID>0&&record->data[0]==2){
                sprintf((char*)gbk_buffer, "控制器%d离线", record->ID);
                swgPrt("离线打印情况：%s\n",(char*)gbk_buffer);
                break;
            }
            if(record->data[0]==2 && record->ID==0){
                if(record->data[1]==1){
                    sprintf((char*)gbk_buffer, "can1总线错误");
                }
                else if(record->data[1]==2){
                    sprintf((char*)gbk_buffer, "can2总线错误");
                }
                break;
            }
            break;
            
        case warning_type:
            // 警告类型ID处理
            if(record->data[0] == 11) {  // 主板触发
                uint8_t display_id = record->ID - 31;
                sprintf((char*)gbk_buffer, "主机%d号出现火情", display_id);
            }
            else if(record->data[0]==40){
                sprintf((char*)gbk_buffer, "手动报警已触发");
            }
            else if(record->data[0] == 33) {  // 子板触发
                uint8_t board_id = record->ID / 3;  // 获取子板ID
                uint8_t input_id = record->ID % 3;  // 获取输入端口号
                sprintf((char*)gbk_buffer, "%d分区%d号警报  ", board_id, input_id + 1);
            }
            else if(record->data[0] == 51){
                sprintf((char*)gbk_buffer, "探测器%d温度报警", record->ID);
            }  
            else if(record->data[0] == 52){
                sprintf((char*)gbk_buffer, "探测器%d烟雾报警", record->ID);
            }
            else if(record->data[0] == 53){
                sprintf((char*)gbk_buffer, "探测器%d报警", record->ID);
            }
            break;
        case control_type:
            // 控制类型状态处理
            if(record->data[0] == 1) {
                if(record->data[1] == 1) {
                    sprintf((char*)gbk_buffer, "用户点击自检");
                }
                else if(record->data[1] == 2) {
                    sprintf((char*)gbk_buffer, "用户点击消音");
                }
                else if(record->data[1] == 3) {
                    sprintf((char*)gbk_buffer, "用户点击复位");
                }
            }
            else if(record->data[0] == 2){
                switch(record->data[1]){
                    case 1:
                        sprintf((char*)gbk_buffer, "手动报警");
                        break;
                    case 2:
                        sprintf((char*)gbk_buffer, "紧急启动");
                        break;
                    case 3:
                        sprintf((char*)gbk_buffer, "紧急停止");
                        break;
                    case 4:
                        sprintf((char*)gbk_buffer, "主机上紧急启动");
                        break;
                    case 5:
                        sprintf((char*)gbk_buffer, "主机上紧急停止");
                        break;
                    case 6:
                        if(record->ID == 1){
                            sprintf((char*)gbk_buffer, "自动模式");
                        }
                        else if(record->ID == 0){
                            sprintf((char*)gbk_buffer, "手动模式");
                        }
                        break;
                    default:
                        sprintf((char*)gbk_buffer, "未知按钮操作");
                        break;
                }
            }
            else if(record->data[0] == 3){
                    if(record->data[1] == 1){
                        sprintf((char*)gbk_buffer, "灭火器启动");
                    }
                    else if(record->data[1] == 0){
                        sprintf((char*)gbk_buffer, "灭火器停止");
                    }
                }
            else if(record->data[0] == 4){
                switch(record->data[1]){
                    case 11:
                        sprintf((char*)gbk_buffer, "%d号分区1号开启", record->ID);
                        break;
                    case 10:
                        sprintf((char*)gbk_buffer, "%d号分区1号关闭", record->ID);
                        break;
                    case 21:
                        sprintf((char*)gbk_buffer, "%d号分区2号开启", record->ID);
                        break;
                    case 20:
                        sprintf((char*)gbk_buffer, "%d号分区2号关闭", record->ID);
                        break;
                    default:
                        sprintf((char*)gbk_buffer, "%d号分区未知操作", record->ID);
                        break;
                }
            }
            break;
        case sensor_type:
            if(record->data[0] == 1){
                sprintf((char*)gbk_buffer, "%d号CO报警", record->ID);
            }
            else if(record->data[0] == 2){
                sprintf((char*)gbk_buffer, "%d号H2报警", record->ID);
            }
            else if(record->data[0] == 3){
                sprintf((char*)gbk_buffer, "%d号VOC报警", record->ID);
            }
            break;
            
        case trig_type:
            // 触发类型ID处理
            break;
            
        case out_type:
            // 输出类型ID处理
            break;
            
        default:
            break;
    }
    // 根据记录时间戳与当前系统时间比较，添加【新】或【旧】标记
    char temp_buffer[GBK_BUFFER_LEN] = {0};
    strcpy(temp_buffer, (char*)gbk_buffer);
    
    
    // 判断记录是新的还是旧的
    swgPrt("new:record->timestamp=%d,all_default_config.timestamp=%d\n",record->timestamp,all_default_config.timestamp);
    if (all_default_config.timestamp > record->timestamp ) {
        sprintf((char*)gbk_buffer, "旧]%s", temp_buffer);
    } else {
        sprintf((char*)gbk_buffer, "新]%s", temp_buffer);
        // swgPrt("old:record->timestamp=%d,all_default_config.timestamp=%d\n",record->timestamp,all_default_config.timestamp);
        // swgPrt("new:record->timestamp=%d,all_default_config.timestamp=%d\n",record->timestamp,all_default_config.timestamp);
    }
    gbk_buffer_length = strlen((char*)gbk_buffer);
    //补全前打印
    // swgPrt("-----------补全前---------------------\n");
    // swgPrt("ASCII_BIT: %s\n",(char*)ASCII_BIT);
    // swgPrt("ascii_length: %d\n",ascii_pos);
    // swgPrt("gbk_buffer: %s\n",(char*)gbk_buffer);
    // swgPrt("gbk_buffer_length: %d\n",gbk_buffer_length);
    // swgPrt("--------------------------------\n");
    // 确保剩余空间填充0
    while(ascii_pos < ASCII_BUFFER_LEN) {
        ASCII_BIT[ascii_pos++] = 0x20;
    }
    while(gbk_buffer_length < GBK_BUFFER_LEN) {
        GBK_BIT[gbk_buffer_length++] = 0x20;
    }
}
void send_to_screen(uint16_t addr, uint8_t* data) {
    // 存储帧头和控制信息
    screen_DMA_add_byte(0x00);//冗余
    screen_DMA_add_byte(0x00);//冗余
    screen_DMA_add_byte(0x5A);  // 帧头1
    screen_DMA_add_byte(0xA5);  // 帧头2
    screen_DMA_add_byte(strlen((char*)data) + 3);  // 数据长度
    screen_DMA_add_byte(0x82);  // 写变量存储器命令
    screen_DMA_add_byte((addr  & 0xFF00)>> 8);  // 地址高字节
    screen_DMA_add_byte(addr & 0xFF);         // 地址低字节
    
    // 存储数据
    screen_DMA_add_data(data, strlen((char*)data));
    screen_DMA_add_byte(0x00);//冗余
    screen_DMA_add_byte(0x00);//冗余
}

void send_to_screen_not_str(uint16_t addr, uint8_t* data, uint8_t len) {
    // 存储帧头和控制信息
    screen_DMA_add_byte(0x5A);  // 帧头1
    screen_DMA_add_byte(0xA5);  // 帧头2
    screen_DMA_add_byte(len + 3);  // 数据长度
    screen_DMA_add_byte(0x82);  // 写变量存储器命令
    screen_DMA_add_byte((addr  & 0xFF00)>> 8);  // 地址高字节
    screen_DMA_add_byte(addr & 0xFF);         // 地址低字节
    
    screen_DMA_add_data(data, len);
}
//5A A5 07 82 00 84 5A 01 00 01
//切换屏幕页面
void change_screen_page(uint8_t page){
    uint8_t page_buffer[4] = {0x5A,0x01,0x00,0x01};
    page_buffer[3] = page;
    send_to_screen_not_str(0x0084,page_buffer,4);
    send_to_screen_not_str(0x0084,page_buffer,4);
    send_to_screen_not_str(0x0084,page_buffer,4);
    arrows_dir[0]=page; arrows_dir[1]=0x00;
    swgPrt("change_screen_page: %d\n",page);
    screen_current_page=page%10+page/10*16;
}

//箭头位置

