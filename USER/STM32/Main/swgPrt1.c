#include "swgPrt1.h"

// 写入数据函数
uint32_t SWG_RTT_Write(const void* data, uint32_t size);

#define LOG_MAX_ARGS        10   // 每条日志最多支持的参数个数
typedef struct {
    uint8_t type;            	// 1 字节 type
    uint8_t arg_count;          // 1 字节 参数数
    uint16_t index;             // 2 字节 格式化字符索引
    LogArg args[LOG_MAX_ARGS];  // 4 字节对齐
} LogEntry;

LogEntry Log = {
    .type = 1,
    .arg_count = 0,
    .index = 0,
    // args 默认初始化为 0
};

void log_record0(uint16_t index) {
	Log.arg_count = 0;
	Log.index = index;
	SWG_RTT_Write(&Log, 1<<2);
}

void log_record(uint16_t index, LogArg args[], uint8_t arg_count) {
	Log.arg_count = arg_count;
	Log.index = index;
    for (int i = 0; i < arg_count; i++) {
        Log.args[i] = args[i];
    }
	SWG_RTT_Write(&Log, (1+arg_count)<<2);
}

//================================================================================
//如下RTT

// 内存屏障 (ARMCC5 兼容)
#define __DMB() __dmb(0xF)

// 控制块实例 (固定地址)
__attribute__((section(".rtt_control_block"), zero_init, aligned(4)))
SWG_RTT_ControlBlock _SWG_RTT;

// 数据缓冲区，可以任意放
//#define RTT_BUFFER_SIZE 1024
__attribute__((section(".rtt_buffer"), zero_init, aligned(4)))
char rtt_buffer[RTT_BUFFER_SIZE+256];										//支持1024上传缓冲和256下发参数
//static char rtt_buffer[RTT_BUFFER_SIZE];


// 初始化 RTT 系统
void SWG_RTT_Init(void) {
    const char id[] = "SEGGER RTT";
    strncpy(_SWG_RTT.acID, id, sizeof(_SWG_RTT.acID));
    
    // 设置通道数量
    _SWG_RTT.MaxNumUpBuffers = 1;   // 1个上行通道
    _SWG_RTT.MaxNumDownBuffers = 0; // 0个下行通道
    
    // 配置上行通道0
    SWG_RTT_BUFFER_UP* up_buf = &_SWG_RTT.aUp[0];
    up_buf->sName = "swgData";     			// 通道名称
    up_buf->pBuffer = rtt_buffer;      		// 缓冲区地址
    up_buf->SizeOfBuffer = RTT_BUFFER_SIZE; // 缓冲区大小
    up_buf->WrOff = 0;                 		// 写位置
    up_buf->RdOff = 0;                 		// 读位置
    //up_buf->Flags = 0;                 	// 标志位
    up_buf->u.Flags = 0;                 	// 标志位
    
    // 内存屏障确保初始化完成
    __DMB();
}

#if 1	//25us
// 写入数据到通道
uint32_t SWG_RTT_Write(const void* data, uint32_t size) {
	//获取环形缓冲区的指针
    SWG_RTT_BUFFER_UP* buf = &_SWG_RTT.aUp[0];

	//上位机一段时间内没有打狗
	if(cntClr>15)
	{
		cntClr = 0;
		buf->WrOff = 0;
   		buf->RdOff = 0;
		return 0;
	}

	//下面的变量每次调用都会新申请空间，用static是不是效率更高一些
    uint32_t buf_size = buf->SizeOfBuffer;
    uint32_t wr_off = buf->WrOff;
    uint32_t rd_off = buf->RdOff;
    
    // 计算可用空间
    uint32_t free_space;
    if (wr_off >= rd_off) {
        free_space = buf_size - wr_off + rd_off;
    } else {
        free_space = rd_off - wr_off;
    }
    
    // 减去终止符空间 (RTT 标准要求)
    if (free_space > 0) {
        free_space -= 1;
    }
    
    // 限制写入大小
    if (size > free_space) {
        size = free_space;
    }
    
    if (size == 0) {
        return 0;
    }
    
    // 写入数据
    uint32_t end_pos = wr_off + size;
    
    if (end_pos <= buf_size) {
        // 单次写入 (无回绕)
        memcpy(buf->pBuffer + wr_off, data, size);
        buf->WrOff = end_pos;
    } else {
        // 分段写入 (处理缓冲区回绕)
        uint32_t first_chunk = buf_size - wr_off;
        memcpy(buf->pBuffer + wr_off, data, first_chunk);
        memcpy(buf->pBuffer, (char*)data + first_chunk, size - first_chunk);
        buf->WrOff = size - first_chunk;
    }
    
    return size;
}
#else	//这个版本时间反倒更长？？？28us

// 预先计算的常量指针
static volatile uint32_t* const wr_off_ptr = &_SWG_RTT.aUp[0].WrOff;
static volatile uint32_t* const rd_off_ptr = &_SWG_RTT.aUp[0].RdOff;
static const uint32_t buf_size = RTT_BUFFER_SIZE;//_SWG_RTT.aUp[0].SizeOfBuffer;
static char* const buffer = rtt_buffer;	//_SWG_RTT.aUp[0].pBuffer;

// 高性能写入函数
uint32_t SWG_RTT_Write(const void* data, uint32_t size) {
    // 寄存器变量加速访问
    register uint32_t wr_off, rd_off, free_space, end_pos;
    
    // 一次性读取指针位置
    wr_off = *wr_off_ptr;
    rd_off = *rd_off_ptr;
    
    // 上位机超时处理
    if (cntClr > 15) {
        cntClr = 0;
        *wr_off_ptr = 0;
        *rd_off_ptr = 0;
        return 0;
    }
    
    // 计算可用空间（优化版）
    if (wr_off >= rd_off) {
        free_space = buf_size - wr_off + rd_off;
    } else {
        free_space = rd_off - wr_off;
    }
    
    // 减去终止符空间
    free_space = free_space > 0 ? free_space - 1 : 0;
    
    // 限制写入大小
    if (size > free_space) {
        size = free_space;
    }
    
    if (size == 0) {
        return 0;
    }
    
    // 计算结束位置（寄存器计算）
    end_pos = wr_off + size;
    
    // 写入数据（优化分支）
    if (end_pos <= buf_size) {
        // 无回绕情况（99%概率）
        memcpy(buffer + wr_off, data, size);
        *wr_off_ptr = end_pos;
    } else {
        // 处理回绕（1%概率）
        register uint32_t first_chunk = buf_size - wr_off;
        memcpy(buffer + wr_off, data, first_chunk);
        memcpy(buffer, (char*)data + first_chunk, size - first_chunk);
        *wr_off_ptr = size - first_chunk;
    }
    
    return size;
}
#endif

#if 1
#include "swgBoard1.h"

void testPrt()
{
	static INT16U cnt1ms = 0;
	static INT32U bk1us = 0;
	INT32U now1us = 0;
 
	// 初始化RTT系统
	SWG_RTT_Init();
	swgInit1us();

	#if 1
	return;
	#else
	while(1)
	{
		LAMP_TOG;
		swgPrt1("haha\n");
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
	}
	#endif
	
	cntClr = 0;
	cmd = 0x55;

	//swgInitOsTimer();
	//swgPrt("1=%d",swg1us);
	swgPrt1("1=%d",123);


	INT8U a1[1024]={1},a2[1024]={2};
	INT16U x = 256,i;

	#if 1
	while(1)
	{
		swgRec(bk1us);
		//swgPrt("\r\n\r\n*********开始运行用户程序*********\r\n");

#if 1
#if 0
		memcpy(a1,a2,x);							//拷贝512需要22us，拷贝256需要11us
#else
		for(i=0;i<x;i++)							//拷贝512需要104us，拷贝256需要48us
			a1[i] = a2[i];
#endif	
#endif

		now1us = swgNow1us(bk1us);
		swgPrt1("t=%d\n",now1us);
		
		swgDelay1ms(200);
		swgDelay1ms(200);
		swgDelay1ms(200);
		LAMP_TOG;
	}
	#endif

	while(1)
	{
		if((cnt1ms)%10==0)
		{
			cntClr++;
			if(cmd != 0)
			{
				swgPrt1("rcv cmd: %d\n",cmd);	//python端暂时不支持%X
				cmd = 0;
			}			
		}

		if((cnt1ms)%1000==0)
		{
			swgPrt1("哈哈放大发的第三方大幅度发生1=%d",123);
			LAMP_TOG;
			
			#if 0
			//printx("\n\n2=%d\n",swg1us);
			swgRec(bk1us);
			swgPrt("\n\n哈哈\n");
			//swgPrt("\n\n哈哈, %d\n",11);
			//swgPrt("\n\n哈哈, %d, %d, %d, %d\n",11,22,33,44);
			//swgPrt("\n\n哈哈, %d, %d, %d, %d, %d\n",11,22,33,44,55);
			//swgPrt("\n\n哈哈, %d, %d, %d, %d, %d, %d\n",11,22,33,44,55,66);
			//swgPrt("\n\n哈哈, %d, %d, %d, %d, %d, %d, %d, %d %d, %d\n",11,22,33,44,55,66,77,88,99,1010);
			now1us = swgNow1us(bk1us);
			swgPrt("2=%d\n\n",now1us);
			swgPrt("P1: %06d\n", 3348);
			swgRec(bk1us);
			swgPrt("P2: %5.2f,%4.1f\n", 3.14f,4.2f);
			swgPrt("P3: %5.2f,%4.1f,%4.2f\n", 3.14f,4.2f,5.46f);	
			swgPrt("P4: %5.2f,%4.2f,%d,%d\n", 4.33f,5.67f,23,45);
			swgPrt("___v=%d",cnt1ms);
			swgPrt("3=%d\n",swgNow1us(bk1us));	
			#endif
		}

		if(cnt1ms==10000)
			cnt1ms = 0;
	
		//nrf_delay_ms(1);
		swgDelay1ms(1);
		++cnt1ms;

	}
	
}
#endif
//================================================================================



