#include "4G.h"

#define JSON_QUEUE_SIZE 300
#define JSON_STR_LEN 150

char str_JSON[JSON_QUEUE_SIZE][JSON_STR_LEN];
static uint8_t head = 0;
static uint8_t tail = 0;
static uint8_t count = 0;
char connect_4G_cmd[200]={0};

int rssi=0;
void json_queue_init(void)
{
    head = 0;
    tail = 0; 
    count = 0;
    memset(str_JSON, 0, sizeof(str_JSON));
}

uint8_t json_enqueue(char *str)
{
    if(count >= JSON_QUEUE_SIZE) {
			swgPrt("Json_full\n");
        return 0; // Queue is full
    }
    strcpy(str_JSON[tail], str);
    tail = (tail + 1) % JSON_QUEUE_SIZE;
    count++;
    return 1;
}

uint8_t json_dequeue(void)
{
    if(count == 0) {
        return 0; // Queue is empty
    }
//    swgPrt("json_dequeue: %d\n",count);
//		swgPrt("dequeue:%s\n",str_JSON[head]);
//		
    UART6_DMA_Send((uint8_t*)str_JSON[head], strlen(str_JSON[head]));
    head = (head + 1) % JSON_QUEUE_SIZE;
    count--;
    return 1;
}


void JsonData_send(char *json)
{

    char temp_str[100];
    char temp_str2[150];
    // sprintf(temp_str2,"JSON: %s\r\n", json);
    //    sprintf(temp_str2,"JSON: %s", json);
		sprintf(temp_str2,"%s", json);
		//	swgPrt("%s",temp_str);
    sprintf(temp_str,"AT+QISEND=0,%d\r\n",strlen(temp_str2));
    
    // // ==========================调试信息===========================================================
    // static uint8_t count=0;
    // uint16_t year;
    // uint8_t month, day, hour, minute, second;
    // // 转换时间戳
    // swgTimestampToTime(swgGetSysTime(), &year, &month, &day, &hour, &minute, &second);
	// swgPrt("%d/%d/%d %02d:%02d:%02d json%d\n%s\n%s",year,month,day,hour,minute,second,count,temp_str,temp_str2);
    // count++;
    // // =====================================================================================
    json_enqueue(temp_str);
    json_enqueue(temp_str2);
//	swgPrt("%s",temp_str);
//	swgPrt("%s",temp_str2);
}


void getJsonData_updata(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    char *json_body = NULL;  
    
    if (pOrder == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    } 
//		Init_Sys_Version_Info();
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "updata") ||          // 表示上传运行数据
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
        !cJSON_AddNumberToObject(pOrder, "imsi", all_BL_default_config.imsi) ||   // SIM卡号
        !cJSON_AddNumberToObject(pOrder, "st", all_default_config.update_upload_interval) ||                 // 上报间隔
        !cJSON_AddNumberToObject(pOrder, "rs", rssi) ||                 // 信号强度(0-31)
        !cJSON_AddStringToObject(pOrder, "ve", sys_version_info) ||           // 固件版本号
        !cJSON_AddStringToObject(pOrder, "lon", location_lon) ||        // 经度
        !cJSON_AddStringToObject(pOrder, "lat", location_lat) ||         // 纬度
        !cJSON_AddNumberToObject(pOrder, "tim", swgGetSysTime()))          // 时间戳
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    JsonData_send(json_body);
    
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}
void getJsonData_PC(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    cJSON *pc_data = cJSON_CreateArray();
    cJSON *key_data = cJSON_CreateArray();
    char *json_body = NULL;  
    
    if (pOrder == NULL || pc_data == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(pc_data);
        cJSON_Delete(key_data);
        return;  
    }  
    // swgPrt("Create JSON obj Success\n");
    // 创建PC_data数组 - 直接使用zhuban_status数组
    for(int i = 0; i < 8; i++) {
        cJSON_AddItemToArray(pc_data, cJSON_CreateNumber(zhuban_status[i]));
    }
    for(int i = 0; i < 8; i++) {
        cJSON_AddItemToArray(key_data, cJSON_CreateNumber(zhuban_key_status[i]));
    }
    /* zhuban_status数组含义:
     * [0]: 在线外接传感器数量
     * [1]: 在线子板数量
     * [2]: 故障传感器数量
     * [3]: 预警传感器数量
     * [4]: 最高报警级别
     * [5]: 继电器输出情况
     * [6]: IO输入情况
     * [7]: 自动/手动状态 (1-out_configs[1].Is_auto)
     */
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "PC") ||
        !cJSON_AddNumberToObject(pOrder, "ID", GetBoardId()) ||  // 使用主板ID
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
        !cJSON_AddNumberToObject(pOrder, "st", all_default_config.PC_upload_interval) ||                 // 上报间隔
        !cJSON_AddItemToObject(pOrder, "PC_data", pc_data) ||
        !cJSON_AddItemToObject(pOrder, "key_data", key_data))
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  

    JsonData_send(json_body);
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}

void getJsonData_sensor(uint8_t ID)
{
    cJSON *pOrder = cJSON_CreateObject();  
    cJSON *sensor_data = cJSON_CreateArray();
    char *json_body = NULL;  
    
    if (pOrder == NULL || sensor_data == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(sensor_data);
        return;  
    }  
    
    // 创建sensor_data数组 - 对应all_sensor_params结构
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].alive));           // D1: 信号强度
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].faults));          // D2: 故障情况
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].warning));         // D3: 预警级别
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].temp0));           // D4: 温度
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].co_concentration));// D5: CO浓度
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].smoke));           // D6: 烟雾浓度
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].H2));             // D7: 氢气浓度
    cJSON_AddItemToArray(sensor_data, cJSON_CreateNumber(all_sensor_params[ID].VOC));            // D8: VOC
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "sensor") ||
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
        !cJSON_AddNumberToObject(pOrder, "st", all_default_config.sensor_upload_interval) ||                 // 上报间隔
        !cJSON_AddNumberToObject(pOrder, "ID", GetBoardId()) ||  // 主板ID
        !cJSON_AddNumberToObject(pOrder, "Sensor_ID", ID) ||               // 传感器ID
        !cJSON_AddItemToObject(pOrder, "sensor_data", sensor_data))
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    JsonData_send(json_body);
    
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}

void getJsonData_ziban(uint8_t ID)
{
	
	
//						swgPrt("******==========ziban%d swg1ms=%d====interval=%d===********\n",
//						ID,swg1ms,all_default_config.controller_upload_interval );
	
	
    cJSON *pOrder = cJSON_CreateObject();  
    cJSON *extend_data = cJSON_CreateArray();
    char *json_body = NULL;  
    
    if (pOrder == NULL || extend_data == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(extend_data);
        return;  
    }  
    
    // 创建extend_data数组 - 对应can_ziban_data结构
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].alive));    // D1: 信号强度
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].relay[0])); // D2: 继电器0状态
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].relay[1])); // D3: 继电器1状态
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].input[0])); // D4: IO输入0状态
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].input[1])); // D5: IO输入1状态
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(can_ziban_data[ID].input[2])); // D6: IO输入2状态
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(0));                           // D7: 保留
    cJSON_AddItemToArray(extend_data, cJSON_CreateNumber(0));                           // D8: 保留
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "EXTEND") ||
        !cJSON_AddNumberToObject(pOrder, "ID", GetBoardId()) ||  // 添加主板ID
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
        !cJSON_AddNumberToObject(pOrder, "st", all_default_config.controller_upload_interval) ||                 // 上报间隔
        !cJSON_AddNumberToObject(pOrder, "EXTEND_ID", ID) ||               // 子板ID
        !cJSON_AddItemToObject(pOrder, "EXTEND_data", extend_data))
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    JsonData_send(json_body);
    
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}

void getJsonData_journal(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    char *json_body = NULL;  
    
    if (pOrder == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "journal") ||
        !cJSON_AddStringToObject(pOrder, "modle", "TYPE1") ||
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
        !cJSON_AddStringToObject(pOrder, "imsi", "000000000000") ||
        !cJSON_AddNumberToObject(pOrder, "rs", 25) ||
        !cJSON_AddStringToObject(pOrder, "ve", "1.0.0") ||
        !cJSON_AddStringToObject(pOrder, "jour", "System startup") ||
        !cJSON_AddNumberToObject(pOrder, "tim", 1234567890))
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    JsonData_send(json_body);
    
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}

void getJsonData_setok(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    char *json_body = NULL;  
    
    if (pOrder == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "setok") ||    // 表示成功处理配置
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei)// ||      // 设备序列号
//        !cJSON_AddNumberToObject(pOrder, "ct", 1572502606)
		)    // 回传配置报文中的ct值
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    char temp_str[100];
    char temp_str2[100];
    //ptn6(json_body);
    sprintf(temp_str2," %s\r\n", json_body);
    sprintf(temp_str,"AT+QISEND=0,%d\r\n",strlen(temp_str2));
    json_enqueue(temp_str);
    json_enqueue(temp_str2);
//    swgPrt("AT+QISEND=0,0\r\n");
    json_enqueue("AT+QISEND=0,0\r\n");
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}
void getJsonData_setfail(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    char *json_body = NULL;  
    
    if (pOrder == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    // 添加一级参数
    if (!cJSON_AddStringToObject(pOrder, "cmd", "setfail") ||    // 表示成功处理配置
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei)// ||      // 设备序列号
//        !cJSON_AddNumberToObject(pOrder, "ct", 1572502606)
		)    // 回传配置报文中的ct值
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    char temp_str[100];
    char temp_str2[100];
    //ptn6(json_body);
    sprintf(temp_str2," %s\r\n", json_body);
    sprintf(temp_str,"AT+QISEND=0,%d\r\n",strlen(temp_str2));
    json_enqueue(temp_str);
    json_enqueue(temp_str2);
//    swgPrt("AT+QISEND=0,0\r\n");
    json_enqueue("AT+QISEND=0,0\r\n");
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}
void getJsonData_firmwareok(void)
{
    cJSON *pOrder = cJSON_CreateObject();  
    char *json_body = NULL;  
    
    if (pOrder == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    // 添加一级参数
    if (
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei) ||      // 设备序列号
		!cJSON_AddStringToObject(pOrder, "cmd", "firmwareok"))  // 表示固件升级成功
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
    
    JsonData_send(json_body);
    
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}
void getJsonData_emergency(uint8_t cmd,uint16_t value)
{
    cJSON *pOrder = cJSON_CreateObject();  
    cJSON *pc_data = cJSON_CreateArray();
    char *json_body = NULL;  
    
    if (pOrder == NULL || pc_data == NULL)  
    {  
        swgPrt("Create JSON obj Error\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(pc_data);
        return;  
    }  

    cJSON *json_add_result = NULL;
    if (!cJSON_AddStringToObject(pOrder, "cmd", "emergency")||
        !cJSON_AddNumberToObject(pOrder, "imei", all_default_config.imei)       // 设备序列号
		)
    {  
        swgPrt("Add data to JSONobj Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }
    
    // 根据cmd的值添加对应的字段
    switch(cmd) {
        case fire_4G: // fire_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "fire", value);
            break;
        case gass_warning_4G: // gass_warning_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "gass_warning", value);
            break;
        case faults_4G: // faults_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "faults", value);
            break;
        case reset_4G: // reset_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "reset", value);
            break;
        case selfcheck_4G: // selfcheck_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "selfcheck", value);
            break;
        case isauto_4G: // isauto_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "isauto", value);
            break;
        case emergency_start_4G: // emergency_start_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "emergency_start", value);
            break;
        case emergency_stop_4G: // emergency_stop_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "emergency_stop", value);
            break;
        case manual_alarm_4G: // manual_alarm_4G
            json_add_result = cJSON_AddNumberToObject(pOrder, "manual_alarm", value);
            break;
        default:
            json_add_result = NULL; // 默认情况下不添加字段，但不视为错误
            break;
    }
    
    if (!json_add_result)
    {
        swgPrt("Add emergency data to JSONobj Error\n");
        cJSON_Delete(pOrder);
        cJSON_Delete(pc_data);
        return;
    }
    
    json_body = cJSON_PrintUnformatted(pOrder); 
    
    if (json_body == NULL)  
    {  
        swgPrt("Print JSON Error\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  

    JsonData_send(json_body);
    cJSON_free(json_body);
    cJSON_Delete(pOrder);  
}

#if 0       
//例程 调用此函数会发送
//ENV json: {"name":"environment","id":1,"params":{"temp":23.5,"humi":50,"o2":21,"1234":21}} 

void getJsonData(void)
{
	cJSON *pOrder = cJSON_CreateObject();  
    cJSON *params = cJSON_CreateObject();  
    char *json_body = NULL;  
	
	if (pOrder == NULL || params == NULL)  
    {  
        swgPrt("Creat ENV JSONobj Err\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(params);  
        return;  
    }  
	
	// ?????params??,???????????  
    if (!cJSON_AddNumberToObject(params,"temp",23.5)||  
        !cJSON_AddNumberToObject(params,"humi",50)	||  
        !cJSON_AddNumberToObject(params,"o2",21)||  
        !cJSON_AddNumberToObject(params,"1234",21))
    {  
        swgPrt("Add ENV data to JSONobj Err\n");  
        cJSON_Delete(pOrder);  
        cJSON_Delete(params);  
        return;  
    }  
	
	// ??params?pOrder??  
    cJSON_AddStringToObject(pOrder, "name", "environment");  
    cJSON_AddNumberToObject(pOrder, "id", 1);  
    cJSON_AddItemToObject(pOrder, "params", params);
	
	// ??JSON??????  
    json_body = cJSON_PrintUnformatted(pOrder); 
	
    if (json_body == NULL)  
    {  
        swgPrt("Print ENV JSON Err\n");  
        cJSON_Delete(pOrder);  
        return;  
    }  
	
	// ?????JSON???
    swgPrt("ENV json: %s \r\n", json_body);  
	
	cJSON_free(json_body);
	cJSON_Delete(pOrder);  
}
#endif
#if 0
cJSON_AddItemToArray(pc_data, cJSON_CreateNumber(10));  // 用于向列表中添加元素
cJSON_AddItemToObject(pOrder, "PC_data", pc_data);      // 用于向对象中添加二级参数
cJSON_AddNumberToObject(pOrder, "ID", 1);               // 用于向对象中添加一级参数
cJSON_AddStringToObject(pOrder, "cmd", "updata");       // 用于向对象中添加一级参数
#endif


BOOLEAN module_4G_reconnect(void){
    swgBeginTask;
    // 发送AT指令初始化4G模块
    while(1){
        if(swgIsFlag(_4G_RECONNECT_FLAG)){
            swgPrt("4G_RECONNECT_begin\n");
            print_current_time_1();
            UART6_DMA_Send((uint8_t*)"AT\r\n", strlen("AT\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"ATE0\r\n", strlen("ATE0\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+CPIN?\r\n", strlen("AT+CPIN?\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+CREG?\r\n", strlen("AT+CREG?\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+CGREG?\r\n", strlen("AT+CGREG?\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+QIDEACT=1\r\n", strlen("AT+QIDEACT=1\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+QIACT=1\r\n", strlen("AT+QIACT=1\r\n"));
            swgDelayXms(100);
            
            UART6_DMA_Send((uint8_t*)"AT+QIOPEN=?\r\n", strlen("AT+QIOPEN=?\r\n"));
            swgDelayXms(100);
            sprintf(connect_4G_cmd,"AT+QIOPEN=1,0,\"TCP\",\"%s\",%d,0,1\r\n",all_BL_default_config.data_communicate_addr,all_BL_default_config.data_communicate_port);

            UART6_DMA_Send((uint8_t*)connect_4G_cmd, 
                        strlen(connect_4G_cmd));
												swgPrt("reconnect:%s\n",connect_4G_cmd);
            swgDelayXms(100);
            swgTimeQuery();
            swgDelayXms(5000);
            swgClrFlag(_4G_RECONNECT_FLAG);
            print_current_time_1();
            swgPrt("4G_RECONNECT_end\n");
        }
        swgDelayXms(100);
    }
    swgEndTask;
}

void send_4G_task1s(void) {  // 修正函数名,避免以数字开头,添加void参数
    getJsonData_PC();  
	getJsonData_updata();
	#if 1
	for(int i=1;i<=ziban_ID_num;i++){
		if(ID_Onlinelist_ziban[i]){
			getJsonData_ziban(i);
		}
	}
	for(int i=0;i<Extern_ID_num;i++){
		if(ID_Onlinelist[i]){
			getJsonData_sensor(i);
		}
	}
	#endif
}


BOOLEAN send_4G_task_PC(){
	static int l=0;
    swgBeginTask;
    while(1){
        getJsonData_PC();
			for(l=0;l<all_default_config.PC_upload_interval;l++){
        swgDelayXms(10000);
			}
    }
    swgEndTask;
}

BOOLEAN send_4G_task_PC_emergency(){
    swgBeginTask;
    while(1){
			if(get_global_fire_signal()|get_global_alarm_signal()){//出现紧急情况
//				swgPrt("******==========PC=======********\n");
        getJsonData_PC();
			}
        swgDelayXms(10000);
    }
    swgEndTask;
}

BOOLEAN send_4G_task_update(){
	static int l=0;
    swgBeginTask;
    while(1){
        getJsonData_updata();
			for(l=0;l<all_default_config.update_upload_interval;l++){
//						swgPrt("******==========update=======********\n");
        swgDelayXms(10000);
			}
    }
    swgEndTask;
}

#if 0//变化才上传，搁置了
BOOLEAN send_4G_task_ziban(){
    static uint8_t i=0;
	static int l=0;
    swgBeginTask;
    while(1){
        for(i=1;i<=ziban_ID_num;i++){
					if(can_ziban_data[i].alive){
//						swgPrt("******==========ziban%d input0=%d,inputtmp=%d====interval=%d===********\n",
						i,can_ziban_data[i].input[0],can_ziban_data[i].input_tmp[0],all_default_config.controller_upload_interval );
            if(can_ziban_data[i].relay_tmp[0] != can_ziban_data[i].relay[0]|| 
							can_ziban_data[i].relay_tmp[1] != can_ziban_data[i].relay[1] || 
							can_ziban_data[i].input_tmp[0] != can_ziban_data[i].input[0] || 
							can_ziban_data[i].input_tmp[1] != can_ziban_data[i].input[1] || 
							can_ziban_data[i].input_tmp[2] != can_ziban_data[i].input[2])
							{
								can_ziban_data[i].relay_tmp[0] = can_ziban_data[i].relay[0];
								can_ziban_data[i].relay_tmp[1] = can_ziban_data[i].relay[1];
								can_ziban_data[i].input_tmp[0] = can_ziban_data[i].input[0];
								can_ziban_data[i].input_tmp[1] = can_ziban_data[i].input[1];
								can_ziban_data[i].input_tmp[2] = can_ziban_data[i].input[2];
								getJsonData_ziban(i);
								}
							}
				for(l=0;l<all_default_config.controller_upload_interval;l++){
					swgDelayXms(250);
				}
			}
    }
    swgEndTask;
}
#else

//所有的都传
BOOLEAN send_4G_task_ziban(){
  static uint8_t i=0;
	static int l=0;
    swgBeginTask;
    while(1){
        for(i=1;i<=ziban_ID_num;i++){
					if(can_ziban_data[i].alive){
						getJsonData_ziban(i);
						}
					for(l=0;l<all_default_config.controller_upload_interval;l++){
						swgDelayXms(250);
						}
					}
				}
    swgEndTask;
}
		
//单开一个用于紧急的板子上传，不紧急的这里不上传
BOOLEAN send_4G_task_ziban_emergency(){
  static uint8_t i=0;
    swgBeginTask;
    while(1){
        for(i=1;i<=ziban_ID_num;i++){
					if(can_ziban_data[i].alive){
					if(can_ziban_data[i].relay[0]|can_ziban_data[i].relay[1]|can_ziban_data[i].input[0]|can_ziban_data[i].input[1]|can_ziban_data[i].input[2]){
						getJsonData_ziban(i);
						}
						}
						swgDelayXms(250);
			}
    }
    swgEndTask;
}

#endif

#if 0//变化才上传，搁置了
BOOLEAN send_4G_task_sensor(){
    static uint8_t j=0;
	static int l=0;
    swgBeginTask;
    while(1){
        for(j=0;j<Extern_ID_num;j++){
					if(all_sensor_params[j].alive){
//						swgPrt("******==========sensor%d==interval=%d=====********\n",j,all_default_config.sensor_upload_interval);
					if(all_sensor_params[j].temp0 != all_sensor_params[j].temp0_tmp 
						|| all_sensor_params[j].co_concentration != all_sensor_params[j].co_concentration_tmp 
					|| all_sensor_params[j].smoke != all_sensor_params[j].smoke_tmp 
					|| all_sensor_params[j].H2 != all_sensor_params[j].H2_tmp 
					|| all_sensor_params[j].VOC != all_sensor_params[j].VOC_tmp
					){
							all_sensor_params[j].temp0_tmp = all_sensor_params[j].temp0;
							all_sensor_params[j].co_concentration_tmp = all_sensor_params[j].co_concentration;
							all_sensor_params[j].smoke_tmp = all_sensor_params[j].smoke;
							all_sensor_params[j].H2_tmp = all_sensor_params[j].H2;
							all_sensor_params[j].VOC_tmp = all_sensor_params[j].VOC;
							getJsonData_sensor(j);
						swgPrt("*****temp=%d temp_tmp=%d****\n",all_sensor_params[j].temp0,all_sensor_params[j].temp0_tmp);
					}
				}
			for(l=0;l<all_default_config.sensor_upload_interval;l++){
        swgDelayXms(50);
			}
        }
    }
    swgEndTask;
}

#else
BOOLEAN send_4G_task_sensor(){
  static uint8_t j=0;
	static int l=0;
    swgBeginTask;
    while(1){
        for(j=0;j<Extern_ID_num;j++){
					if(all_sensor_params[j].alive){
//						swgPrt("******==========sensor%d==interval=%d=====********\n",j,all_default_config.sensor_upload_interval);
							getJsonData_sensor(j);
				}
			for(l=0;l<all_default_config.sensor_upload_interval;l++){
        swgDelayXms(50);
			}
        }
    }
    swgEndTask;
}
BOOLEAN send_4G_task_sensor_emergency(){
  static uint8_t j=0;
    swgBeginTask;
    while(1){
        for(j=0;j<Extern_ID_num;j++){
					if(all_sensor_params[j].alive&&all_sensor_params[j].warning){
//						swgPrt("******==========sensor%d==interval=%d=====********\n",j,all_default_config.sensor_upload_interval);
							getJsonData_sensor(j);
				}
        swgDelayXms(50);
        }
    }
    swgEndTask;
}

#endif
