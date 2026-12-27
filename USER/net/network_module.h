#ifndef network_module_h_
#define network_module_h_

#ifndef network_module_cx_//���û�ж���
#define network_module_cx_ extern
#else
#define network_module_cx_
#endif

#include <string.h>
#include <stdio.h>

#include "stm32f2xx.h"
#include "swgBoard.h"
//#include "delay.h"

#include "cString.h"
#include "ConfigModuleBlock.h"



network_module_cx_ char NETRECV_ID;
network_module_cx_ char NETRECV_DATA;

void network_module_pwr_set(int value);

/**
* @brief  network_module_rst_set
* @param  value 1:ON; 0:OFF
* @param  None
* @param  None
* @retval None
* @example 
**/
void network_module_rst_set(int value);

char network_module_extract_data(char Res,char* return_data,char *return_id);


char network_module_connect_tcp(char *ip_addr,int port,char https);
#endif
