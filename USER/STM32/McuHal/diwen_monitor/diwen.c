#include "diwen.h"
#include "swgGlobals.h"
#include "recode.h"

// ¶¨ÒåÆÁÄ»»º´æÊý×é
uint8_t screen_buffer[SCREEN_BUFFER_SIZE] = {0};

// ¶¨ÒåÈ«¾Ö·¢ËÍ½á¹¹Ìå
screen_send_t screen_send_data;     //Ã¿´Î·¢ËÍ¾ÍÊÇÏòÀï±ßÌí¼Ó×Ö½ÚÒÔ¼°ÐÞ¸Ä×Ö½Ú³¤¶È

// Ìí¼ÓÒ»¸ö×Ö½Úµ½·¢ËÍ»º³åÇø
void screen_DMA_add_byte(uint8_t data)
{
    // ¼ì²é»º³åÇøÊÇ·ñÒÑÂú
    if(screen_send_data.send_len >= SCREEN_BUFFER_SIZE) {
        swgPrt("µÏÎÄÆÁ·¢ËÍ¶ÓÁÐ»º³åÇøÂúÁË!\n");
        return;
    }
    screen_send_data.buffer[screen_send_data.send_len++] = data;
}

// Ìí¼ÓÒ»¶ÎÊý¾Ýµ½·¢ËÍ»º³åÇø 
void screen_DMA_add_data(uint8_t* data, uint16_t len)
{
    // ¼ì²é²ÎÊýÓÐÐ§ÐÔ
    if(!data || len == 0) {
        return;
    }
    
    // ¼ì²éÊ£Óà¿Õ¼äÊÇ·ñ×ã¹»
    if(screen_send_data.send_len + len > SCREEN_BUFFER_SIZE) {
        len = SCREEN_BUFFER_SIZE - screen_send_data.send_len;
    }
    
    memcpy(&screen_send_data.buffer[screen_send_data.send_len], data, len);
    screen_send_data.send_len += len;
}

// ·¢ËÍÊý¾Ý 
void screen_DMA_send(void)
{
    // ¼ì²éÊÇ·ñÓÐÊý¾ÝÐèÒª·¢ËÍ
    if(screen_send_data.send_len == 0) {
        return;
    }
    
    UART4_DMA_Send(screen_send_data.buffer, screen_send_data.send_len);
    screen_send_data.send_len = 0;
}

// ¶¨ÒåÈ«¾Ö±äÁ¿
uint8_t screen_current_page = 0;
uint8_t screen_operation_flag = 0;
/**
 * @brief »ñÈ¡ÆÁÄ»ÏÔÊ¾µØÖ·
 */
uint16_t get_screen_addr(uint8_t page, uint8_t row, uint8_t col) {
    uint16_t base_addr;
    
    if (page > 4 || row > 7 || col > 1) {
        return 0;
    }
    
    // ÌØÊâ´¦ÀíµÚ7ÐÐ
    if(row == 7) {
        switch(page) {
            case 1: return 0x1600;  // µÚÒ»Ò³µÚ7ÐÐ
            case 2: return 0x2600;  // µÚ¶þÒ³µÚ7ÐÐ
            case 3: return 0x3600;  // µÚÈýÒ³µÚ7ÐÐ
            case 4: return 0x4600;  // µÚËÄÒ³µÚ7ÐÐ
            default: return 0;
        }
    }
    
    // Õý³£ÐÐµÄ´¦Àí
    switch(page) {
        case 1: base_addr = SCREEN_PAGE1_BASE; break;
        case 2: base_addr = SCREEN_PAGE2_BASE; break;
        case 3: base_addr = SCREEN_PAGE3_BASE; break;
        case 4: base_addr = SCREEN_PAGE4_BASE; break;
        default: return 0;
    }
    row = row - 1;
    
    return base_addr + (row << 8) + (col ? SCREEN_COL_RIGHT : SCREEN_COL_LEFT);
}

//ÏÔÊ¾¼ÇÂ¼·¶Î§£¬ÐÅÏ¢²éÑ¯×îÏÂÃæÄÇ¸ö
void refresh_page_range(uint8_t page){
    // »ñÈ¡µ±Ç°Ò³ÃæµÄ¼ÇÂ¼×ÜÊý
    int record_num = get_record_number(page);
    int record_len = get_record_len(page);

    
    // ¸ñÊ½»¯ÏÔÊ¾×Ö·û´®
    char temp[7]={0x20,0x20,0x20,0x20,0x20,0x20,0x20};
    sprintf(temp, "%d/%d", record_num, record_len);
		temp[strlen(temp)]=0x20;
//    swgPrt("temp: %s\n",temp);
    // »ñÈ¡ÏÔÊ¾µØÖ·²¢·¢ËÍµ½ÆÁÄ»
    uint16_t addr = get_screen_addr(page, 7, 0);
//    swgPrt("addr: %x\n",addr);
    send_to_screen(addr, (uint8_t*)temp);    //Ë¢ÐÂÐÅÏ¢²éÑ¯Ò³ÃæµÄ×îÏÂÃæÒ³Ãæ·¶Î§
    // ¼ÆËãÐèÒªÇå¿ÕµÄÐÐÊý
    int empty_lines = 4-(record_len - record_num);
    swgPrt("empty_lines: %d\n",empty_lines);
    swgPrt("record_len: %d\n",record_len);
    swgPrt("record_num: %d\n",record_num);
    if(empty_lines > 0) {
        uint8_t empty_ASCII[ASCII_BUFFER_LEN] = {0}; // ÓÃÓÚÇå¿ÕÏÔÊ¾µÄ¿Õ×Ö·û´®
        uint8_t empty_GBK[ASCII_BUFFER_LEN] = {0}; // ÓÃÓÚÇå¿ÕÏÔÊ¾µÄ¿Õ×Ö·û´®
        for(int i=0;i<ASCII_BUFFER_LEN;i++){
            empty_ASCII[i] = 0x20;
        }
        for(int i=0;i<GBK_BUFFER_LEN;i++){
            empty_GBK[i] = 0x20;
        }
        uint16_t addr;
        
        // ´ÓµÚempty_linesÐÐ¿ªÊ¼ÏòÉÏÇå¿ÕÖ¸¶¨ÐÐÊý
        for(int i =5;  i > 5-empty_lines; i--) {
            // Çå¿Õ×ó²à
            addr = get_screen_addr(page, i, left_m);
            swgPrt("addr[%d]: %x\n",i,addr);
            send_to_screen(addr, empty_ASCII);
            
            // Çå¿ÕÓÒ²à
            addr = get_screen_addr(page, i, right_m);
            send_to_screen(addr, empty_GBK);
        }
    }
}

void refresh_page_info(uint8_t page) {
    history_unit record;
    uint16_t addr;
    uint8_t i;
    int result;
        uint8_t empty_ASCII[ASCII_BUFFER_LEN] = {0}; // ÓÃÓÚÇå¿ÕÏÔÊ¾µÄ¿Õ×Ö·û´®
        uint8_t empty_GBK[ASCII_BUFFER_LEN] = {0}; // ÓÃÓÚÇå¿ÕÏÔÊ¾µÄ¿Õ×Ö·û´®
    
    // ±£´æµ±Ç°²é¿´Î»ÖÃ
    uint8_t current_view = History_View.current_index[page];
    // swgPrt("current_view: %d\n",current_view);
    // ´Óµ±Ç°Î»ÖÃ¿ªÊ¼£¬ÏÔÊ¾5Ìõ¼ÇÂ¼
    for(i = 1; i <= 5; i++) {
        // »ñÈ¡µ±Ç°¼ÇÂ¼
        if(i == 1) {
            result = view_current_record(page, &record);
        } else {
            result = view_previous_record(page, &record);
        }
        
        if(result == 0) {
            // ÓÐ¼ÇÂ¼£¬ÏÔÊ¾¼ÇÂ¼ÄÚÈÝ
            parse_history_to_codes(&record);
            
            // ·¢ËÍÊ±¼äµ½×ó²à
            addr = get_screen_addr(page, i, left_m);
//            swgPrt("page: %d, i: %d\n,addr: %x\n",page,i,addr);
            send_to_screen(addr, time_buffer);
            
            // ·¢ËÍÄÚÈÝµ½ÓÒ²à
            addr = get_screen_addr(page, i, right_m);
            send_to_screen(addr, gbk_buffer);
        } else {
            // ÎÞ¼ÇÂ¼»òÒÑµ½×îÔç¼ÇÂ¼£¬Çå¿Õµ±Ç°ÐÐºÍÊ£ÓàÐÐ
            while(i <= 5) {
                addr = get_screen_addr(page, i, left_m);
                send_to_screen(addr, empty_ASCII);
                addr = get_screen_addr(page, i, right_m);
                send_to_screen(addr, empty_GBK);
                i++;
            }
            break;
        }
    }
    
    // »Ö¸´²é¿´Î»ÖÃ
    History_View.current_index[page] = current_view;
}


// void refresh_page_info_1(uint8_t page){
//     history_unit record;
//     uint16_t addr;
//     // uint8_t view=History_View.current_index[page]; //»ñÈ¡µ±Ç°sourceµÄ×îÐÂÎ»ÖÃ¾ø¶ÔÎ»ÖÃ

//     if(view_current_record(page, &record) == 0){
//         //ÓÐ¼ÇÂ¼£¬ÏÔÊ¾¼ÇÂ¼ÄÚÈÝ
//         parse_history_to_codes(&record);
//         addr = get_screen_addr(page, 1, left_m);
//         swgPrt("addr1`: %x\n",addr);
//         send_to_screen(addr, time_buffer);
//         addr = get_screen_addr(page, 1, right_m);
//         swgPrt("addr2: %x\n",addr);
//         send_to_screen(addr, gbk_buffer);
//     }
//     else{
//         swgPrt("no record\n");
//     }
//     //¸ù¾ÝviewµÄÖµÀ´ÏÔÊ¾ÖÐ¼äµÄ¼ÇÂ¼ÐÅÏ¢
// }
/**
 * @brief Ë¢ÐÂÖ¸¶¨½çÃæ
 */
void refresh_page(uint8_t page) {
    // swgPrt("refresh_page: page=%d\n",page);
    refresh_page_info(page);//ÏÔÊ¾ÖÐ¼äµÄ¼ÇÂ¼ÐÅÏ¢
    refresh_page_range(page);//ÏÔÊ¾×îÏÂ·½µÄ¼ÇÂ¼·¶Î§µÄ²¿·Ö£¬²¢Ë¢µôinfoÖÐÖØ¸´µÄ²¿·Ö

}

/**
 * @brief Ë¢ÐÂËùÓÐ½çÃæ
 */
void refresh_all_pages(void) {
    for(uint8_t page = 1; page <= 4; page++) {
        refresh_page(page);
    }
}

uint8_t refresh_source=0;
void screen_send(void)
{
    //refresh_all_pages();       //Ë¢ÐÂËùÓÐ½çÃæ
    swgPrt("refresh_source: %d\n",refresh_source);
    refresh_page(refresh_source);    //Êµ¼Ê»á¸ù¾Ýrefresh_sourceÀ´Ë¢ÐÂ
    
}

//ÆÁÄ»´¥ÃþÈÎÎñ
//Ã¿¸öflag´ú±íÒ»¸ö²Ù×÷£¬ÐèÒª¸ù¾ÝflagÖ´ÐÐÏàÓ¦µÄ²Ù×÷
//

/**
 * @brief ·äÃùÆ÷¿ØÖÆº¯Êý
 * @param value: ÊäÈëÖµ£¬´ú±ímsÊý
 */
void BUZZER_Send(uint16_t value)
{
    // ·äÃùÆ÷¿ØÖÆÖ¸Áî: 5A A5 05 82 00A0 00 XX
    uint8_t buzzer_cmd[] = {
        0x5A, 0xA5, 0x05, 0x82, 0x00, 0xA0, 0x00, 0x7D
    };
    
    // ½«ÊäÈëÖµ³ýÒÔ8ºó·ÅÈë×îºóÒ»¸ö×Ö½Ú
    buzzer_cmd[7] = (uint8_t)(value / 8);
    // //UART4_DMA_Send(buzzer_cmd, sizeof(buzzer_cmd));
    // for(uint16_t i=0;i<8;i++)
    // {
    //     ptb4(buzzer_cmd[i]);
    // }
    screen_DMA_add_data(buzzer_cmd, sizeof(buzzer_cmd));
}

uint8_t BUZZER_status=0;
#if 0
void BUZZER_On(void)
{
    BUZZER_status=1;
}
void BUZZER_Off(void)
{
    BUZZER_status=0;
}
void BUZZER_Tog(void)
{
    BUZZER_status=1-BUZZER_status;
}
#endif

//Ö±½ÓÊÇ¿ØÖÆ·äÃùÆ÷¿ª¶à¾Ã£¬µ¥Î»ÊÇ10ms£¬×î´óÉèÖÃ³É100
void BUZZER_On(uint8_t status){
    if(status == 0) {
        BUZZER_status = 0;
    } else {
        if(status > 100) {
            status = 100;
        }
        BUZZER_status = (status > BUZZER_status) ? status : BUZZER_status;
    }
}
void BUZZER_Check(void)
{
    if(!get_sound_light_status()&&(LED_IsOn(LED_MUTE)||BUZZER_status==0))
    {
        return;
    }
    BUZZER_Send(BUZZER_status*10);
    
}   

int sensor_view_temp=1;//Ö®Ç°Ëµ¹ýÌ½²âÆ÷idºÅ»á°´ÕÕË³Ðò¶¨ÒåidºÅ£¬ËùÒÔÕâÀïÀëÏßÏÔÊ¾Ã»ÎÊÌâ
void sensor_screen_send(int sensor_view) {
    if(sensor_view == 0) {
        sensor_view_temp = 1;
    }
    else if(sensor_view == -1) {
        if(sensor_view_temp > 1) {
            sensor_view_temp--;
        }
    }
    else if(sensor_view == 1) {
        if(sensor_view_temp < all_default_config.detector_default_num) {
            sensor_view_temp++;
        }
        else{
            sensor_view_temp = 1;
        }
    }
    sensor_view = sensor_view_temp;
    // ¼ì²é²ÎÊý·¶Î§
    // if(log_display)
    //     swgPrt("sensor_view: %d\n",sensor_view);
    uint8_t ID_buffer[16] = {0};
    uint8_t Temp_buffer[16] = {0};
    uint8_t Smoke_buffer[16] = {0};
    uint8_t CO_buffer[16] = {0};
    uint8_t VOC_buffer[16] = {0};
    uint8_t H2_buffer[16] = {0};
    uint8_t view_buffer[16] = {0};
    
    // ¸ñÊ½»¯ÏÔÊ¾ÄÚÈÝ£¬Í³Ò»×ó¶ÔÆë
    if(ID_Onlinelist[sensor_view] == 1) {
        sprintf((char*)ID_buffer, "\t%-4d\tÔÚÏß", sensor_view);
        sprintf((char*)Temp_buffer, "\t%-6d\t¡æ\t", all_sensor_params[sensor_view].temp0-40);
        sprintf((char*)Smoke_buffer, "\t%2.4f\tppm", all_sensor_params[sensor_view].smoke*0.001);
        sprintf((char*)CO_buffer, "\t%-5d\tppm", all_sensor_params[sensor_view].co_concentration*10);
        sprintf((char*)VOC_buffer, "\t%-6d\tppm\t", all_sensor_params[sensor_view].VOC*10);
        sprintf((char*)H2_buffer, "\t%-6d\tppm\t", all_sensor_params[sensor_view].H2*10);
        // Ò³ÂëÏÔÊ¾¸ñÊ½£ºµ±Ç°Ò³/×ÜÒ³Êý
        sprintf((char*)view_buffer, "%3d/%-3d", sensor_view, all_default_config.detector_default_num);
    }
    else{
        sprintf((char*)ID_buffer, "\t%-4d\tÀëÏß", sensor_view);
        sprintf((char*)Temp_buffer, "\t------¡æ\t");
        sprintf((char*)Smoke_buffer, "\t------ppm\t");
        sprintf((char*)CO_buffer, "\t------ppm\t");
        sprintf((char*)VOC_buffer, "\t------ppm\t");
        sprintf((char*)H2_buffer, "\t------ppm\t");
        // Ò³ÂëÏÔÊ¾¸ñÊ½£ºµ±Ç°Ò³/×ÜÒ³Êý
        sprintf((char*)view_buffer, "%3d/%-3d", sensor_view, all_default_config.detector_default_num);
    }
    // ·¢ËÍµ½ÏÔÊ¾ÆÁ
    send_to_screen(0x5000, ID_buffer);
    send_to_screen(0x5050, Temp_buffer);
    send_to_screen(0x5100, Smoke_buffer);
    send_to_screen(0x5150, CO_buffer);
    send_to_screen(0x5200, VOC_buffer);
    send_to_screen(0x5250, H2_buffer);
    send_to_screen(0x5600, view_buffer);
}

int partition_view_temp=1;//Ö®Ç°Ëµ¹ýÌ½²âÆ÷idºÅ»á°´ÕÕË³Ðò¶¨ÒåidºÅ£¬ËùÒÔÕâÀïÀëÏßÏÔÊ¾Ã»ÎÊÌâ
void partition_screen_send(int partition_view) {
    if(partition_view == 0) {
        partition_view_temp = 1;
    }
    else if(partition_view == -1) {
        if(partition_view_temp > 1) {
            partition_view_temp--;
        }
    }
    else if(partition_view == 1) {
        if(partition_view_temp < ziban_ID_num && partition_view_temp < all_default_config.ziban_default_num) {
            partition_view_temp++;
        }
        else{
            partition_view_temp = 1;
        }
    }
    partition_view = partition_view_temp;
    uint8_t ID_buffer[16] = {0};
    uint8_t relay1_buffer[16] = {0};
    uint8_t relay2_buffer[16] = {0};
    uint8_t input1_buffer[16] = {0};
    uint8_t input2_buffer[16] = {0};
    uint8_t input3_buffer[16] = {0};
    uint8_t view_buffer[16] = {0};
    
    // ¸ñÊ½»¯ÏÔÊ¾ÄÚÈÝ£¬Í³Ò»×ó¶ÔÆë
    if(can_ziban_data[partition_view].alive) {
        sprintf((char*)ID_buffer, "\t%-4d\tÔÚÏß", partition_view);
        sprintf((char*)relay1_buffer, "\t%-6s\t", (can_ziban_data[partition_view].relay[0] == 1) ? "¿ª" : "¹Ø");
        sprintf((char*)relay2_buffer, "\t%-6s\t", (can_ziban_data[partition_view].relay[1] == 1) ? "¿ª" : "¹Ø");
        sprintf((char*)input1_buffer, "\t%-6s\t", (can_ziban_data[partition_view].input[0] == 1) ? "´æÔÚ" : "²»´æÔÚ");
        sprintf((char*)input2_buffer, "\t%-6s\t", (can_ziban_data[partition_view].input[1] == 1) ? "´æÔÚ" : "²»´æÔÚ");
        sprintf((char*)input3_buffer, "\t%-6s\t", (can_ziban_data[partition_view].input[2] == 1) ? "´æÔÚ" : "²»´æÔÚ");
        // Ò³ÂëÏÔÊ¾¸ñÊ½£ºµ±Ç°Ò³/×ÜÒ³Êý
        sprintf((char*)view_buffer, "%3d/%-3d", partition_view, all_default_config.ziban_default_num);
    }
    else{
        sprintf((char*)ID_buffer, "\t%-4d\tÀëÏß", partition_view);
        sprintf((char*)relay1_buffer, "\t------\t");
        sprintf((char*)relay2_buffer, "\t------\t");
        sprintf((char*)input1_buffer, "\t------\t");
        sprintf((char*)input2_buffer, "\t------\t");
        sprintf((char*)input3_buffer, "\t------\t");
        // Ò³ÂëÏÔÊ¾¸ñÊ½£ºµ±Ç°Ò³/×ÜÒ³Êý
        sprintf((char*)view_buffer, "%3d/%-3d", partition_view, all_default_config.ziban_default_num);
    }
    // ·¢ËÍµ½ÏÔÊ¾ÆÁ
    send_to_screen(0x7000, ID_buffer);
    send_to_screen(0x7050, input1_buffer);
    send_to_screen(0x7100, input2_buffer);
    send_to_screen(0x7150, input3_buffer);
    send_to_screen(0x7200, relay1_buffer);
    send_to_screen(0x7250, relay2_buffer);
    send_to_screen(0x7600, view_buffer);
}

//ÕâÀï»á½«Ò»Ö¡Ò»Ö¡ÐÅÏ¢¼ÓÈëÒ»¸ö»º´æÖÐ£¬È»ºóÒ»´ÎÐÔDMA·¢ËÍ³öÈ¥
void send_to_diwen_1s(void){
    uint8_t system_str[100];
    uint16_t year;
    uint8_t month, day, hour, minute, second;
    // 2. ×ª»»Ê±¼ä´Á
    swgTimestampToTime(swgGetSysTime(), &year, &month, &day, &hour, &minute, &second);
    //swgPrt("year: %d, month: %d, day: %d, hour: %d, minute: %d, second: %d\n", year, month, day, hour, minute, second);
    sprintf((char*)system_str, "%04d/%02d/%02d %02d:%02d", year, month, day, hour, minute);
    if(global_dir==0x9500){ //ÏµÍ³ÐÅÏ¢
        send_to_screen(0x8000,system_str);//·¢ËÍÏµÍ³Ê±¼ä
        sprintf((char*)system_str,"0.0.1");
        send_to_screen(0x8050,system_str);//boot°æ±¾
        sprintf((char*)system_str,"%s\t",__DATE__);
        send_to_screen(0x8100,system_str);//app°æ±¾
//        sprintf((char*)system_str,"%d",all_default_config.imei);
        sprintf((char*)system_str,"0.0.12");
        send_to_screen(0x8150,system_str);//Ó²¼þ°æ±¾
    }
    if(global_dir==0x9150){//´«¸ÐÆ÷ÉèÖÃ
        sensor_screen_send(10);//Ö»Òª²»ÊÇ-1£¬-£¬1¾Í²»»áÒÆ¶¯view£¬ÓÃÓÚ¸üÐÂµÏÎÄÆÁÉÏ´«¸ÐÆ÷Êý¾Ý
    }
    if(global_dir==0x9160){//·ÖÇøÉèÖÃ
        partition_screen_send(10);//Ö»Òª²»ÊÇ-1£¬-£¬1¾Í²»»áÒÆ¶¯view£¬ÓÃÓÚ¸üÐÂµÏÎÄÆÁÉÏ·ÖÇøÊý¾Ý
    }
    if(global_dir==0x9220){//´òÓ¡»úÉèÖÃ
        uint8_t set_print[2]={0,0};//ÕâÑùÖ±½Ó·¢»áµ¼ÖÂstrlen¼ì²âµ½0x00¾ÍÖ±½ÓÅÐ¶¨×Ö·û´®½áÊø
        set_print[1] = 0;
        if(all_default_config.print_flag[0] == 1) set_print[1] |= 0x01;
        if(all_default_config.print_flag[1] == 1) set_print[1] |= 0x02;
        if(all_default_config.print_flag[2] == 1) set_print[1] |= 0x04;
        if(all_default_config.print_flag[3] == 1) set_print[1] |= 0x08;
        send_to_screen_not_str(0x6100,set_print,2);//ÉèÖÃ´òÓ¡»ú´òÓ¡Ñ¡Ïî
    }
    //=============================ÒÔÏÂÊÇÉèÖÃÊýÁ¿ÏÔÊ¾======================================

    if(global_dir==0x9230){//Ì½²âÆ÷ÊýÁ¿ÉèÖÃ
        uint8_t detect_num_array[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)detect_num_array, "%3d", all_default_config.detector_default_num);
        send_to_screen(0x6140,detect_num_array);
        uint8_t detect_num_array_2[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)detect_num_array_2, "%3d", all_default_config.detector_num_temp);
        send_to_screen(0x6145,detect_num_array_2); 
    }
    if(global_dir==0x9240){//·ÖÇøÊýÁ¿ÉèÖÃ
        uint8_t ziban_num_array[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)ziban_num_array, "%3d", all_default_config.ziban_default_num);
        send_to_screen(0x6240,ziban_num_array);
        uint8_t ziban_num_array_2[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)ziban_num_array_2, "%3d", all_default_config.ziban_num_temp);
        send_to_screen(0x6245,ziban_num_array_2);
    }
    if(global_dir==0x9250){//Ãð»ðÆ÷ÑÓÊ±ÉèÖÃ
        uint8_t fire_delay_num_array[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)fire_delay_num_array, "%3d", all_default_config.fire_delay_default_num);
        send_to_screen(0x6340,fire_delay_num_array);
        uint8_t fire_delay_num_array_2[3] = {0};  // ÓÃÓÚ´æ´¢ÈýÎ»Êý½âÎö½á¹ûµÄÊý×é
        sprintf((char*)fire_delay_num_array_2, "%3d", all_default_config.fire_delay_temp);
        send_to_screen(0x6345,fire_delay_num_array_2);
    }
    //===================================================================================
}

void screen_reset_task(void){
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x5A);
    screen_DMA_add_byte(0xA5);
    screen_DMA_add_byte(0x07);
    screen_DMA_add_byte(0x82);
    screen_DMA_add_byte(0x00);
    screen_DMA_add_byte(0x04);
    screen_DMA_add_byte(0x55);
    screen_DMA_add_byte(0xAA);
    screen_DMA_add_byte(0x5A);
    screen_DMA_add_byte(0xA5);
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
    screen_DMA_add_byte(0x00);//ÈßÓà
}

void screen_touch_task(void)
{
    uint8_t data[2]={0};
    uint8_t cnt=0;
    if(screen_current_page){
			swgPrt("screen_current_page=%d\n",screen_current_page);//ÕâÒ»ÐÐÈ¥µôÁËºÃÏñ¾Í»á³öÏÖÔÚswitchcaseºó²»ÄÜÖÃÎª0µÄÏÖÏó
        screen_current_page_temp = screen_current_page;
        switch(screen_current_page_temp)
        {
            case 0xFF:  // Ö÷½çÃæ
                if(log_display){
                    swgPrt("main page\n");
                }
                break;
            case 0x01:  // ÐÅÏ¢²éÑ¯
                if(log_display){
                    swgPrt(" info query\n");
                }
                break;
            case 0x10:  // »ðÔÖ¾¯±¨¼ÇÂ¼
                if(log_display){
                    swgPrt("fire alarm record\n");
                }
                reset_history_view(warning_type);
                refresh_source = warning_type;
                screen_send();

                break;
            case 0x11:  // ÆøÌå¾¯±¨¼ÇÂ¼
                if(log_display){
                    swgPrt("gas alarm record\n");
                }
                reset_history_view(sensor_type);
                refresh_source = sensor_type;
                screen_send();
                break;
            case 0x12:  // Áª¶¯¼ÇÂ¼
                if(log_display){
                    swgPrt("linkage record\n");
                }
                reset_history_view(control_type);
                refresh_source = control_type;
                screen_send();
                break;
            case 0x13:  // ¹ÊÕÏ¼ÇÂ¼
                if(log_display){
                    swgPrt("fault record\n");
                }
                reset_history_view(fault_type);
                refresh_source = fault_type;
                screen_send();
                break;
            case 0x14:  // ´«¸ÐÆ÷Êý¾Ý
                sensor_screen_send(0);
                if(log_display){
                    swgPrt("sensor monitor\n");
                }
                break;
            case 0x15:  // ·ÖÇøÉèÖÃ
                if(log_display){
                    swgPrt("partition monitor\n");
                }
                break;
            case 0x02:  // ÏµÍ³ÉèÖÃ
                if(log_display){
                    swgPrt("system setting\n");
                }
                break;
            case 0x20:  // ÃÜÂëÉèÖÃ
                if(log_display){
                    swgPrt("password setting\n");
                }
                    break;
            case 0x21:  // ´òÓ¡ÉèÖÃ
                if(log_display){
                    swgPrt("print setting\n");
                }
                break;
            case 0x22:  // Ì½²âÆ÷ÉèÖÃ
                if(log_display){
                    swgPrt("detector setting\n");
                }
                break;
            case 0x23:  // ·ÖÇøÊýÁ¿ÉèÖÃ
                if(log_display){
                    swgPrt("partition number setting\n");
                }
                break;
            case 0x24:  // Ãð»ðÆ÷ÑÓÊ±ÉèÖÃ
                if(log_display){    
                    swgPrt("fire extinguisher delay setting\n");
                }
                break;
            case 0x03:  // ÏµÍ³×Ô¼ì
                if(log_display){
                    swgPrt("system self-check\n");
                }
                break;
            case 0x30:  // ËùÓÐ²¿Î»×Ô¼ì
                if(log_display){
                    swgPrt("all parts self-check\n");
                }
                break;
            case 0x31:  // ¼ì²âÊä³ö×Ô¼ì
                if(log_display){
                    swgPrt("detection output self-check\n");
                }
                break;
            case 0x32:  // ÊäÈë×Ô¼ì
                if(log_display){
                    swgPrt("input self-check\n");
                }
                break;
            case 0x33:  // Êä³ö×Ô¼ì
                if(log_display){
                    swgPrt("output self-check\n");
                }
                break;
            case 0x34:  // Ö¸Ê¾µÆ×Ô¼ì
                if(log_display){
                    swgPrt("indicator light self-check\n");
                }
                break;
            case 0x35:  // ´òÓ¡»ú×Ô¼ì
                if(log_display){
                    swgPrt("printer self-check\n");
                }
                break;
            case 0x36:  // Ì½²âÆ÷×Ô¼ì
                if(log_display){
                    swgPrt("detector self-check\n");
                }
                break;
            case 0x04:  // Áª¶¯¿ØÖÆ
                if(log_display){
                    swgPrt("linkage control\n");
                }
                break;
            case 0x40:  // Éù¹â¿ØÖÆ
                if(log_display){
                    swgPrt("sound and light control\n");
                }
                break;
            case 0x41:  // Êä³ö¿ØÖÆ
                if(log_display){
                    swgPrt("output control\n");
                }
                break;
            case 0x05:  // ÏµÍ³ÐÅÏ¢
                if(log_display){
                    swgPrt("system information\n");
                }
                break;
            case 0x06:  // ÏµÍ³¸´Î»
                if(log_display){
                    swgPrt("system reset\n");
                }
                break;
            case 0x60:  // Éè±¸³õÊ¼»¯
                if(log_display){
                    swgPrt("device initialization\n");
                }
                break;
            case 0x61:  // Éè±¸¸´Î»
                if(log_display){
                    swgPrt("device reset\n");
                }
                break;
            default:
                if(log_display){
                    swgPrt("not found page:%x\n",screen_current_page);
                }
                break;
        }
        screen_current_page = 0;  // ÆäÊµÏàµ±ÓÚ²»·¢ËÍÈÎºÎ¶«Î÷
        swgPrt("screen_send: screen_current_page=%x\n",screen_current_page);
    }
    if(screen_operation_flag){
        switch(screen_operation_flag){
        case 0x18:  // »ðÔÖ¾¯±¨ÉÏ·­Ò³
            swgPrt("fire alarm up page\n");
            cnt=5;
            while(cnt--){page_forward(warning_type);}
            refresh_source = warning_type;
            screen_send();
            break;
        case 0x19:  // »ðÔÖ¾¯±¨ÏÂ·­Ò³
            swgPrt("fire alarm down page\n");
            cnt=5;
            while(cnt--){page_backward(warning_type);}
            refresh_source = warning_type;
            screen_send();
            break;
        case 0x28:  // ÆøÌå¾¯±¨ÉÏ·­Ò³
            swgPrt("gas alarm up page\n");
            cnt=5;
            while(cnt--){page_forward(sensor_type);}
            refresh_source = sensor_type;
            screen_send();
            break;
        case 0x29:  // ÆøÌå¾¯±¨¾¯ÏÂ·­Ò³
            swgPrt("gas alarm down page\n");
            cnt=5;
            while(cnt--){page_backward(sensor_type);}
            refresh_source = sensor_type;
            screen_send();
            break;
        case 0x38:  // Áª¶¯ÉÏ·­Ò³
            swgPrt("linkage up page\n");
            cnt=5;
            while(cnt--){page_forward(control_type);}
            refresh_source = control_type;
            screen_send();
            break;
        case 0x39:  // Áª¶¯ÏÂ·­Ò³
            swgPrt("linkage down page\n");
            cnt=5;
            while(cnt--){page_backward(control_type);}
            refresh_source = control_type;
            screen_send();
            break;
        case 0x48:  // ¹ÊÕÏÉÏ·­Ò³
            swgPrt("fault up page\n");
            cnt=5;
            while(cnt--){page_forward(fault_type);}
            refresh_source = fault_type;
            screen_send();
            break;
        case 0x49:  // ¹ÊÕÏÏÂ·­Ò³
            swgPrt("fault down page\n");
            cnt=5;
            while(cnt--){page_backward(fault_type);}
            refresh_source = fault_type;
            screen_send();
            break;
        case 0x58:  // ´«¸ÐÆ÷Êý¾ÝÉÏ·­Ò³
            swgPrt("sensor data up page\n");
            sensor_screen_send(-1);
            break;
        case 0x59:  // ´«¸ÐÆ÷Êý¾ÝÏÂ·­Ò³
            swgPrt("sensor data down page\n");
            sensor_screen_send(1);
            break;
        case 0x78:  // ·ÖÇøÉèÖÃÉÏ·­Ò³
            swgPrt("partition setting up page\n");
            partition_screen_send(-1);
            break;
        case 0x79:  // ·ÖÇøÉèÖÃÏÂ·­Ò³
            swgPrt("partition setting down page\n");
            partition_screen_send(1);
            break;
        case 0x66:  // Éè±¸³õÊ¼»¯
            swgPrt("device initialization\n");
                swgPrt("Çå³ýÀúÊ·¼ÇÂ¼\n");
                swgEraseHistoryFlash();
                swgInitLogHistory();
                all_default_config.boardId=1;
                save_config();
                set_reset_system_signal();
                screen_reset_task();
            break;
        case 0x67:  // ÏµÍ³¸´Î»±êÖ¾
            swgPrt("system reset flag\n");
            data[0]=1;
            data[1]=3;
            store_history_record(control_type,0,data);
            reset_save_history();
                LED_task_send(0xFFFF);
                screen_reset_task();
                swgDelay1s(2);
                iap_interface_reset_mcu();
            break;
        case 0x68:  // ±£´æÅäÖÃ
            swgPrt("save config\n");
			save_config();
            // ÆÕÍ¨±£´æÖ»ÅÅ¶ÓÐ´ Flash£¬²»ÖÃÎ»»òÇå³ýÕæÕýµÄÏµÍ³¸´Î»±êÖ¾¡£
            break;
        default:
            swgPrt("not found operation:%x\n",screen_operation_flag);
            break;
        }
        screen_operation_flag = 0;  // Çå³ý²Ù×÷±êÖ¾
        screen_current_page = 0;  // ÆäÊµÏàµ±ÓÚ²»·¢ËÍÈÎºÎ¶«Î
        // screen_send();  // Ë¢ÐÂÏÔÊ¾ 
    }
}



//#################################################################################################
void screen_finger_task(uint8_t data1,uint8_t data2)
{
    // ·¢ËÍµÏÎÄÆÁÖ¸Áî: 5A A5 05 82 05 00 00 01
    // ÆäÖÐ05(µÚ5×Ö½Ú)ÓÃdata1Ìæ»»£¬01(µÚ8×Ö½Ú)ÓÃdata2Ìæ»»
    screen_DMA_add_byte(0x5A);
    screen_DMA_add_byte(0xA5);
    screen_DMA_add_byte(0x05);
    screen_DMA_add_byte(0x82);
    screen_DMA_add_byte(0x05);
    screen_DMA_add_byte(data1);   // Ìæ»»Ô­À´µÄ05
    screen_DMA_add_byte(0x00);
    screen_DMA_add_byte(data2);   // Ìæ»»Ô­À´µÄ01
}

/// @brief //////////////////////////////////////////////////////////////////////////////////////////////
/// @param dir ÆÁÄ»µØÖ·
/// @param key °´¼ü 1 ÉÏ 2 ÏÂ 3 È·ÈÏ
uint32_t local_dir=0x9000;
 
uint32_t global_dir=0x9000;
uint8_t arrows_dir[2]={0};

void screen_task(uint32_t dir,uint8_t key){
    switch(dir){
        case 0x9000://Ö÷½çÃæ
            switch(local_dir){
                case 0x9000://¼ýÍ·Ñ¡ÔñÖ÷½çÃæ
                    switch(key){
                        case 1: local_dir=0x9600; arrows_dir[0]=0x00; arrows_dir[1]=0x20; break;
                        case 2: local_dir=0x9100; arrows_dir[0]=0x00; arrows_dir[1]=0x01; break;
                        case 3: change_screen_page(0); break;
                        default: break;
                    }
                    break;
                case 0x9100://¼ýÍ·Ö¸ÏòÐÅÏ¢²éÑ¯
                    switch(key){
                        case 1: local_dir=0x9000; arrows_dir[0]=0x00; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9200; arrows_dir[0]=0x00; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;
                        default: break;
                    }
                    break;
                case 0x9200://¼ýÍ·Ö¸ÏòÏµÍ³ÉèÖÃ
                    switch(key){
                        case 1: local_dir=0x9100; arrows_dir[0]=0x00; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9500; arrows_dir[0]=0x00; arrows_dir[1]=0x10; break;
                        case 3: global_dir=0x9200; local_dir=0x9200; change_screen_page(2); break;
                        default: break;
                    }
                    break;
                case 0x9500://¼ýÍ·Ö¸ÏòÏµÍ³ÐÅÏ¢
                    switch(key){
                        case 1: local_dir=0x9200; arrows_dir[0]=0x00; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9600; arrows_dir[0]=0x00; arrows_dir[1]=0x20; break;
                        case 3: global_dir=0x9500; local_dir=0x9500; change_screen_page(5); break;
                        default: break;
                    }
                    break;
                case 0x9600://¼ýÍ·Ö¸ÏòÏµÍ³¸´Î»
                    switch(key){
                        case 1: local_dir=0x9500; arrows_dir[0]=0x00; arrows_dir[1]=0x10; break;
                        case 2: local_dir=0x9000; arrows_dir[0]=0x00; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9100://ÐÅÏ¢²éÑ¯
            switch(local_dir){
                case 0x9100://¼ýÍ·Ö¸Ïò·µ»ØÖ÷½çÃæ
                    switch(key){
                        case 1: local_dir=0x9160; arrows_dir[0]=0x01; arrows_dir[1]=0x20; break;
                        case 2: local_dir=0x9110; arrows_dir[0]=0x01; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9000; local_dir=0x9000; change_screen_page(0); break;
                        default: break;
                    }
                    break;
                case 0x9110://¼ýÍ·Ö¸Ïò»ðÔÖ¾¯±¨¼ÇÂ¼
                    switch(key){
                        case 1: local_dir=0x9100; arrows_dir[0]=0x01; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9120; arrows_dir[0]=0x01; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9110; local_dir=0x9110; change_screen_page(10); break;
                        default: break;
                    }
                    break;
                case 0x9120://¼ýÍ·Ö¸ÏòÆøÌå¾¯±¨¼ÇÂ¼
                    switch(key){
                        case 1: local_dir=0x9110; arrows_dir[0]=0x01; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9130; arrows_dir[0]=0x01; arrows_dir[1]=0x04; break;
                        case 3: global_dir=0x9120; local_dir=0x9120; change_screen_page(11); break;
                        default: break;
                    }
                    break;
                case 0x9130://¼ýÍ·Ö¸ÏòÁª¶¯¼ÇÂ¼
                    switch(key){
                        case 1: local_dir=0x9120; arrows_dir[0]=0x01; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9140; arrows_dir[0]=0x01; arrows_dir[1]=0x08; break;
                        case 3: global_dir=0x9130; local_dir=0x9130; change_screen_page(12); break;
                        default: break;
                    }
                    break;
                case 0x9140://¼ýÍ·Ö¸Ïò¹ÊÕÏ¼ÇÂ¼
                    switch(key){
                        case 1: local_dir=0x9130; arrows_dir[0]=0x01; arrows_dir[1]=0x04; break;
                        case 2: local_dir=0x9150; arrows_dir[0]=0x01; arrows_dir[1]=0x10; break;    
                        case 3: global_dir=0x9140; local_dir=0x9140; change_screen_page(13); break;
                        default: break;
                    }
                    break;
                case 0x9150://¼ýÍ·Ö¸Ïò´«¸ÐÆ÷Êý¾Ý
                    switch(key){    
                        case 1: local_dir=0x9140; arrows_dir[0]=0x01; arrows_dir[1]=0x08; break;
                        case 2: local_dir=0x9160; arrows_dir[0]=0x01; arrows_dir[1]=0x20; break;
                        case 3: global_dir=0x9150; local_dir=0x9150; change_screen_page(14); break;
                        default: break;
                    }
                    break;
                case 0x9160://¼ýÍ·Ö¸Ïò·ÖÇøÊý¾Ý
                    switch(key){
                        case 1: local_dir=0x9150; arrows_dir[0]=0x01; arrows_dir[1]=0x10; break;
                        case 2: local_dir=0x9100; arrows_dir[0]=0x01; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9160; local_dir=0x9160; change_screen_page(15); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9200://ÏµÍ³ÉèÖÃ½çÃæ
            switch(local_dir){
                case 0x9200://¼ýÍ·Ö¸Ïò·µ»ØÖ÷½çÃæ
                    switch(key){
                        case 1: local_dir=0x9250; arrows_dir[0]=0x02; arrows_dir[1]=0x08; break;
                        case 2: local_dir=0x9220; arrows_dir[0]=0x02; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9000; local_dir=0x9000; change_screen_page(0); break;
                        default: break;
                    }
                    break;
                case 0x9220://¼ýÍ·Ö¸Ïò´òÓ¡»úÉèÖÃ
                    switch(key){
                        case 1: local_dir=0x9200; arrows_dir[0]=0x02; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9230; arrows_dir[0]=0x02; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9220; local_dir=0x9220; change_screen_page(21); break;
                        default: break;
                    }
                    break;
                case 0x9230://¼ýÍ·Ö¸ÏòÌ½²âÆ÷ÊýÁ¿ÉèÖÃ
                    switch(key){
                        case 1: local_dir=0x9220; arrows_dir[0]=0x02; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9240; arrows_dir[0]=0x02; arrows_dir[1]=0x04; break;
                        case 3: global_dir=0x9230; local_dir=0x9230; change_screen_page(22); break;
                        default: break;
                    }
                    break;
                case 0x9240://¼ýÍ·Ö¸Ïò·ÖÇøÊýÁ¿ÉèÖÃ
                    switch(key){
                        case 1: local_dir=0x9230; arrows_dir[0]=0x02; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9250; arrows_dir[0]=0x02; arrows_dir[1]=0x08; break;
                        case 3: global_dir=0x9240; local_dir=0x9240; change_screen_page(23); break;
                        default: break;
                    }
                    break;
                case 0x9250://¼ýÍ·Ö¸ÏòÃð»ðÆ÷ÑÓÊ±ÉèÖÃ
                    switch(key){
                        case 1: local_dir=0x9240; arrows_dir[0]=0x02; arrows_dir[1]=0x04; break;
                        case 2: local_dir=0x9200; arrows_dir[0]=0x02; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9250; local_dir=0x9250; change_screen_page(24); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9500://ÏµÍ³ÐÅÏ¢½çÃæ
            switch(local_dir){
                case 0x9500://¼ýÍ·Ö¸Ïò·µ»ØÖ÷½çÃæ
                    switch(key){
                        case 3: global_dir=0x9000; local_dir=0x9000; change_screen_page(0); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9600://ÏµÍ³¸´Î»½çÃæ
            switch(local_dir){
                case 0x9600://¼ýÍ·Ö¸Ïò·µ»ØÖ÷½çÃæ
                    switch(key){
                        case 1: local_dir=0x9620; arrows_dir[0]=0x06; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9610; arrows_dir[0]=0x06; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9000; local_dir=0x9000; change_screen_page(0); break;
                        default: break;
                    }
                    break;
                case 0x9610://¼ýÍ·Ö¸ÏòÇå³ýÀúÊ·¼ÇÂ¼
                    switch(key){
                        case 1: local_dir=0x9600; arrows_dir[0]=0x06; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9620; arrows_dir[0]=0x06; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9610; local_dir=0x9610; change_screen_page(60); break;
                        default: break;
                    }
                    break;
                case 0x9620://¼ýÍ·Ö¸ÏòÏµÍ³¸´Î»
                    switch(key){
                        case 1: local_dir=0x9610; arrows_dir[0]=0x06; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9600; arrows_dir[0]=0x06; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9620; local_dir=0x9620; change_screen_page(61); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9110://»ðÔÖ¾¯±¨¼ÇÂ¼
            switch(key){
                case 1:  screen_operation_flag = 0x18; break;// »ðÔÖ¾¯±¨ÉÏ·­Ò³
                case 2: screen_operation_flag = 0x19; break;// »ðÔÖ¾¯±¨ÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;//·µ»ØÐÅÏ¢²éÑ¯½çÃæ
                default: break;
            }
            break;
        case 0x9120://ÆøÌå¾¯±¨¼ÇÂ¼
            switch(key){
                case 1:  screen_operation_flag = 0x28; break;// ÆøÌå¾¯±¨ÉÏ·­Ò³
                case 2: screen_operation_flag = 0x29; break;// ÆøÌå¾¯±¨ÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;//·µ»ØÐÅÏ¢²éÑ¯½çÃæ
                default: break;
            }
            break;
        case 0x9130://Áª¶¯¼ÇÂ¼
            switch(key){
                case 1: screen_operation_flag = 0x38; break;// Áª¶¯¼ÇÂ¼ÉÏ·­Ò³
                case 2: screen_operation_flag = 0x39; break;// Áª¶¯¼ÇÂ¼ÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;//·µ»ØÐÅÏ¢²éÑ¯½çÃæ
                default: break;
            }
            break;
        case 0x9140://¹ÊÕÏ¼ÇÂ¼
            switch(key){
                case 1: screen_operation_flag = 0x48; break;// ¹ÊÕÏ¼ÇÂ¼ÉÏ·­Ò³
                case 2: screen_operation_flag = 0x49; break;// ¹ÊÕÏ¼ÇÂ¼ÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;
                default: break;
            }
            break;
        case 0x9150://´«¸ÐÆ÷Êý¾Ý
            switch(key){
                case 1: screen_operation_flag = 0x58; break;// ´«¸ÐÆ÷Êý¾ÝÉÏ·­Ò³
                case 2: screen_operation_flag = 0x59; break;// ´«¸ÐÆ÷Êý¾ÝÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;
                default: break;
            }
            break;
        case 0x9160://·ÖÇøÊý¾Ý
            switch(key){
                case 1: screen_operation_flag = 0x78; break;// ·ÖÇøÊý¾ÝÉÏ·­Ò³
                case 2: screen_operation_flag = 0x79; break;// ·ÖÇøÊý¾ÝÏÂ·­Ò³
                case 3: global_dir=0x9100; local_dir=0x9100; change_screen_page(1); break;//·µ»ØÐÅÏ¢²éÑ¯½çÃæ
                default: break;
            }
            break;
        case 0x9220://´òÓ¡»úÉèÖÃ
            if(key)
            swgPrt("local_dir:%x key:%x arrows_dir[0]:%x arrows_dir[1]:%x\n",local_dir,key,arrows_dir[0],arrows_dir[1]);
            switch(local_dir){
                case 0x9220:
                    switch(key){
                        case 1: local_dir=0x9224; arrows_dir[0]=0x08; arrows_dir[1]=0x08; break;
                        case 2: local_dir=0x9221; arrows_dir[0]=0x08; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9200; local_dir=0x9200; change_screen_page(2); break;
                        default: break;
                    }
                    break;
                case 0x9221:
                    switch(key){
                        case 1: local_dir=0x9220; arrows_dir[0]=0x08; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9222; arrows_dir[0]=0x08; arrows_dir[1]=0x02; break;
                        case 3: all_default_config.print_flag[0] = 1-all_default_config.print_flag[0]; break;
                        default: break;
                    }
                    break;
                case 0x9222:
                    switch(key){
                        case 1: local_dir=0x9221; arrows_dir[0]=0x08; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9223; arrows_dir[0]=0x08; arrows_dir[1]=0x04; break;
                        case 3: all_default_config.print_flag[1] = 1-all_default_config.print_flag[1]; break;
                        default: break;
                    }
                    break;
                case 0x9223:
                    switch(key){
                        case 1: local_dir=0x9222; arrows_dir[0]=0x08; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9224; arrows_dir[0]=0x08; arrows_dir[1]=0x08; break;
                        case 3: all_default_config.print_flag[2] = 1-all_default_config.print_flag[2]; break;
                        default: break;
                    }
                    break;
                case 0x9224:
                    switch(key){
                        case 1: local_dir=0x9223; arrows_dir[0]=0x08; arrows_dir[1]=0x04; break;
                        case 2: local_dir=0x9220; arrows_dir[0]=0x08; arrows_dir[1]=0x00; break;
                        case 3: all_default_config.print_flag[3] = 1-all_default_config.print_flag[3]; break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9230:
            switch(key){
                case 1: if(all_default_config.detector_num_temp<200) all_default_config.detector_num_temp++;break;//Ì½²âÆ÷ÊýÁ¿Ôö¼Ó
                case 2: if(all_default_config.detector_num_temp>0) all_default_config.detector_num_temp--;break;//Ì½²âÆ÷ÊýÁ¿¼õÉÙ
                case 3: global_dir=0x9200; local_dir=0x9200; change_screen_page(2); 
                        all_default_config.detector_default_num = all_default_config.detector_num_temp;
                        screen_operation_flag = 0x68;  // ±£´æÅäÖÃ
                        break;
                default: break;
            }
            break;  
        case 0x9240:
            switch(key){
                case 1: if(all_default_config.ziban_num_temp<ziban_ID_num) all_default_config.ziban_num_temp++;break;//·ÖÇøÊýÁ¿Ôö¼Ó
                case 2: if(all_default_config.ziban_num_temp>0) all_default_config.ziban_num_temp--;break;//·ÖÇøÊýÁ¿¼õÉÙ
                case 3: global_dir=0x9200; local_dir=0x9200; change_screen_page(2); 
                        if (all_default_config.ziban_num_temp > ziban_ID_num) break;
                        all_default_config.ziban_default_num = all_default_config.ziban_num_temp;
                        screen_operation_flag = 0x68;  // ±£´æÅäÖÃ
                        break;
                default: break;
            }   
            break;
        case 0x9250:
            switch(key){
                case 1: if(all_default_config.fire_delay_temp<90) all_default_config.fire_delay_temp++;break;//Ãð»ðÆ÷ÑÓÊ±Ôö¼Ó
                case 2: if(all_default_config.fire_delay_temp>0) all_default_config.fire_delay_temp--;break;//Ãð»ðÆ÷ÑÓÊ±¼õÉÙ
                case 3: global_dir=0x9200; local_dir=0x9200; change_screen_page(2); 
                        all_default_config.fire_delay_default_num = all_default_config.fire_delay_temp;
                        screen_operation_flag = 0x68;  // ±£´æÅäÖÃ
                        break;
                default: break;
            }
            break;
        case 0x9610:
            switch(local_dir){
                case 0x9610:
                    switch(key){
                        case 1: local_dir=0x9612; arrows_dir[0]=0x11; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9611; arrows_dir[0]=0x11; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); break;
                        default: break;
                    }
                    break;
                case 0x9611:
                    switch(key){
                        case 1: local_dir=0x9610; arrows_dir[0]=0x11; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9612; arrows_dir[0]=0x11; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); 
                                screen_operation_flag = 0x66;  // Éè±¸³õÊ¼»¯
                                break;
                        default: break;
                    }
                    break;
                case 0x9612:
                    switch(key){
                        case 1: local_dir=0x9611; arrows_dir[0]=0x11; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9610; arrows_dir[0]=0x11; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        case 0x9620:           
        // swgPrt("###global_dir:%x local_dir:%x arrows_dir[0]:%x arrows_dir[1]:%x\n",global_dir,local_dir,arrows_dir[0],arrows_dir[1]);      
            switch(local_dir){
               case 0x9620:
                    switch(key){
                        case 1: local_dir=0x9622; arrows_dir[0]=0x12; arrows_dir[1]=0x02; break;
                        case 2: local_dir=0x9621; arrows_dir[0]=0x12; arrows_dir[1]=0x01; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); break;
                        default: break;
                    }
                    break;
                case 0x9621:
                    switch(key){
                        case 1: local_dir=0x9620; arrows_dir[0]=0x12; arrows_dir[1]=0x00; break;
                        case 2: local_dir=0x9622; arrows_dir[0]=0x12; arrows_dir[1]=0x02; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); 
                                screen_operation_flag = 0x67;  // ÏµÍ³¸´Î»
                                break;
                        default: break;
                    }
                    break;
                case 0x9622:
                    switch(key){
                        case 1: local_dir=0x9621; arrows_dir[0]=0x12; arrows_dir[1]=0x01; break;
                        case 2: local_dir=0x9620; arrows_dir[0]=0x12; arrows_dir[1]=0x00; break;
                        case 3: global_dir=0x9600; local_dir=0x9600; change_screen_page(6); break;
                        default: break;
                    }
                    break;
                default:
                    local_dir=global_dir;
                    break;
            }
            break;
        default: break;
    }
    
    KEY_screen_dir=0;
}



