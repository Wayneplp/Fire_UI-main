#ifndef _swgTIME_H
#define _swgTIME_H

#include "swgGlobals.h"

/**
 * @brief 获取系统当前时间戳
 * @return uint32_t 返回Unix时间戳
 */
extern uint16_t time_tmp[5];
uint32_t swgGetSysTime(void);

/**
 * @brief 时间戳转换为年月日时分秒
 * @param timestamp Unix时间戳
 * @param year 年指针
 * @param month 月指针(1-12)
 * @param day 日指针(1-31)
 * @param hour 时指针(0-23)
 * @param minute 分指针(0-59)
 * @param second 秒指针(0-59)
 */
void swgTimestampToTime(uint32_t timestamp, uint16_t* year, uint8_t* month, 
                        uint8_t* day, uint8_t* hour, uint8_t* minute, uint8_t* second);

/**
 * @brief 年月日时分秒转换为时间戳
 * @return uint32_t 返回Unix时间戳
 */
uint32_t swgTimeToTimestamp(uint16_t year, uint8_t month, uint8_t day,
                           uint8_t hour, uint8_t minute, uint8_t second);

/**
 * @brief 设置系统时间戳
 * @param timestamp 要设置的时间戳
 */
void swgSetSysTime(uint32_t timestamp);

/**
 * @brief 系统时间戳递增1秒
 */
void swgSysTimeIncrement(void);
void swgTimeInit(void);//系统开始前初始化时间

void swgTimeQuery(void);
void print_current_time(void);
void print_current_time_1(void);
#endif 
