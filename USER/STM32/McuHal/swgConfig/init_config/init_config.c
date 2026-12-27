#include "init_config.h"
#include "stm32f2xx.h"
#include "string.h"

// 静态函数声明
static uint8_t Default_Config_IsValid(void); // 检查Flash中的ID配置是否有效
void Config_LoadDefault(void); // 加载默认配置
void Init_Config_Default(Init_Config_t *config); // 初始化配置结构体的默认值
char sys_version_info[32] = {0};
char location_lon[32]={0};
char location_lat[32]={0};
void Init_Sys_Version_Info(void)
{
    char month[4]; 
    int year_int, month_int, day_int, hour_int, minute_int;
    sscanf(__DATE__, "%3s %2d %4d", month, &day_int, &year_int);
    sscanf(__TIME__, "%2d:%2d:%*2s", &hour_int, &minute_int);
    const char *months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                           "Jul","Aug","Sep","Oct","Nov","Dec"};
    for (month_int = 0; month_int < 12; month_int++) {
        if (strcmp(month, months[month_int]) == 0) {
            month_int++;
            break;
        }
    }
    year_int %= 100;
//    sprintf(sys_version_info, "%02d.%02d.%02d.%02d:%02d", 
//           year_int, month_int, day_int, hour_int, minute_int);
    sprintf(sys_version_info, "%02d.%02d.%02d.%02d", 
           year_int, month_int, day_int, hour_int);
		swgPrt("lon:%f,lat:%f\n",all_BL_default_config.lon,all_BL_default_config.lat);
		sprintf(location_lon,"%f",all_BL_default_config.lon);
		sprintf(location_lat,"%f",all_BL_default_config.lat);
		swgPrt("lon:%s\n",location_lon);
		swgPrt("lat:%s\n",location_lat);
		
}

// 全局变量
Init_Config_t all_default_config = {
    .flag = INIT_CONFIG_FLAG,
    .boardId = 1,
    .detector_default_num = 0,
    .detector_num_temp = 0,
    .ziban_default_num = 0,
    .ziban_num_temp = 0,
    .password = 0,
    .print_flag[0] = 0,
    .print_flag[1] = 0,
    .print_flag[2] = 0,
    .print_flag[3] = 0,
    .timestamp=0,
		.update_upload_interval=1,
    .PC_upload_interval = 1,
    .sensor_upload_interval = 10,
    .controller_upload_interval = 10,
    .fire_delay_default_num = 0,
    .fire_delay_temp = 0,
		.imei=0,
//		.imsi=0,
//		.lon = -1,
//		.lat = -1,
//		.firmware_update_addr[0]=0xFF,
}; // 定义一个作用域仅在本文件的全局变量,存储第九扇区中关于板子的所有配置信息

// 全局变量
Init_BL_Config_t all_BL_default_config = {
//		.imei=0,
		.imsi=0,	
		.lon = -1,
		.lat = -1,
		.firmware_update_addr[0]=0xFF
}; // 定义一个BL提供的数据结构体

/**
 * @brief 初始化ID配置
 */
void Config_Init(void)
{
    
    if(!Default_Config_IsValid()) {
        Config_LoadDefault();    // 表示第一次运行
        swgPrt("第一次运行\n");
    } else {
        // 从Flash读取配置
			swgPrt("从内存中读取\n");
        memcpy(&all_default_config, (void*)ADDR_FLASH_SECTOR_9, sizeof(Init_Config_t)); 
    }
    
	// 打印配置信息
	swgPrt("主板ID=%d\n",GetBoardId());
	swgPrt("探测器默认数量=%d\n", all_default_config.detector_default_num);
	swgPrt("密码=%08X\n", all_default_config.password);
	swgPrt("打印标志：\n");
	swgPrt("  火警打印：\t\t%s\n", all_default_config.print_flag[0] == 0 ? "开启" : "关闭");
	swgPrt("  气体报警打印：\t%s\n", all_default_config.print_flag[1] == 0 ? "开启" : "关闭");
	swgPrt("  控制打印：\t\t%s\n", all_default_config.print_flag[2] == 0 ? "开启" : "关闭");
	swgPrt("  故障打印：\t\t%s\n", all_default_config.print_flag[3] == 0 ? "开启" : "关闭");
	swgPrt("imei=%d",all_default_config.imei);
		all_default_config.imei=* ( uint32_t * ) ( 0x1fff7a10 );
		swgPrt(" id_code:%x\n",all_default_config.imei);
    zhuban_status[0] =all_default_config.detector_default_num;
    zhuban_status[1] =all_default_config.ziban_default_num;
    uint16_t year;
    uint8_t month, day, hour, minute, second;
    swgTimestampToTime(all_default_config.timestamp, &year, &month, &day, &hour, &minute, &second);
    swgPrt("上次关闭时间: %04d/%02d/%02d %02d:%02d:%02d\n", year, month, day, hour, minute, second);
}

void Config_BL_Init(void)
{
    

//    if(!Default_Config_IsValid()) {
//        Config_LoadDefault();    // 表示第一次运行
//        swgPrt("第一次运行\n");
//    } else {
        // 从Flash读取配置
			swgPrt("内存中读取BL配置\n");
      memcpy(&all_BL_default_config, (void*)ADDR_FLASH_SECTOR_3, sizeof(all_BL_default_config)); 
//    }
    
		swgPrt("download_addr%s\n",all_BL_default_config.firmware_update_addr);
}

/**
 * @brief 检查Flash中的ID配置是否有效
 * @return 1:有效 0:无效
 */
static uint8_t Default_Config_IsValid(void)
{
    Init_Config_t *pConfig = (Init_Config_t*)ADDR_FLASH_SECTOR_9; 
    return (pConfig->flag == INIT_CONFIG_FLAG);
}

/**
 * @brief 加载默认配置并写入Flash
 */
void Config_LoadDefault(void)
{
    Init_Config_Default(&all_default_config); // 设置默认值
    // 写入新配置到Flash
    // 初始化时间戳为编译时间
    uint16_t year, month, day, hour, minute, second;
    char date_str[12], time_str[9];
    
    // 获取编译时间和日期
    strcpy(date_str, __DATE__);  // 格式如: "Jan 01 2023"
    strcpy(time_str, __TIME__);  // 格式如: "12:34:56"
    
    // 解析月份
    const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    month = 1;
    for (int i = 0; i < 12; i++) {
        if (strncmp(date_str, months[i], 3) == 0) {
            month = i + 1;
            break;
        }
    }
    
    // 解析日期和年份
    day = atoi(&date_str[4]);
    year = atoi(&date_str[7]);
    
    // 解析时分秒
    hour = atoi(&time_str[0]);
    minute = atoi(&time_str[3]);
    second = atoi(&time_str[6]);
    
    // 转换为时间戳
    all_default_config.timestamp = swgTimeToTimestamp(year, month, day, hour, minute, second);
    
     Write_Config_To_Flash(&all_default_config, sizeof(Init_Config_t));
}

/**
 * @brief 获取板子ID
 * @return 当前板子ID
 */
uint8_t GetBoardId(void)
{
    return all_default_config.boardId;
}



/**
 * @brief 将配置写入Flash
 * @param config: 指向要写入的配置结构体的指针
 * @param size: 配置结构体的大小
 */
void Write_Config_To_Flash(void *config, uint32_t size)
{
    // 解锁Flash
    FLASH_Unlock();
    
    // 清除所有标志位
    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
                    FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    
    // 擦除扇区9
    if (FLASH_EraseSector(FLASH_Sector_9, VoltageRange_3) != FLASH_COMPLETE) {
        FLASH_Lock();
        return;
    }
    
    // 写入新配置
    uint32_t *pData = (uint32_t*)config;
    for(uint32_t i = 0; i < size / 4; i++) { 
        if (FLASH_ProgramWord(ADDR_FLASH_SECTOR_9 + (i * 4), pData[i]) != FLASH_COMPLETE) {
            break; // 如果写入失败，退出循环
        }
    }
    // 锁定Flash
    FLASH_Lock();
}

void Write_BL_Config_To_Flash(void *config, uint32_t size)
{
    // 解锁Flash
    FLASH_Unlock();
    
    // 清除所有标志位
    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
                    FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    
    // 擦除扇区9
    if (FLASH_EraseSector(FLASH_Sector_3, VoltageRange_3) != FLASH_COMPLETE) {
        FLASH_Lock();
        return;
    }
    
    // 写入新配置
    uint32_t *pData = (uint32_t*)config;
    for(uint32_t i = 0; i < size / 4; i++) { 
        if (FLASH_ProgramWord(ADDR_FLASH_SECTOR_3 + (i * 4), pData[i]) != FLASH_COMPLETE) {
            break; // 如果写入失败，退出循环
        }
    }
    // 锁定Flash
    FLASH_Lock();
}

/**
 * @brief 初始化配置结构体的默认值
 * @param config: 指向要初始化的配置结构体的指针
 */
void Init_Config_Default(Init_Config_t *config) {
    config->flag = INIT_CONFIG_FLAG;
    config->boardId = 1;
    config->detector_default_num = 0;
	config->password=0;
    config->print_flag[0] = 0;
    config->print_flag[1] = 0;
    config->print_flag[2] = 0;
    config->print_flag[3] = 0;
    config->timestamp = 0;
    config->PC_upload_interval = 1;
    config->sensor_upload_interval = 1;
    config->controller_upload_interval = 20;
    config->update_upload_interval = 1;
    config->detector_num_temp = 0;
    config->ziban_num_temp = 0;
    config->ziban_default_num = 0;
    swgPrt("配置初始化\n");
}

extern int flash_flag1;
extern int flash_flag2;
void save_config(void){
    if(time_tmp[0]!=2020){
        all_default_config.timestamp = swgTimeToTimestamp(time_tmp[0], time_tmp[1], time_tmp[2],
        time_tmp[3], time_tmp[4], 0);
        swgPrt("保存时间: %d-%d-%d %d:%d\n", time_tmp[0], time_tmp[1], time_tmp[2], time_tmp[3], time_tmp[4]);
    }

//    NVIC_InitTypeDef NVIC_InitStructure;
//        NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
//        NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
//        NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
//        NVIC_InitStructure.NVIC_IRQChannelCmd = DISABLE;
//        NVIC_Init(&NVIC_InitStructure);    
		
//		Write_Config_To_Flash(&all_default_config, sizeof(Init_Config_t));
//		Write_Config_To_Flash(&all_default_config, sizeof(Init_Config_t));
		flash_flag1=1;
		flash_flag2=1;
		
    swgPrt("基础信息写入flash\n");
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//        NVIC_Init(&NVIC_InitStructure);        
}


// 提取URL并剔除转义字符'\'
// 参数：
//   firmware_update_addr: 输入的uint8_t数组（存储JSON字符串，长度100）
//   out_url: 输出缓冲区（存储处理后的URL）
//   max_len: 输出缓冲区最大长度（防止溢出）
// 返回值：0=成功，-1=未找到url字段，-2=缓冲区溢出，-3=输入为空
int extract_firmware_url(uint8_t firmware_update_addr[100], uint8_t* out_url, uint16_t max_len) {
    // 检查输入参数有效性
    if (firmware_update_addr == NULL || out_url == NULL || max_len == 0) {
        return -3;
    }

    // 步骤1：将uint8_t数组转换为const char*，用于字符串函数
    const char* json_str = (const char*)firmware_update_addr;

    // 步骤2：定位"url":"字段
    const char* url_key = "\"url\":\"";
    const char* url_start = strstr(json_str, url_key);
    if (url_start == NULL) {
        return -1;  // 未找到url字段
    }

    // 跳过"url":"，指向URL内容起始位置（偏移7个字符）
    url_start += strlen(url_key);

    // 步骤3：找到URL结束的双引号
    const char* url_end = strchr(url_start, '"');
    if (url_end == NULL) {
        return -1;  // 未找到结束标记，格式错误
    }

    // 计算原始URL长度（含转义符）
    uint16_t raw_url_len = url_end - url_start;
    if (raw_url_len >= max_len) {
        return -2;  // 输出缓冲区不足
    }

    // 步骤4：剔除'\'并复制到输出缓冲区
    uint16_t out_idx = 0;
    for (uint16_t i = 0; i < raw_url_len; i++) {
        if (url_start[i] == '\\') {  // 跳过转义符
            continue;
        }
        // 复制有效字符（确保不超过缓冲区）
        out_url[out_idx++] = (uint8_t)url_start[i];
        if (out_idx >= max_len - 1) {  // 预留结束符位置
            return -2;
        }
    }
    out_url[out_idx] = '\0';  // 添加字符串结束符

    return 0;
}
