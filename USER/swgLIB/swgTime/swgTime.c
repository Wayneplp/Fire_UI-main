#include "swgTime.h"
#include <time.h>

// 系统时间戳
static uint32_t systemTimestamp = 0;  // 从1970年开始计时

// 每月天数表（非闰年）
static const uint8_t daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};

uint16_t time_tmp[5]={2020,1,1,0,0};//时间临时变量，年月日时分
// 判断是否闰年
static uint8_t isLeapYear(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

uint32_t swgGetSysTime(void) {
    return systemTimestamp;
}

void swgTimestampToTime(uint32_t timestamp, uint16_t* year, uint8_t* month, 
                        uint8_t* day, uint8_t* hour, uint8_t* minute, uint8_t* second) {
    uint32_t days = timestamp / 86400;  // 总天数
    uint32_t secs = timestamp % 86400;  // 当天秒数
    
    // 计算时分秒
    *hour = secs / 3600;
    secs %= 3600;
    *minute = secs / 60;
    *second = secs % 60;
    
    // 从1970年开始计算
    *year = 1970;
    *month = 1;
    *day = 1;
    
    // 加上经过的天数
    while(days >= 1) {
        uint8_t monthDays = (*month == 2 && isLeapYear(*year)) ? 29 : daysInMonth[*month - 1];
        if(days >= monthDays - *day + 1) {
            days -= (monthDays - *day + 1);
            *month += 1;
            *day = 1;
            if(*month > 12) {
                *month = 1;
                *year += 1;
            }
        } else {
            *day += days;
            days = 0;
        }
    }
}

uint32_t swgTimeToTimestamp(uint16_t year, uint8_t month, uint8_t day,
                           uint8_t hour, uint8_t minute, uint8_t second) {
    uint32_t timestamp = 0;
    uint16_t y = 1970;
    uint8_t m = 1;
    uint8_t d = 1;
    
    // 计算年份差异的天数
    while(y < year) {
        timestamp += (isLeapYear(y) ? 366 : 365) * 86400;
        y++;
    }
    
    // 计算月份差异的天数
    while(m < month) {
        if(m == 2 && isLeapYear(year)) {
            timestamp += 29 * 86400;
        } else {
            timestamp += daysInMonth[m-1] * 86400;
        }
        m++;
    }
    
    // 计算日期差异和时分秒
    timestamp += (day - d) * 86400;
    timestamp += hour * 3600;
    timestamp += minute * 60;
    timestamp += second;
    
    return timestamp;
} 

void swgSetSysTime(uint32_t timestamp) {
    systemTimestamp = timestamp;
}

void swgSysTimeIncrement(void) {
    static uint32_t time_count = 0;
    
    systemTimestamp++;
    time_count++;
    
    if(time_count % 60 == 0) {  // 每60秒打印一次时间
        uint16_t year;
        uint8_t month, day, hour, minute, second;
        swgTimestampToTime(systemTimestamp, &year, &month, &day, &hour, &minute, &second);
        // swgPrt("当前时间: %d/%d/%d %02d:%02d:%02d\n", 
        //        year, month, day, hour, minute, second);
        // swgPrt("timestamp=%d\n",systemTimestamp);
    }
} 

void swgTimeInit(void)
{
    swgSetSysTime(all_default_config.timestamp);
	swgInitLogHistory();		//初始化历史记录
	
	uint16_t year;
    uint8_t month, day, hour, minute, second;
    swgTimestampToTime(swgGetSysTime(), &year, &month, &day, &hour, &minute, &second);
    swgPrt("last_shutdown_time: %04d/%02d/%02d %02d:%02d:%02d\n", year, month, day, hour, minute, second);
} 


void swgTimeQuery(void)
{
	swgPrt6("AT+QLTS=2\n");
	
	swgPrt6("AT+CSQ\n");//查询信号强度
    // swgPrt("查询时间\n");
}

void print_current_time(void)
{
	uint16_t year;  
	uint8_t month, day, hour, minute, second;
	swgTimestampToTime(systemTimestamp, &year, &month, &day, &hour, &minute, &second);
    char print_buffer[100] = {0};
    sprintf(print_buffer,"当前时间: %d/%d/%d %02d:%02d:%02d\n",
           year, month, day, 
           hour, minute, second);
    UART5_DMA_Send((uint8_t*)print_buffer, strlen((char*)print_buffer));
}

void print_current_time_1(void)
{
	uint16_t year;  
	uint8_t month, day, hour, minute, second;
	swgTimestampToTime(systemTimestamp, &year, &month, &day, &hour, &minute, &second);
	// swgPrt("当前时间: %d/%d/%d %02d:%02d:%02d\n",
    //        year, month, day, 
    //        hour, minute, second);   
    // swgPrt("timestamp=%d\n",systemTimestamp);
}

