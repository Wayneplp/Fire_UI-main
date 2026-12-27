#ifndef CONFIGMODULEBLOCK_H_
#define CONFIGMODULEBLOCK_H_

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifndef CONFIGMODULEBLOCK_C_//如果没有定义
#define CONFIGMODULEBLOCK_Ex_ extern
#else
#define CONFIGMODULEBLOCK_Ex_
#endif

CONFIGMODULEBLOCK_Ex_ int ConfigModuleBlockDelay;
CONFIGMODULEBLOCK_Ex_ char *ConfigModuleBlockData;

char ConfigModuleBlock(char *send_data,int send_len,char *returnc,char *returncc,char (*fun)(char* fun_data,int fun_data_len));
/**
* @brief  接收数据
* @param  none
* @param  none
* @param  none
* @retval none
* @example 
**/
int ConfigModuleBlockRead(char **data);
#endif

