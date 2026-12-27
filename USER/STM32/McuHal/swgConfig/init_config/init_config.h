#ifndef __INIT_CONFIG_H
#define __INIT_CONFIG_H

#include "stm32f2xx.h"
#include "swgGlobals.h"

// Flash 扇区定义
#define ADDR_FLASH_SECTOR_9     ((uint32_t)0x080A0000) /* Base @ of Sector 9, 128 Kbytes ID存储 */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 9, 128 Kbytes ID存储 */


// ID配置标志
#define INIT_CONFIG_FLAG          0x55AA55AA    // 初始化标志
#define MAX_BOARD_ID           20             // 最大ID值
extern char sys_version_info[];
extern char location_lon[];
extern char location_lat[];
// ID配置结构体
typedef struct {
    uint32_t flag;     // 初始化标志
    uint8_t  boardId;  // 板子ID (0-20)
    uint8_t  detector_default_num; // 新增字段：探测器默认数量
	
    uint8_t detector_num_temp;
    uint8_t ziban_num_temp;
    uint8_t ziban_default_num;
    uint32_t password; // 新增字段：密码
    uint8_t  print_flag[4];//0：火警；1：气体报警；2：控制；3：故障，  标志位位0表示打印，1表示不打印
    uint32_t timestamp;  
		uint8_t  update_upload_interval;
    uint8_t  PC_upload_interval;
    uint8_t  sensor_upload_interval;
    uint8_t  controller_upload_interval;
    uint8_t  fire_delay_default_num;
    uint8_t  fire_delay_temp;
		uint32_t  imei;
//		uint64_t  imsi;
//		float lon;
//		float lat;
//		uint8_t  firmware_update_addr[100];
	
} Init_Config_t;

//主程序给到boot程序的配置信息，涉及到两边都用的信息存在这里，存在flash 3区
typedef struct {
//		uint32_t  imei;
		uint64_t  imsi;
		float lon;
		float lat;
		uint8_t  firmware_update_addr[100];
		uint8_t  data_communicate_addr[100];	//主板与云平台数据交互IP
		uint16_t data_communicate_port;				//主板与云平台数据交互PORT
} Init_BL_Config_t;

extern Init_Config_t all_default_config;
extern Init_BL_Config_t all_BL_default_config;

// 函数声明
void Init_Sys_Version_Info(void);
void Config_Init(void); // 初始化配置
void Config_BL_Init(void); // 初始化配置
uint8_t GetBoardId(void); // 获取当前板子ID
void Write_Config_To_Flash(void *config, uint32_t size); // 将配置写入Flash
void Write_BL_Config_To_Flash(void *config, uint32_t size);
void Init_Config_Default(Init_Config_t *config);
void save_config(void);
void Config_LoadDefault(void);
int extract_firmware_url(uint8_t firmware_update_addr[100], uint8_t* out_url, uint16_t max_len);

#endif

