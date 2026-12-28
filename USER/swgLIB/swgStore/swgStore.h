#ifndef _swgSTORE_H
#define _swgSTORE_H
#include "swgTime.h"
#include "swgGlobals.h"
#include "relay.h"



#define FLASH_USER_START_ADDR   ADDR_FLASH_SECTOR_10   /* Start @ of user Flash area */
#define FLASH_USER_END_ADDR     ADDR_FLASH_SECTOR_11   /* End @ of user Flash area */

/* Base address of the Flash sectors */
#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000) /* Base @ of Sector 0, 16 Kbytes */
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000) /* Base @ of Sector 1, 16 Kbytes */
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000) /* Base @ of Sector 2, 16 Kbytes */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 3, 16 Kbytes */
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000) /* Base @ of Sector 4, 64 Kbytes */
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000) /* Base @ of Sector 5, 128 Kbytes 运行				*/
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000) /* Base @ of Sector 6, 128 Kbytes 备份				*/
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000) /* Base @ of Sector 7, 128 Kbytes 参数更新				*/
#define ADDR_FLASH_SECTOR_8     ((uint32_t)0x08080000) /* Base @ of Sector 8, 128 Kbytes 				*/
#define ADDR_FLASH_SECTOR_9     ((uint32_t)0x080A0000) /* Base @ of Sector 9, 128 Kbytes 				*/
#define ADDR_FLASH_SECTOR_10    ((uint32_t)0x080C0000) /* Base @ of Sector 10, 128 Kbytes 日志		*/
#define ADDR_FLASH_SECTOR_11    ((uint32_t)0x080E0000) /* Base @ of Sector 11, 128 Kbytes 绑定关系			*/

typedef struct
{
	INT8U 	myID;		//
	INT8U   tmp1[3];
	INT16U 	speedChuanSongZuo,speedChuanSongYou,speedChuanSongYouSan,speedChuanSong2,speedChuanSong3,speedChuanSong3San;
	INT16U 	speedGun1,speedGun2,speedGun3;
	INT16U  tmp11;
	INT8U 	posLastTanLiag;
	INT8U 	tmp2[3];
	INT8U 	tempCritical;
	INT8U 	tempUgent;
	INT8U 	tmp3[2];
	INT8U	speedTanLiang[8];
	INT8U	speedChengDui[4];

	#if RunLiang3
	INT16U  waterHigh[4];		//润粮机3用
	INT16U  waterTemp[4];		//润粮机3用

	INT16U  waterVol[4];		//润粮机3用
	INT16U  waterTime[4];		//润粮机3用
	
	INT8U   runLiangLun;
	INT8U   fRunHengWen;
	INT8U   tmp4[2];
	#endif
}STRCT_STORE;


// 添加当前查看位置的记录
typedef struct {
    uint8_t current_index[6];  // 每种类型当前查看的位置
} history_view_pos;

extern STRCT_STORE strctStore;
extern history_view_pos History_View;
void swgInitStoreVar(void);
void storeData(void);
#ifndef max_trig
#define max_trig 500
#endif

#define FLASH_START_ADDRESS 0x080E0000  // 假设写入地址，从0x08008000开始

void WriteArrayToFlash(uint8_t array[][max_trig], uint32_t startAddress) ;

uint8_t ReadFlashByte(uint32_t address) ;
void test_storeData(void);



//================================================
/**
 * @brief 历史记录类型定义
 * 
 * 1. 故障记录 (fault_type = 0)
 *    - ID: 设备ID
 *    - data[0]: 保留
 *    - data[1]: 1=故障发生, 0=故障消失
 * 
 * 2. 警告记录 (warning_type = 1)
 *    - ID: 设备ID
 *    - data[0]: 保留
 *    - data[1]: 1=警告发生, 0=警告消失
 * 
 * 3. 控制记录 (control_type = 2)
 *    - ID: 控制器ID
 *    - data[0]: 保留
 *    - data[1]: 控制值
 * 
 * 4. 传感器记录 (sensor_type = 3)
 *    - ID: 传感器ID (100-299)
 *    - data[0]: 传感器类型
 *      + 0: 温度传感器
 *      + 1: CO传感器
 *      + 2: 烟雾传感器
 *      + 3: H2传感器
 *      + 4: VOC传感器
 *    - data[1]: 报警等级(0-4)
 * 
 * 5. 触发记录 (trig_type = 4)
 *    - ID: 触发器ID
 *      + 0-31: 网页触发
 *      + 32-max_trig: 主板IO输入等其他触发
 *    - data[0]: 保留
 *    - data[1]: 1=触发, 0=消失
 * 
 * 6. 输出记录 (out_type = 5)
 *    - ID: 输出通道ID
 *      + 1-8: 主板继电器
 *      + ziban_OUT_base+2*i: 子板继电器0
 *      + ziban_OUT_base+2*i+1: 子板继电器1
 *    - data[0]: 保留
 *    - data[1]: 1=开启, 0=关闭
 */
// 添加宏定义
#define HISTORY_MAX_COUNT 200   // 历史记录最大数量
#define HISTORY_DATA_LEN 2   // 历史记录数据长度

typedef struct{
	uint32_t timestamp;  
	uint8_t source;      
	uint8_t ID;         
	uint8_t data[HISTORY_DATA_LEN];    // 使用宏定义替代硬编码的3
}history_unit;

typedef struct {
    // 1. 故障记录
    history_unit faults[HISTORY_MAX_COUNT];
    uint8_t faults_begin;
    uint8_t faults_len;
    
    // 2. 警告记录
    history_unit warning[HISTORY_MAX_COUNT];
    uint8_t warning_begin;
    uint8_t warning_len;
    
    // 3. 控制记录
    history_unit control[HISTORY_MAX_COUNT];
    uint8_t control_begin;
    uint8_t control_len;
    
    // 4. 传感器记录
    history_unit sensor[HISTORY_MAX_COUNT];
    uint8_t sensor_begin;
    uint8_t sensor_len;
    
    // 5. 触发记录
    history_unit trig[HISTORY_MAX_COUNT];
    uint8_t trig_begin;
    uint8_t trig_len;
    
    // 6. 输出记录
    history_unit out[HISTORY_MAX_COUNT];
    uint8_t out_begin;
    uint8_t out_len;
} log_history;

extern log_history Log_history;

/**
 * @brief 初始化历史记录结构体
 * @details 将所有begin和len置零，并清空所有历史记录数组
 */
void init_log_history(void);

/**
 * @brief 存储一条历史记录
 * @param type 记录类型：0-故障，1-警告，2-控制，3-传感器，4-触发，5-输出
 * @param id 记录ID
 * @param data 数据数组指针，长度为HISTORY_DATA_LEN
 * @details 使用环形缓冲区方式存储，当达到最大长度时会覆盖最早的记录
 *          时间戳自动从系统时间获取
 */

//历史记录类型
// #define fault_type 0
// #define warning_type 1
// #define control_type 2
// #define sensor_type 3
// #define trig_type 4
// #define trig_appear 1
// #define trig_disappear 0
// #define out_type 5
void store_history_record(uint8_t type, uint8_t id, uint8_t* data);

/**
 * @brief 系统启动时的历史记录初始化
 * @details 检查Flash中是否存在有效数据(0x55AA55AA)
 *          如果存在，则从Flash读取数据到全局变量
 *          如果不存在，则调用init_log_history初始化结构体
 */
void swgInitLogHistory(void);


/**
 * @brief 将历史记录保存到Flash
 * @note 当flash_write_flag置位时调用
 */
void swgSaveHistoryToFlash(void);

/**
 * @brief 擦除历史记录Flash扇区
 */
void swgEraseHistoryFlash(void);

/**
 * @brief 检查并保存历史记录??Flash
 * @return BOOLEAN 1-执行完成, 0-正在执行
 */
BOOLEAN swgCheckAndSaveHistory(void);

void reset_save_history(void);

/* Flash存储相关定义 */
#define HISTORY_FLASH_SECTOR    FLASH_Sector_10  // 使用的Flash扇区
#define HISTORY_FLASH_ADDR      ADDR_FLASH_SECTOR_10   // 使用之前定义的扇区地址

/**
 * @brief 擦除历史记录Flash扇区
 */
void swgEraseHistoryFlash(void);

/**
 * @brief 将历史记录保存到Flash
 */
void swgSaveHistoryToFlash(void);

//打印历史记录
int dequeue_log(void);
void printer_finish_reset(void);

/**
 * @brief 历史记录浏览相关函数声明
 */

// 历史记录类型定义
#define warning_type    1   //火灾报警类型
#define sensor_type     2   //气体报警类型
#define control_type    3   //联动类型
#define fault_type      4   //故障类型
#define trig_type       5   //触发类型
#define out_type        6   //输出类型

// 函数声明
void print_history(history_unit* record);	//打印历史记录
int get_history_record(uint8_t source, uint8_t index, history_unit* record);	//获取source来源的第index条历史记录
int reset_history_view(uint8_t source);//将查询某个来源的历史记录的指针重置为0
int page_forward(uint8_t source);//向前翻页
int page_backward(uint8_t source);//向后翻页


int view_previous_record(uint8_t source, history_unit* record);//查询前一条历史记录
int view_current_record(uint8_t source, history_unit* record);//查询当前历史记录
void browse_history(uint8_t source);//打印某个来源的所有历史记录
int view_later_record(uint8_t source, history_unit* record);//查询后一条记录

// 如果history_unit结构体和log_history结构体未在其他地方定义，也需要在这里声明
extern log_history Log_history;

BOOLEAN checkArrayFlashValid(uint32_t address);

// 添加函数声明
int get_record_number(uint8_t source);  // 获取当前查看的是第几条记录
int get_record_len(uint8_t source);  // 获取当前查看的是第几条记录
#endif
