#include "swgGlobals.h"
#include "swgStore.h"

STRCT_STORE strctStore;



/**
  * @brief  Gets the sector of a given address
  * @param  None
  * @retval The sector of a given address
  */
uint32_t GetSector(uint32_t Address)
{
  uint32_t sector = 0;
  
  if((Address < ADDR_FLASH_SECTOR_1) && (Address >= ADDR_FLASH_SECTOR_0))
  {
    sector = FLASH_Sector_0;  
  }
  else if((Address < ADDR_FLASH_SECTOR_2) && (Address >= ADDR_FLASH_SECTOR_1))
  {
    sector = FLASH_Sector_1;  
  }
  else if((Address < ADDR_FLASH_SECTOR_3) && (Address >= ADDR_FLASH_SECTOR_2))
  {
    sector = FLASH_Sector_2;  
  }
  else if((Address < ADDR_FLASH_SECTOR_4) && (Address >= ADDR_FLASH_SECTOR_3))
  {
    sector = FLASH_Sector_3;  
  }
  else if((Address < ADDR_FLASH_SECTOR_5) && (Address >= ADDR_FLASH_SECTOR_4))
  {
    sector = FLASH_Sector_4;  
  }
  else if((Address < ADDR_FLASH_SECTOR_6) && (Address >= ADDR_FLASH_SECTOR_5))
  {
    sector = FLASH_Sector_5;  
  }
  else if((Address < ADDR_FLASH_SECTOR_7) && (Address >= ADDR_FLASH_SECTOR_6))
  {
    sector = FLASH_Sector_6;  
  }
  else if((Address < ADDR_FLASH_SECTOR_8) && (Address >= ADDR_FLASH_SECTOR_7))
  {
    sector = FLASH_Sector_7;  
  }
  else if((Address < ADDR_FLASH_SECTOR_9) && (Address >= ADDR_FLASH_SECTOR_8))
  {
    sector = FLASH_Sector_8;  
  }
  else if((Address < ADDR_FLASH_SECTOR_10) && (Address >= ADDR_FLASH_SECTOR_9))
  {
    sector = FLASH_Sector_9;  
  }
  else if((Address < ADDR_FLASH_SECTOR_11) && (Address >= ADDR_FLASH_SECTOR_10))
  {
    sector = FLASH_Sector_10;  
  }
  else/*(Address < FLASH_END_ADDR) && (Address >= ADDR_FLASH_SECTOR_11))*/
  {
    sector = FLASH_Sector_11;  
  }

  return sector;
}


uint32_t StartSector = 0, EndSector = 0, SectorCounter = 0;


#if 1
#define WORD INT16U
#define u32  INT32U

#define P_DAT_TO_STORE		(&strctStore)	//数组直接用名称，变量采用&
#define TYPE_DAT_TO_STORE	STRCT_STORE
#define NUM_DAT_TO_STORE	1//(MAX_SCAN+1)

#define SIZE_STORE ((INT32U)(sizeof(TYPE_DAT_TO_STORE)*NUM_DAT_TO_STORE))
#define NUM_PAGE_STORE	1 //(((SIZE_STORE) >> 10) + 1)		//要多出来一页吧，不能用去尾泿
//R8T6 每页1K-0x0400, RCT6 每页2K-0x0800
#define PageSize   2048 //((INT16U)0x800)	

//STM32F103R8T6 64K,  最大0x0801 0000
//STM32F103RCT6 256K, 最大0x0804 0000
//#define StartAddr  ((INT32U)0x0803F000)	//留下4K存储数据 1 0000 - 0 1000 = 0 F000
#define StartAddr  (FLASH_USER_START_ADDR)	//
#define TEMP_HIGH	0x01
void storeData(void)
{
	INT8U FLASHStatus = FLASH_COMPLETE;
	WORD len=0; 
	u32 *pDat = (u32 *)P_DAT_TO_STORE;
	//u32 EraseCounter = 0x0;		//要用32位的，否则下面乘出来会有问题

	swgEnterCrt;

	#if 1
	//1. 解锁
	FLASH_Unlock();

	//2. 擦除
	FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
					FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR|FLASH_FLAG_PGSERR); 
	
	StartSector = GetSector(FLASH_USER_START_ADDR);
	EndSector = GetSector(FLASH_USER_END_ADDR);
	//swgPrt("st=%x,%x\n",StartSector,EndSector);
	
	for (SectorCounter = StartSector; SectorCounter < EndSector; SectorCounter += 8)
	{
	  	if (FLASH_EraseSector(SectorCounter, VoltageRange_3) != FLASH_COMPLETE)
	  	{ 
			while (1)		//擦除报错了
			{
				LAMP_TOG;
				swgDelay1ms(50);	
			}
	  	}
	}
	
	//3. 写数据
	while((len < SIZE_STORE) && (FLASHStatus == FLASH_COMPLETE))
	{
		FLASHStatus = FLASH_ProgramWord((StartAddr+len), (pDat[len>>2]));	//我靠＿2位的
		len+=4;
	}

	FLASH_ProgramWord((StartAddr+SIZE_STORE), 0x55AA);	//标志使最吿6个字芿

	//4. 烧录结束，加锁
	FLASH_Lock(); 

	swgExitCrt;

	swgPrt("存储完毕!\n");	
	
	#endif

}

void getData()
{
#if 1
	WORD len=0;
	u32  *pDat = (u32 *)P_DAT_TO_STORE;
	//int j;

	swgEnterCrt;

	while(len < SIZE_STORE)
	{
		pDat[len>>2] = *((u32 *)(StartAddr+len));
		len+=4;
	}

	//swgPrt("yy=%X,%X\n",pDat[0],pDat[1]);
	//swgPrt("yy=%X,%X\n",pDat[0],pDat[1]);

	swgExitCrt;
#endif
}

BOOLEAN isStored()
{
	if(((WORD)(*((u32 *)(StartAddr+SIZE_STORE)))) == 0x55AA )
		return true;
	else
		return false;
}
#endif


void swgInitStoreVar(void)
{	
	if(isStored ())
	{
		//swgPrt("\n\n已存储数据\n");
		getData();
		swgPrt("\n\nMyID=%02X\n",strctStore.myID);
	}
	else
	{
		swgPrt("\n\n重新初始化\n");

		if((sizeof(strctStore))%4)		//非4对齐，报错！！！
		{
			swgPrt("！！！严重错误，存储字节%d不为4的整数倍，请填充！！！",(sizeof(strctStore)));
			return;
		}

		strctStore.myID = swgCANID;

		storeData ();
	}
}




void WriteArrayToFlash(uint8_t array[2*l_max_num+1][max_trig], uint32_t startAddress) {
    uint32_t currentAddress = startAddress;
    uint32_t i, j;
    
    // 1. 解锁Flash
    FLASH_Unlock();
    
    // 2. 清除标志位
    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
                    FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    
    // 3. 擦除Flash扇区
    FLASH_EraseSector(FLASH_Sector_11, VoltageRange_3);
    
    // 4. 首先写入标识头 (0x55AA55AA)
    FLASH_ProgramWord(currentAddress, 0x55AA55AA);
    currentAddress += 4; // 偏移4字节
    
    // 5. 循环遍历二维数组，按字节写入Flash
    for (i = 0; i < 2*l_max_num+1; i++) {
        for (j = 0; j < max_trig; j++) {
            FLASH_ProgramByte(currentAddress, array[i][j]);
            currentAddress += 1;
            
            // 等待Flash操作完成
            while (FLASH_GetStatus() != FLASH_COMPLETE);
        }
    }
    
    swgPrt("Write array to flash complete\n");
    
    // 6. 锁定Flash
    FLASH_Lock();
}

// 添加一个读取函数来检查标识头
uint8_t CheckArrayFlashValid(uint32_t startAddress) {
    uint32_t flag = *((volatile uint32_t*)startAddress);
    return (flag == 0x55AA55AA);
}

// 修改读取函数，考虑头部偏移
uint8_t ReadArrayFromFlash(uint8_t array[2*l_max_num+1][max_trig], uint32_t startAddress) {
    // 首先检查标识头
    if (!CheckArrayFlashValid(startAddress)) {
        return 0; // 返回失败
    }
    
    // 计算数据起始地址（跳过标识头）
    uint32_t currentAddress = startAddress + 4;
    uint32_t i, j;
    
    // 读取数据
    for (i = 0; i < 2*l_max_num+1; i++) {
        for (j = 0; j < max_trig; j++) {
            array[i][j] = *((volatile uint8_t*)currentAddress);
            currentAddress += 1;
        }
    }
    
    return 1; // 返回成功
}

uint8_t ReadFlashByte(uint32_t address) {
    // 直接读取 Flash 中的字节
    return *((volatile uint8_t*)address);
}


//================================================
#define LOG_QUEUE_SIZE 300
// 普通记录的上限不变。满队列时为本次复位记录留一格。
#define PRINT_SLOTS (LOG_QUEUE_SIZE + 1)
static history_unit print_log_queue[PRINT_SLOTS];
static uint16_t log_write_index;
static uint16_t log_read_index;
static volatile uint16_t log_count;

// 中断和前台都可入队。仅在更新队列时保护共享状态。
void enqueue_log(history_unit* record) {
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (log_count < LOG_QUEUE_SIZE ||
        (log_count == LOG_QUEUE_SIZE && record->source == control_type &&
         record->ID == 0 && record->data[0] == 1 && record->data[1] == 3)) {
        print_log_queue[log_write_index] = *record;
        log_write_index = (log_write_index + 1) % PRINT_SLOTS;
        log_count++;
    }
    __set_PRIMASK(mask);
}

// 将history_unit解析为可读字符串
//打印机专用
void parse_history_to_string(history_unit* record, char* output_str, int max_len) {
    uint16_t year;
    uint8_t month, day, hour, minute, second;
    char temp_str[64];

    if (max_len <= 0) return;
    output_str[0] = 0;  // 未匹配到打印模板时，不能重发上一条
    
    // 转换时间戳
    swgTimestampToTime(record->timestamp, &year, &month, &day, &hour, &minute, &second);
    
    // 先格式化时间字符串
    snprintf(temp_str, sizeof(temp_str), 
             "当前时间%d/%d/%d %02d:%02d:%02d\n",
             year, month, day, hour, minute, second);
    
    // 根据不同类型处理消息内容
    switch(record->source) {
        case fault_type:
            if(record->ID==41&&record->data[0]==41){
                switch(record->data[1]){
                    case 41:
                        snprintf(output_str,max_len,"%s主电故障\n",temp_str);
                        break;
                    case 40:
                        snprintf(output_str,max_len,"%s恢复主电工作\n",temp_str);
                        break;
                    case 42:
                        snprintf(output_str,max_len,"%s备电故障\n",temp_str);
                        break;
                }
                break;                
            }
            if(record->ID <= 200&&record->data[0]==0) {
                // 根据data[1]判断故障类型
                switch(record->data[1]) {
                    case 0:
                        snprintf(output_str, max_len, "%s探测器%d号正常\n",  temp_str, record->ID);
                        break;
                    case 1:
                        snprintf(output_str, max_len, "%s探测器%d号灭火器启动\n",  temp_str, record->ID);
                        break;
                    case 2:
                        snprintf(output_str, max_len, "%s探测器%d号故障\n",   temp_str, record->ID);
                        break;
                    case 3:
                        snprintf(output_str, max_len, "%s探测器%d号硬件故障\n",   temp_str, record->ID);
                        break;
                    case 4:
                        snprintf(output_str, max_len, "%s探测器%d号初始化\n", temp_str, record->ID);
                        break;
                    default:
                        break;
                }
            }
            if(record->ID<=200&&record->data[0]==1){
                snprintf(output_str, max_len, "%s探测器%d离线\n", temp_str, record->ID);
                break;
            }
            else if(record->ID<200&&record->ID>0&&record->data[0]==2){
                snprintf(output_str, max_len, "%s控制器%d离线\n", temp_str, record->ID);
                swgPrt("打印机离线打印情况：%s\n",output_str);
                break;
            }
            if(record->data[0]==2){
                if(record->data[1]==1){
                    snprintf(output_str, max_len, "%scan1总线错误\n", temp_str);
                }
                else if(record->data[1]==2){
                    snprintf(output_str, max_len, "%scan2总线错误\n", temp_str);
                }
                break;
            }
            break;
            
        case warning_type:
            if(record->data[0] == 11) {  // 主板触发
                uint8_t display_id = record->ID - 31;
                snprintf(output_str, max_len, "%s主机%d号出现火情\n",
                        temp_str, display_id);
            }
            else if(record->data[0] == 40) {  // 手动报警触发
                snprintf(output_str, max_len, "%s手动报警触发\n", temp_str);
            }
            else if(record->data[0] == 33) {  // 子板触发
                uint8_t board_id = record->ID / 3;  // 获取子板ID
                uint8_t input_id = record->ID % 3;  // 获取输入端口号
                snprintf(output_str, max_len, "%s%d号分区%d号警报\n",temp_str,board_id, input_id + 1);
                // swgPrt("分区警报打印情况：%s\n",output_str);
            }
            else if(record->data[0] == 51){
                snprintf(output_str, max_len, "%s探测器%d温度报警\n", temp_str, record->ID);
            }  
            else if(record->data[0] == 52){
                snprintf(output_str, max_len, "%s探测器%d烟雾报警\n", temp_str, record->ID);
            }
            else if(record->data[0] == 53){
                snprintf(output_str, max_len, "%s探测器%d报警\n", temp_str, record->ID);
            }
            break;
            
        case control_type:
            if(record->data[0] == 1) {
                if(record->data[1] == 1) {
                    snprintf(output_str, max_len, "%s用户点击自检\n", temp_str);
                }
                else if(record->data[1] == 2) {
                    output_str[0] = '\0';
                    snprintf(output_str, max_len, "%s用户点击消音\n", temp_str);
                }
                else if(record->data[1] == 3) {
                    output_str[0] = '\0';
                    snprintf(output_str, max_len, "%s用户点击复位\n", temp_str);
                }
            }
            else if(record->data[0] == 2){
                switch(record->data[1]){
                    case 1:
                        snprintf(output_str, max_len, "%s用户点击手动报警\n", temp_str);
                        break;
                    case 2:
                        snprintf(output_str, max_len, "%s用户点击紧急启动 \n", temp_str);
                        break;
                    case 3:
                        snprintf(output_str, max_len, "%s用户点击紧急停止 \n", temp_str);
                        break;
                    case 4:
                        snprintf(output_str, max_len, "%s用户点击主机上紧急启动\n", temp_str);
                        break;
                    case 5:
                        snprintf(output_str, max_len, "%s用户点击主机上紧急停止 \n", temp_str);
                        break;
                    case 6:
                        if(record->ID == 1){
                            snprintf(output_str, max_len, "%s自动模式\n", temp_str);
                        }
                        else if(record->ID == 0){
                            snprintf(output_str, max_len, "%s手动模式\n", temp_str);
                        }
                        break;
                    default:
                        snprintf(output_str, max_len, "%s用户点击未知按钮操作\n", temp_str);
                        break;
                }
            }
            else if(record->data[0] == 3){
                if(record->data[1] == 1){
                    snprintf(output_str, max_len, "%s灭火器启动\n", temp_str);
                }
                else if(record->data[1] == 0){
                    snprintf(output_str, max_len, "%s灭火器停止\n", temp_str);
                }
            }
            else if(record->data[0] == 4){
                if(record->data[1] == 11){
                    snprintf(output_str, max_len, "%s%d号分区1号输出开启\n", temp_str, record->ID);
                }
                else if(record->data[1] == 10){
                    snprintf(output_str, max_len, "%s%d号分区1号输出关闭\n", temp_str, record->ID);
                }
                else if(record->data[1] == 21){
                    snprintf(output_str, max_len, "%s%d号分区2号输出开启\n", temp_str, record->ID);
                }
                else if(record->data[1] == 20){
                    snprintf(output_str, max_len, "%s%d号分区2号输出关闭\n", temp_str, record->ID);
                }
            }
            break;
            
        case sensor_type:
            if(record->data[0] == 1){
                snprintf(output_str, max_len, "%s%d号CO报警\n", temp_str, record->ID);
            }
            else if(record->data[0] == 2){
                snprintf(output_str, max_len, "%s%d号H2报警\n", temp_str, record->ID);
            }
            else if(record->data[0] == 3){
                snprintf(output_str, max_len, "%s%d号VOC报警\n", temp_str, record->ID);
            }
            break;
            
        case trig_type:
            snprintf(output_str, max_len, "%s%d号触发%s\n",
                    temp_str, record->ID, 
                    record->data[0] == 1 ? "触发" : "触发消失");
            break;
            
        case out_type:
            snprintf(output_str, max_len, "%s%d号输出%s\n",
                    temp_str, record->ID,
                    record->data[1] == 1 ? "开启" : "关闭");
            break;
            
        default:
            snprintf(output_str, max_len, "%s未知类型记录\n", temp_str);
            break;
    }
}

// 只有前台出队。发送区由 UART5 持有，格式化和等待 DMA 时不关中断。
static uint8_t begin_ticket = 1;
static uint32_t last_log_sequence;
static history_unit last_sent_log;
static int print_next_log(uint8_t resetting) {
    static char gbk_buffer_print[200];

    if (log_count > 0) {
        uint32_t mask;
        parse_history_to_string(&print_log_queue[log_read_index],
                                gbk_buffer_print, sizeof(gbk_buffer_print));
        if (gbk_buffer_print[0]) {
            if (!UART5_PrintText(gbk_buffer_print, begin_ticket)) return 0;
            if (resetting) {
                if (!UART5_FinishPrint()) return 0;
            } else {
                last_log_sequence = UART5_PrintSequence();
                last_sent_log = print_log_queue[log_read_index];
            }
            begin_ticket = 0;
        }

        mask = __get_PRIMASK();
        __disable_irq();
        log_read_index = (log_read_index + 1) % PRINT_SLOTS;
        log_count--;
        __set_PRIMASK(mask);
        return 1;
    }
    if (!begin_ticket && UART5_PrintText("\n\n", 0)) begin_ticket = 1;
    return 0;
}
int dequeue_log(void)
{
    return print_next_log(0);
}

//历史记录打印
void print_history(history_unit* record) {    
    enqueue_log(record);
}

// 只使用本次复位已经擦写过的历史扇区。原历史数据的地址和布局保持不变。
// 续打区按字存储：格式标记、已领取标记、数量、CRC32、按出队顺序排列的记录。
#define PRINT_RESUME_ADDR (HISTORY_FLASH_ADDR + 4u + sizeof(log_history))
#define PRINT_RESUME_MAGIC 0x50525401u
#define PRINT_HEADER_WORDS 4u
#define PRINT_RECORD_WORDS (sizeof(history_unit) / sizeof(uint32_t))
typedef char print_region_fits[
    (sizeof(history_unit) == 8 && sizeof(log_history) % 4 == 0 &&
     4u + sizeof(log_history) + PRINT_HEADER_WORDS * 4u + sizeof(print_log_queue)
     <= ADDR_FLASH_SECTOR_11 - ADDR_FLASH_SECTOR_10) ? 1 : -1];
static volatile uint32_t reset_print_errors;

static uint32_t print_crc_word(uint32_t crc, uint32_t word)
{
    crc ^= word;
    for (unsigned i = 0; i < 32; ++i) {
        crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
    }
    return crc;
}

static uint8_t print_store_word(unsigned index, uint32_t value)
{
    uintptr_t addr = PRINT_RESUME_ADDR + index * sizeof(uint32_t);
    if (*(volatile uint32_t *)addr != 0xFFFFFFFFu) return 0;
    return FLASH_ProgramWord(addr, value) == FLASH_COMPLETE &&
           *(volatile uint32_t *)addr == value;
}

static uint8_t save_print_queue(void)
{
    const volatile uint32_t *p = (const volatile uint32_t *)PRINT_RESUME_ADDR;
    unsigned count = log_count;
    unsigned at = PRINT_HEADER_WORDS;
    uint32_t crc = print_crc_word(0xFFFFFFFFu, count);
    if (!count) return 1;
    if (count > PRINT_SLOTS || p[0] != 0xFFFFFFFFu || p[1] != 0xFFFFFFFFu ||
        *(volatile uint32_t *)HISTORY_FLASH_ADDR != 0x55AA55AAu) return 0;

    FLASH_Unlock();
    for (unsigned i = 0; i < count; ++i) {
        uint32_t words[PRINT_RECORD_WORDS];
        memcpy(words, &print_log_queue[(log_read_index + i) % PRINT_SLOTS], sizeof(words));
        for (unsigned j = 0; j < PRINT_RECORD_WORDS; ++j) {
            crc = print_crc_word(crc, words[j]);
            if (!print_store_word(at++, words[j])) goto failed;
        }
    }
    // 最后提交标记，断电或写入失败不会把半张队列识别成有效记录。
    if (!print_store_word(2, count) || !print_store_word(3, ~crc) ||
        !print_store_word(0, PRINT_RESUME_MAGIC)) goto failed;
    FLASH_Lock();
    return 1;
failed:
    FLASH_Lock();
    return 0;
}

static void restore_print_queue(void)
{
    const volatile uint32_t *p = (const volatile uint32_t *)PRINT_RESUME_ADDR;
    if (p[0] != PRINT_RESUME_MAGIC || p[1] != 0xFFFFFFFFu) return;
    unsigned count = p[2];
    if (!count || count > PRINT_SLOTS || log_count) return;
    uint32_t crc = print_crc_word(0xFFFFFFFFu, count);
    for (unsigned i = 0; i < count * PRINT_RECORD_WORDS; ++i) {
        crc = print_crc_word(crc, p[PRINT_HEADER_WORDS + i]);
    }
    if (~crc != p[3]) {
        ++reset_print_errors;
        return;
    }

    // 仅在启动时恢复至原打印队列。先领取，避免下次启动重复打印。
    FLASH_Unlock();
    uint8_t claimed = print_store_word(1, 0);
    FLASH_Lock();
    if (!claimed) {
        ++reset_print_errors;
        return;
    }
    memcpy(print_log_queue, (const void *)(PRINT_RESUME_ADDR + PRINT_HEADER_WORDS * 4u),
           count * sizeof(history_unit));
    log_read_index = 0;
    log_write_index = count % PRINT_SLOTS;
    log_count = count;
    begin_ticket = 1;
}

// 面板和屏幕共用复位原有的 2 秒窗口，维持 100 ms 一条的正常打印节奏。
// 不等待打印机应答。串口异常时停止追加，剩余记录重启后续打。
void printer_finish_reset(void)
{
    uint8_t ready = 1;
    for (unsigned slot = 0; slot < 20; ++slot) {
        uint16_t start = swg1ms;
        if (slot == 0 && !UART5_FinishPrint()) {
            ready = 0;
            // 正常打印在 DMA 提交时就已出队。只找回仍在途的那条日志，
            // 自检或其他后续发送失败时不能重打先前已完成的日志。
            if (!begin_ticket && last_log_sequence == UART5_PrintSequence()) {
                uint32_t mask = __get_PRIMASK();
                __disable_irq();
                if (log_count < PRINT_SLOTS) {
                    log_read_index = (log_read_index + PRINT_SLOTS - 1) % PRINT_SLOTS;
                    print_log_queue[log_read_index] = last_sent_log;
                    ++log_count;
                }
                __set_PRIMASK(mask);
            }
        }
        if (ready && log_count) ready = print_next_log(1);
        if (ready && !log_count && !begin_ticket) {
            ready = UART5_PrintText("\n\n", 0) && UART5_FinishPrint();
            if (ready) begin_ticket = 1;
        }
        uint16_t elapsed = swgNow1ms(start);
        if (elapsed < 100) swgDelay1ms(100 - elapsed);
    }
    if (!ready) ++reset_print_errors;
    if (!save_print_queue()) ++reset_print_errors;
}

log_history Log_history;

void store_history_record(uint8_t type, uint8_t id, uint8_t* data) {
		uint8_t data_can2_send[8]={0};
		data_can2_send[0]=data[0];
		data_can2_send[1]=data[1];
		data_can2_send[2]=id;
		data_can2_send[3]=type;
		
		can2_web_upload(0x10,data_can2_send,8,type);
	
	
    history_unit* target_array;
    uint8_t* begin_ptr;
    uint8_t* len_ptr;
    // swgPrt("a new record\n");
    // swgPrt("store_type=%d,id=%d,data=%d,%d\n",type,id,data[0],data[1]);
    // 这里加入一个区域用于匹配不存储的记录，根据type,id data来匹配
    // 例如：不存储type为fault_type且id为0且data[0]==0的记录
    if (
        (type == fault_type && id == 0 && data[0] == 0)
        || (type == fault_type && id <= 200 && data[0] == 0 && data[1] == 4)
    ) {
        swgPrt("type=%d,id=%d,data=[%d,%d] not stored\n",type,id,data[0],data[1]);
        return;
    }


    
    // 1. 根据type选择对应的历史记录数组和指针
    switch(type) {
        case fault_type:
            target_array = Log_history.faults;
            begin_ptr = &Log_history.faults_begin;
            len_ptr = &Log_history.faults_len;
            break;
        case warning_type:
            target_array = Log_history.warning;
            begin_ptr = &Log_history.warning_begin;
            len_ptr = &Log_history.warning_len;
            break;
        case control_type:
            target_array = Log_history.control;
            begin_ptr = &Log_history.control_begin;
            len_ptr = &Log_history.control_len;
            break;
        case sensor_type:
            target_array = Log_history.sensor;
            begin_ptr = &Log_history.sensor_begin;
            len_ptr = &Log_history.sensor_len;
            break;
        case trig_type:
            target_array = Log_history.trig;
            begin_ptr = &Log_history.trig_begin;
            len_ptr = &Log_history.trig_len;
            break;
        case out_type:
            target_array = Log_history.out;
            begin_ptr = &Log_history.out_begin;
            len_ptr = &Log_history.out_len;
            break;
        default:
            swgPrt("store_history_record:type error1\n");
    }
    
    // 2. 计算写入位置
    uint8_t write_pos;
    if(*len_ptr < HISTORY_MAX_COUNT) {
        write_pos = (*begin_ptr + *len_ptr) % HISTORY_MAX_COUNT;
        (*len_ptr)++;
    } else {
        // 已满时，覆盖最旧的记录
        write_pos = *begin_ptr;
        *begin_ptr = (*begin_ptr + 1) % HISTORY_MAX_COUNT;  // begin向前移动
    }
    
    // 3. 填充记录数据
    target_array[write_pos].timestamp = swgGetSysTime();
    target_array[write_pos].source = type;
    target_array[write_pos].ID = id;
    memcpy(target_array[write_pos].data, data, HISTORY_DATA_LEN);
    // 4. 设置Flash写入标志
    swgSetFlag(flash_write_flag);
    //5. 打印历史记录
    // print_history(&target_array[write_pos]);
    //决定是否通过打印机打印，以及是否通过4G发送
    switch(type) {
        case warning_type:
            if(!all_default_config.print_flag[0]) {
                print_history(&target_array[write_pos]);
            }
            break;
        case sensor_type:
            if(!all_default_config.print_flag[1]) {
                print_history(&target_array[write_pos]);
            }
            break;
        case control_type:
            if(!all_default_config.print_flag[2]) {
                print_history(&target_array[write_pos]);
            }
            break;
        case fault_type:
            if(!all_default_config.print_flag[3]) {
                print_history(&target_array[write_pos]);
            }   
            break;
        default:
            swgPrt("store_history_record:type error2\n");
    }
    //4G立即发送
    // switch(99) {//先屏蔽了
    switch(type) {
        case warning_type:
            // 警告类型ID处理
            if(data[0] == 11) {  // 主板触发
            }
            else if(data[0]==40){
                getJsonData_emergency(fire_4G,0+1);  //手动报警
            }
            else if(data[0] == 33) {  // 子板触发
                // uint8_t board_id = record->ID / 3;  // 获取子板ID
                // uint8_t input_id = record->ID % 3;  // 获取输入端口号
                // sprintf((char*)gbk_buffer, "%d分区%d号警报", board_id, input_id + 1);
            }
            else if(data[0] == 51){
                getJsonData_emergency(fire_4G,1000+id);//温度
            }  
            else if(data[0] == 52){
                getJsonData_emergency(fire_4G,2000+id);//烟雾
            }
            break;
        case sensor_type:
            if(data[0] == 1){
                getJsonData_emergency(gass_warning_4G,1000+id);  //CO 
            }
            else if(data[0] == 2){
                getJsonData_emergency(gass_warning_4G,2000+id);  //H2
            }
            else if(data[0] == 3){
                getJsonData_emergency(gass_warning_4G,3000+id);  //VOC
            }
            break;
        case control_type:
            if(data[0] == 1) {
                if(data[1] == 1) {
                    getJsonData_emergency(selfcheck_4G,1);
                }
                else if(data[1] == 2) {
                    
                }
                else if(data[1] == 3) {
                    getJsonData_emergency(reset_4G,3);
                }
            }
            else if(data[0] == 2){
                switch(data[1]){
                    case 1:
                        getJsonData_emergency(manual_alarm_4G,1);
                        break;
                    case 2:
                        getJsonData_emergency(emergency_start_4G,1);
                        break;
                    case 3:
                        getJsonData_emergency(emergency_stop_4G,1);
                        break;
                    case 4:
                        getJsonData_emergency(emergency_start_4G,2);
                        break;
                    case 5:
                        getJsonData_emergency(emergency_stop_4G,2);
                        break;
                    case 6:
                        getJsonData_emergency(isauto_4G,id);
                        break;
                }
            }
            break;
        case fault_type:
                    // 故障类型ID处理
            // swgPrt("4G立即发送\n");
            if(id==41&&data[0]==41){
                switch(data[1]){
                    case 41:
                        getJsonData_emergency(faults_4G,1);
                        break;
                    case 40:
                        getJsonData_emergency(faults_4G,2);
                        break;
                }
                break;                
            }
            if(id <= 200 && id>0&&data[0]==0) {
                // 根据data[1]判断故障类型
                switch(data[1]) {
                    case 0:
                        getJsonData_emergency(faults_4G,1000+id);
                        break;
                    case 1:
                        getJsonData_emergency(faults_4G,2000+id);
                        break;
                    case 2:
                        getJsonData_emergency(faults_4G,3000+id);
                        break;
                    case 3:
                        getJsonData_emergency(faults_4G,4000+id);
                        break;
                    case 4:
                        getJsonData_emergency(faults_4G,5000+id);
                        break;
                    default:
                        break;
                }
            }
            if(id<=200&&data[0]==1){
                getJsonData_emergency(faults_4G,6000+id);
                break;
            }
            if(data[0]==2){
                if(data[1]==1){//子板离线
                    getJsonData_emergency(faults_4G,7000+1);
                }
                else if(data[1]==2){
                    getJsonData_emergency(faults_4G,8000+2);
                }
            }
            break;
            
        
            break;
        default:
            break;
        
    }
    return;
}

void init_log_history(void) {
    // 清零整个结构体
    memset(&Log_history, 0, sizeof(log_history));
    
    // 初始化所有的begin和len为0
    Log_history.faults_begin = 0;
    Log_history.faults_len = 0;
    
    Log_history.warning_begin = 0;
    Log_history.warning_len = 0;
    
    Log_history.control_begin = 0;
    Log_history.control_len = 0;
    
    Log_history.sensor_begin = 0;
    Log_history.sensor_len = 0;
    
    Log_history.trig_begin = 0;
    Log_history.trig_len = 0;
    
    Log_history.out_begin = 0;
    Log_history.out_len = 0;
}

void swgInitLogHistory(void)
{
    uint32_t check_value;
    
    // 使用新的宏定义替换FLASH_USER_START_ADDR
    check_value = *((uint32_t*)ADDR_FLASH_SECTOR_10);
		swgPrt("\ncheck_value%x\n",check_value);
    if(check_value == 0x55AA55AA) {
        memcpy(&Log_history, (void*)(HISTORY_FLASH_ADDR + 4), sizeof(log_history));
        restore_print_queue();
        swgPrt("\n\n历史记录已读取\n");
    } else {
        // 首次使用，初始化结构体
        init_log_history();
        swgPrt("\n\n首次使用，历史记录初始化\n");
    }
}

BOOLEAN swgCheckAndSaveHistory(void) {
    static uint8_t state = 0;
    static uint32_t time_count=0;
    swgBeginTask;
    switch(state) {
        case 0:
            if(swgIsFlag(flash_write_flag)&&(time_count>30)) {
								swgSetFlag(save_history_log_to_flash);
                state = 1;
                swgEraseHistoryFlash();  // 开始擦除，需要1s，阻塞方式
                time_count=0;
            }
            else{
                time_count++;
//							swgPrt("time_count=%d\n",time_count);
            }
            break;
            
        case 1:
            while(FLASH_GetStatus() != FLASH_COMPLETE) {  // STM32F2的Flash状态检查
                swgDelayXms(2000);  // 等待擦除完成
                swgPrt("正在擦除\n");
            }
            state = 2;
            swgPrt("swg1ms_begin%d\n",swg1ms);
            swgSaveHistoryToFlash();  // 写入新数据
            swgPrt("swg1ms_end%d\n",swg1ms);
            break;
        case 2:
            if(FLASH_GetStatus() == FLASH_COMPLETE) {
               swgClrFlag(flash_write_flag);
								swgClrFlag(save_history_log_to_flash);
               swgPrt("history_saved\n");
               state = 0;
           }
    }
    
    swgEndTask;
}
void reset_save_history(void) {
    swgEraseHistoryFlash();  // 开始擦除
    while(FLASH_GetStatus() != FLASH_COMPLETE) {}
    swgSaveHistoryToFlash();  // 写入新数据
			
    if(FLASH_GetStatus() == FLASH_COMPLETE) {
        swgClrFlag(flash_write_flag);
        swgPrt("history_saved\n");
    }
}

void swgEraseHistoryFlash(void) {
    FLASH_Unlock();  // 解锁Flash
    
    // 擦除扇区
    FLASH_EraseSector(FLASH_Sector_10, VoltageRange_3);  // 假设使用扇区10
    
    FLASH_Lock();
}

void swgSaveHistoryToFlash(void) {
    uint32_t* source = (uint32_t*)&Log_history;
    uint32_t* dest = (uint32_t*)HISTORY_FLASH_ADDR;
    uint32_t size = sizeof(log_history);
    uint32_t i;
    
    FLASH_Unlock();
    
    // 写入校验值
    if(*(uint32_t*)ADDR_FLASH_SECTOR_10 != 0x55AA55AA) {
        FLASH_ProgramWord(ADDR_FLASH_SECTOR_10, 0x55AA55AA);
    }
    // 写入历史记录数据
    for(i = 0; i < size/4; i++) {
        FLASH_ProgramWord((uint32_t)(dest + i+1), source[i]);
    }
    FLASH_Lock();
}

/**
 * @brief 获取指定类型和位置的历史记录
 * @param source 记录类型 (0:故障, 1:警告, 2:控制, 3:传感器, 4:触发, 5:输出)
 * @param index 位置索引 (从0开始，必须小于该类型的当前记录长度)
 * @param record 输出的记录结构体指针
 * @return 0:成功, -1:参数错误, -2:索引超出范围
 */

int get_history_record(uint8_t source, uint8_t index, history_unit* record) {
    history_unit* target_array;
    uint8_t begin=0;
    uint8_t len=0;
    // 参数检查
    if(record == NULL || source > out_type) {
        swgPrt("参数错误\n");
        return -1;
    }
    
    // 根据source选择对应的历史记录数组和指针
    switch(source) {
        case fault_type:
            target_array = Log_history.faults;
            begin = Log_history.faults_begin;
            len = Log_history.faults_len;
            break;
        case warning_type:
            target_array = Log_history.warning;
            begin = Log_history.warning_begin;
            len = Log_history.warning_len;
            break;
        case control_type:
            target_array = Log_history.control;
            begin = Log_history.control_begin;
            len = Log_history.control_len;
            break;
        case sensor_type:
            target_array = Log_history.sensor;
            begin = Log_history.sensor_begin;
            len = Log_history.sensor_len;
            break;
        case trig_type:
            target_array = Log_history.trig;
            begin = Log_history.trig_begin;
            len = Log_history.trig_len;
            break;
        case out_type:
            target_array = Log_history.out;
            begin = Log_history.out_begin;
            len = Log_history.out_len;
            break;
        default:
            swgPrt("source类型错误\n");
            return -1;
    }

    
    #if 0
    /*
    ////这里如果使用if 0的内容会出现访问到begin时依旧有效，边界出现了错误
    //     // 检查 index = 0 (应该是无效的)
    // len1 = ((10-3) + 0) % 10
    //      = 7 % 10
    //      = 7

    // len2 = ((10-3) + 10) % 10
    //      = 17 % 10
    //      = 7

    // // 因为 len1(7) = len2(7)，这个检查会通过
    // // 但实际上 index=0 应该是无效的！
    */
    //绝对位置检测是否在范围内
    uint8_t len1=((HISTORY_MAX_COUNT-begin)+index)%HISTORY_MAX_COUNT;
    uint8_t len2=((HISTORY_MAX_COUNT-begin)+len)%HISTORY_MAX_COUNT;
    if(len1>len2){
        return -2;
    }
    memcpy(record, &target_array[index], sizeof(history_unit));
    #else

    // 检查是否有记录
    if(len == 0) {
        return -2;
    }

    // 检查索引是否在有效范围内
    if(len < HISTORY_MAX_COUNT) {
        // 未满时的检查
        if(index < begin || index >= (begin + len)) {
            return -2;
        }
    } else {
        // 已满时的检查
        if((index >= begin && index < HISTORY_MAX_COUNT) || 
           (index < ((begin + len) % HISTORY_MAX_COUNT))) {
            // 有效范围内
        } else {
            return -2;
        }
    }

    // 复制记录
    memcpy(record, &target_array[index], sizeof(history_unit));
    #endif
    return 0;
}



history_view_pos History_View = {0};  // 初始化为0
history_view_pos monitor_view = {0};
/**
 * @brief 获取指定类型历史记录的起始位置和长度
 * @param source 记录类型
 * @param begin 输出起始位置
 * @param len 输出长度
 * @return 0:成功, -1:参数错误
 */
static int get_history_range(uint8_t source, uint8_t* begin, uint8_t* len) {
    switch(source) {
        case fault_type:    
            *begin = Log_history.faults_begin;
            *len = Log_history.faults_len;
            break;
        case warning_type:  
            *begin = Log_history.warning_begin;
            *len = Log_history.warning_len;
            break;
        case control_type:  
            *begin = Log_history.control_begin;
            *len = Log_history.control_len;
            break;
        case sensor_type:   
            *begin = Log_history.sensor_begin;
            *len = Log_history.sensor_len;
            break;
        case trig_type:     
            *begin = Log_history.trig_begin;
            *len = Log_history.trig_len;
            break;
        case out_type:      
            *begin = Log_history.out_begin;
            *len = Log_history.out_len;
            break;
        default: return -1;
    }
    return 0;
}

/**
 * @brief 重置历史记录查看位置到最新
 * @param source 记录类型 (0:故障, 1:警告, 2:控制, 3:传感器, 4:触发, 5:输出)
 * @return 0:成功, -1:参数错误
 */
int reset_history_view(uint8_t source) {
    if(source > out_type) {
        return -1;
    }

    uint8_t begin, len;
    if(get_history_range(source, &begin, &len) != 0) {
        return -1;
    }

    // 将查看位置设置为最新记录的绝对位置
    History_View.current_index[source] = (begin + len - 1) % HISTORY_MAX_COUNT;
    return 0;
}

/**
 * @brief 向前翻页(查看较新的记录)
 * @param source 记录类型
 * @return 0:成功, -1:参数错误, -2:已经是最新记录
 */
int page_forward(uint8_t source) {
    uint8_t begin, len;
    uint8_t latest_pos;
    
    // 获取当前类型的起始位置和长度
    if(get_history_range(source, &begin, &len) != 0) {
        return -1;
    }
    
    if(len == 0) return -2;  // 没有记录
    
    // 计算最新记录的位置
    latest_pos = (begin + len - 1) % HISTORY_MAX_COUNT;
    
    // 检查是否已经是最新记录
    if(History_View.current_index[source] == latest_pos) {
        return -2;  // 已经是最新记录
    }
    
    // 向前移动一条记录
    History_View.current_index[source] = (History_View.current_index[source] + 1) % HISTORY_MAX_COUNT;
    
    return 0;
}

/**
 * @brief 向后翻页(查看较旧的记录)
 * @param source 记录类型
 * @return 0:成功, -1:参数错误, -2:已经是最早记录
 */
int page_backward(uint8_t source) {
    uint8_t begin, len;
    
    // 获取当前类型的起始位置和长度
    if(get_history_range(source, &begin, &len) != 0) {
        return -1;
    }
    
    if(len == 0) return -2;  // 没有记录
    
    // 检查是否已经是最早记录
    if(History_View.current_index[source] == begin) {
        return -2;  // 已经是最早记录
    }
    
    // 向后移动一条记录
    History_View.current_index[source] = (History_View.current_index[source] + HISTORY_MAX_COUNT - 1) % HISTORY_MAX_COUNT;
    
    return 0;
}


/**
 * @brief 查看前一条历史记录
 * @param source 记录类型
 * @param record 输出的记录结构体指针
 * @return 0:成功, -1:参数错误, -2:已到最早记录
 */
int view_previous_record(uint8_t source, history_unit* record) {
    uint8_t begin, len;
    
    // 获取当前类型的起始位置和长度
    switch(source) {
        case fault_type:    
            begin = Log_history.faults_begin;
            len = Log_history.faults_len;
            break;
        case warning_type:  
            begin = Log_history.warning_begin;
            len = Log_history.warning_len;
            break;
        case control_type:  
            begin = Log_history.control_begin;
            len = Log_history.control_len;
            break;
        case sensor_type:   
            begin = Log_history.sensor_begin;
            len = Log_history.sensor_len;
            break;
        case trig_type:     
            begin = Log_history.trig_begin;
            len = Log_history.trig_len;
            break;
        case out_type:      
            begin = Log_history.out_begin;
            len = Log_history.out_len;
            break;
        default: return -1;
    }
    
    if(len == 0) return -2;  // 没有记录
    
    // 计算最早记录的位置
    // uint8_t earliest_pos = begin;
    
    // 计算当前查看位置相对于起始位置的偏移
    int current_offset = (History_View.current_index[source] + HISTORY_MAX_COUNT - begin) % HISTORY_MAX_COUNT;
    
    // 如果已经到达最早记录
    if(current_offset == 0) {
        return -2;
    }
    
    // 移动到前一条记录
    History_View.current_index[source] = (History_View.current_index[source] + HISTORY_MAX_COUNT - 1) % HISTORY_MAX_COUNT;
    
    // 获取记录
    return get_history_record(source, History_View.current_index[source], record);
}

/**
 * @brief 查看当前历史记录
 * @param source 记录类型
 * @param record 输出的记录结构体指针
 * @return 0:成功, -1:参数错误, -2:无记录
 */
int view_current_record(uint8_t source, history_unit* record) {
    // swgPrt("view_current_record: source=%d, index=%d\n", source, History_View.current_index[source]);
    return get_history_record(source, History_View.current_index[source], record);
}

/**
 * @brief 查看后一条历史记录
 * @param source 记录类型
 * @param record 输出的记录结构体指针
 * @return 0:成功, -1:参数错误, -2:已到最新记录
 */
int view_later_record(uint8_t source, history_unit* record) {
    uint8_t begin, len;
    uint8_t latest_pos;
    
    // 获取当前类型的起始位置和长度
    switch(source) {
        case fault_type:    
            begin = Log_history.faults_begin;
            len = Log_history.faults_len;
            break;
        case warning_type:  
            begin = Log_history.warning_begin;
            len = Log_history.warning_len;
            break;
        case control_type:  
            begin = Log_history.control_begin;
            len = Log_history.control_len;
            break;
        case sensor_type:   
            begin = Log_history.sensor_begin;
            len = Log_history.sensor_len;
            break;
        case trig_type:     
            begin = Log_history.trig_begin;
            len = Log_history.trig_len;
            break;
        case out_type:      
            begin = Log_history.out_begin;
            len = Log_history.out_len;
            break;
        default: return -1;
    }
    
    // 计算最新记录的绝对位置
    latest_pos = (begin + len - 1) % HISTORY_MAX_COUNT;
    
    // 检查是否已到最新记录
    if(History_View.current_index[source] == latest_pos) {
        return -2;
    }
    
    // 移动到后一条记录（绝对索引）
    if(History_View.current_index[source] == HISTORY_MAX_COUNT - 1) {
        History_View.current_index[source] = 0;
    } else {
        History_View.current_index[source]++;
    }
    
    // 获取记录
    return get_history_record(source, History_View.current_index[source], record);
}

// 使用示例：
void browse_history(uint8_t source) {
    history_unit record;
    
    // 重置到最新记录
    reset_history_view(source);
        
    // 查看当前记录
    if(view_current_record(source, &record) == 0) {
        print_history(&record);
    }
    
    // 查看前一条记录
    while(view_previous_record(source, &record) == 0) {
        print_history(&record);
    }
}

/**
 * @brief 获取当前查看的是第几条记录（从1开始计数，1表示最新记录）
 * @param source 记录类型
 * @return 记录序号（1是最新），-1表示错误
 */
int get_record_number(uint8_t source) {
    uint8_t begin, len;
    uint8_t latest_pos;
    
    // 获取当前类型的起始位置和长度
    switch(source) {
        case fault_type:    
            begin = Log_history.faults_begin;
            len = Log_history.faults_len;
            break;
        case warning_type:  
            begin = Log_history.warning_begin;
            len = Log_history.warning_len;
            break;
        case control_type:  
            begin = Log_history.control_begin;
            len = Log_history.control_len;
            break;
        case sensor_type:   
            begin = Log_history.sensor_begin;
            len = Log_history.sensor_len;
            break;
        case trig_type:     
            begin = Log_history.trig_begin;
            len = Log_history.trig_len;
            break;
        case out_type:      
            begin = Log_history.out_begin;
            len = Log_history.out_len;
            break;
        default: return -1;
    }
    
    if(len == 0) return 0;  // 没有记录
    
    // 计算最新记录的位置
    latest_pos = (begin + len - 1) % HISTORY_MAX_COUNT;
    
    // 计算当前位置与最新记录的距离
    int distance;
    distance = (latest_pos + HISTORY_MAX_COUNT - History_View.current_index[source]) % HISTORY_MAX_COUNT;
    
    return distance + 1;  // 返回第几条记录（1是最新）
}



int get_record_len(uint8_t source) {
    // 获取当前类型的起始位置和长度
    switch(source) {
        case fault_type:    
            return Log_history.faults_len;
        case warning_type:  
            return Log_history.warning_len;
        case control_type:  
            return Log_history.control_len;
        case sensor_type:   
            return Log_history.sensor_len;
        case trig_type:     
            return Log_history.trig_len;
        case out_type:      
            return Log_history.out_len;
        default: return -1;
    }
}
