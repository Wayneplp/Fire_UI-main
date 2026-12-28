#include "signal.h"

uint8_t can_err=0;

// 初始化按键信号量
uint32_t key_signal = 0;

detector_alarm_t detector_alarms[200]={0};

uint8_t sensor_fire_signal=0;       //传感器火灾信号
uint8_t sensor_gas_signal=0;        //传感器可燃气体信号
uint8_t manual_alarm_signal=0;      //手动报警信号

// 定义总的报警信号量
uint8_t global_alarm_signal = 0;  // 用于表示系统中存在任何类型的报警

// 定义总的火灾信号量
uint8_t global_fire_signal = 0;   // 用于表示系统中存在火灾报警

// 定义总的故障信号量
uint8_t global_fault_signal = 0;  // 用于表示系统中存在故障

// 紧急启动和停止信号量
uint8_t emergency_start_signal = 0;  // 紧急启动信号量
uint8_t emergency_stop_signal = 0;   // 紧急停止信号量

// 自动/手动模式信号量
uint8_t auto_mode_signal = 0;  // 默认自动模式，1为自动，0为手动，手动模式下不联动

uint8_t can1_err_signal = 0;
uint8_t can2_err_signal = 0;

// 声光报警器启用状态
uint8_t sound_light_enable = 1;  // 默认启用声光报警器

// 火灾延时启动标志位
uint8_t fire_delay_started = 0;  // 火灾延时启动标志位，1表示延时已启动，0表示未启动

uint8_t fire_extinguisher_start=0;

uint8_t reset_system_signal=0;


uint8_t zhuban_key_status[8]={0};//仓内主机按键状态


uint8_t main_power_flag=0;
uint8_t battery_fault_flag=0;
// 更新总信号量的函数
void update_global_signals(void)
{
    if(!get_reset_system_signal()){
        // 检查是否存在任何报警信号
        // swgPrt("update_global_signals\n");
        global_alarm_signal = (sensor_gas_signal); // 任意类型的报警是从气体报警信号得来
        
        // 检查是否存在火灾信号，一旦发生火灾信号，不能关闭报警信号，即使点了紧急停止，也只是停掉了灭火器，并没有停掉警报，并且需求上就是这么说的
        // global_fire_signal = (global_fire_signal||sensor_fire_signal||manual_alarm_signal);
        // 火灾报警是从 自己信号||传感器火灾信号||手动报警信号||紧急启动信号量
        global_fire_signal = (global_fire_signal||sensor_fire_signal || manual_alarm_signal||get_emergency_start_signal());
        // 检查是否存在故障信号
        static float tmp=0;
		// 做一阶低通滤波 / 指数滑动平均 EWMA
        tmp=0.95*tmp+0.05*(zhuban_status[2] || main_power_flag||battery_fault_flag||
        (zhuban_status[0] < all_default_config.detector_default_num) || 
        (zhuban_status[1] < all_default_config.ziban_default_num) ||
        (can_err&0x01));
        if(tmp>0.9){
            global_fault_signal = 1;
        }
        else{
            global_fault_signal = 0;
        }
        // global_fault_signal = (zhuban_status[2] || !adc_zhudian_on() || 
        //                   (zhuban_status[0] < all_default_config.detector_default_num) || 
        //                   (zhuban_status[1] < all_default_config.ziban_default_num) ||
        //                   (can_err&0x01));
        
    }
	else{
        global_fire_signal = 0;
        global_fault_signal = 0;
        global_alarm_signal = 0;
	}
    // global_fault_signal = (zhuban_status[2] || !adc_zhudian_on() || 
    //                       (zhuban_status[0] < all_default_config.detector_default_num) || 
    //                       (zhuban_status[1] < all_default_config.ziban_default_num) ||
    //                       (can_err&0x01));
    if(global_fault_signal){
        // swgPrt("zhuban_status[2]:%d,adc_zhudian_on():%d,zhuban_status[0]:%d,zhuban_status[1]:%d,can_err:%d\n",zhuban_status[2],adc_zhudian_on(),zhuban_status[0],zhuban_status[1],can_err);
    }
}

// 获取总报警信号状态
uint8_t get_global_alarm_signal(void)
{
    return global_alarm_signal;
}

// 获取总火灾信号状态
uint8_t get_global_fire_signal(void)
{
    return global_fire_signal||get_emergency_start_signal();
}

// 获取总故障信号状态
uint8_t get_global_fault_signal(void)
{
    return global_fault_signal;
}

// 清除总报警信号
void clear_global_alarm_signal(void)
{
    global_alarm_signal = 0;
}


// 清除总故障信号
void clear_global_fault_signal(void)
{
    global_fault_signal = 0;
}

// 紧急启动和停止信号量相关函数实现
void set_emergency_start_signal(void)
{
    // set_manual_mode_signal();//切换手动模式
    emergency_start_signal = 1;
    emergency_stop_signal = 0;  // 设置紧急启动时自动取消紧急停止
}

void set_emergency_stop_signal(void)
{
    // set_manual_mode_signal();//切换手动模式
    emergency_stop_signal = 1;
    emergency_start_signal = 0;  // 设置紧急停止时自动取消紧急启动
    // 取消尚未输出的请求，避免解除急停后沿用旧的倒计时。
    if (fire_delay_started || (fire_extinguisher_start && (relay_state & (BIT3 | BIT4)))) {
        clear_fire_delay_started();
        clear_fire_extinguisher_start();
        web_signal_fire = 0;
    }
}
void clear_emergency_start_stop_signal(void)
{
    emergency_start_signal = 0;
    emergency_stop_signal = 0;
}

uint8_t get_emergency_start_signal(void)
{
    return emergency_start_signal;
}

uint8_t get_emergency_stop_signal(void)
{
    return emergency_stop_signal;
}

// 自动/手动模式信号量相关函数实现
void toggle_auto_mode_signal(void)
{
    auto_mode_signal = !auto_mode_signal;  // 切换模式
}

void set_manual_mode_signal(void)
{
    
	LED_On(LED_SOUND_LIGHT_FAULT);
  auto_mode_signal = 0;
}

uint8_t get_auto_mode_signal(void)
{
		if(auto_mode_signal){
				LED_Off(LED_SOUND_LIGHT_FAULT);
		}
		else{
				LED_On(LED_SOUND_LIGHT_FAULT);
		}
    return auto_mode_signal;
}

// 手动报警信号相关函数
void set_manual_alarm_signal(void)
{
	clear_emergency_start_stop_signal();//手动报警时清除原本紧急停止状态
    manual_alarm_signal = 1;
}

void clear_manual_alarm_signal(void)
{
    manual_alarm_signal = 0;
}

uint8_t get_manual_alarm_signal(void)
{
    return manual_alarm_signal;
}

// 声光报警器启用状态相关函数实现
void enable_sound_light(void)
{
    sound_light_enable = 1;
}

void disable_sound_light(void)
{
    sound_light_enable = 0;
}

void toggle_sound_light(void)
{
    sound_light_enable = !sound_light_enable;
}

uint8_t get_sound_light_status(void)
{
    return sound_light_enable;
}

// 根据系统状态更新继电器状态的总函数
volatile uint8_t web_signal_fire = 0;
static volatile uint8_t remote_delay_cancelled;
static uint8_t delay_auto_mode;

void cancel_remote_fire_request(void)
{
    // CAN2 撤销后即使同一刷新周期又收到启动，新请求也须重新计时。
    web_signal_fire = 0;
    remote_delay_cancelled = 1;
}

void update_relay_state(void)
{
    // 保存原始继电器状态用于检测变化
    uint16_t old_relay_state = relay_state;
    
    // 获取当前系统状态
    uint8_t is_auto_mode = get_auto_mode_signal();
    uint8_t is_fire_alarm = get_global_fire_signal();
    uint8_t is_gas_alarm = get_global_alarm_signal();
    uint8_t is_fault = get_global_fault_signal();
    uint8_t is_emergency_start = get_emergency_start_signal();
    uint8_t is_emergency_stop = get_emergency_stop_signal();
    uint8_t data[2]={0};
    // 箱上蜂鸣器控制 (BIT0) - 故障或火警时启动
    if (get_sound_light_status() && (is_fault || is_fire_alarm)) {
//				swgPrt("get_sound_light_status=%d,isfault=%d,is_fire_alarm=%d\n",get_sound_light_status(),is_fault,is_fire_alarm);
        relay_state &= ~BIT0; // 激活继电器1（低电平有效）
    } else {
        relay_state |= BIT0;  // 关闭继电器1
    }
        
    // 声光报警控制 (BIT1) - 火警时启动
    if (get_sound_light_status() && is_fire_alarm) {
        relay_state &= ~BIT1; // 激活继电器2
    } else {
        relay_state |= BIT1;  // 关闭继电器2
    }
    
    // 放气指示牌控制 (BIT2) - 火警时启动
    if (is_fire_alarm) {
        relay_state &= ~BIT2; // 激活继电器3
    } else {
        relay_state |= BIT2;  // 关闭继电器3
    }


    //输出继电器控制，气体报警且火灾不报警时，输出，火灾报警时关闭
    // if(sensor_gas_signal&&!global_fire_signal){
    //     swgPrt("220V输出\n");
    // } else {
    //     swgPrt("220V关闭\n");
    // }
    
    // 灭火装置控制 (BIT3, BIT4) - 火警时，自动状态下联动启动
    //但是现在并没有将这两个继电器加入联动，所以手动自动都只听紧急启停的

    #if 0
    //紧急启停时一定是手动，自动时听自动逻辑
    if ((is_fire_alarm && is_auto_mode)|| (!is_auto_mode) && (is_emergency_start)) {
        relay_state &= ~(BIT3 | BIT4); // 激活继电器4和5
    } else {
        relay_state |= (BIT3 | BIT4);  // 紧急停止时关闭
    }
    #else
    //对面不想要这个逻辑，这两个继电器完全听启停的和报警的
    // if ((is_fire_alarm)&&(!is_emergency_stop)||(is_emergency_start)) {
    //     relay_state &= ~(BIT3 | BIT4); // 激活继电器4和5
    // } else {
    //     relay_state |= (BIT3 | BIT4);  // 紧急停止时关闭
    // }
    // 新逻辑：自动状态下，is_fire_alarm或is_emergency_start激活时继电器动作；
    // 手动状态下，仅is_emergency_start激活时动作，其他情况不动作
    // 仅处理主板尚未吸合的等待窗口，不改变已运行输出或分区的控制条件。
    if (relay_state & (BIT3 | BIT4)) {
        if (fire_delay_stop_pressed()) {
            is_emergency_stop = 1;
            web_signal_fire = 0;
        }
        if (!is_emergency_start && (fire_delay_started || fire_extinguisher_start) &&
            (delay_auto_mode != is_auto_mode || (!is_auto_mode && remote_delay_cancelled))) {
            clear_fire_delay_started();
            clear_fire_extinguisher_start();
        }
    }
    if (is_auto_mode) {
        if ((is_fire_alarm || is_emergency_start) && !is_emergency_stop) {
            if(get_fire_extinguisher_start()){
                if(relay_state&BIT3){
                data[0]=0x03;
                data[1]=0x01;
                store_history_record(control_type,0,data);
                }
                relay_state &= ~(BIT3 | BIT4); // 激活继电器4和5
            }
            else{
                set_fire_delay_started();
            }
        } else {
            clear_fire_extinguisher_start();
            clear_fire_delay_started();
            // swgPrt("relay_state&BIT3:%d\n",relay_state&BIT3);
            if(!(relay_state&BIT3)){
                data[0]=0x03;
                data[1]=0x00;
                swgPrt("灭火装置停止\n");
                store_history_record(control_type,0,data);
            }
            relay_state |= (BIT3 | BIT4);  // 关闭继电器4和5
        }
    } else { // 手动模式
        if ((is_emergency_start && !is_emergency_stop)||web_signal_fire==1) {
            if(get_fire_extinguisher_start()){
                if(relay_state&BIT3){
                data[0]=0x03;
                data[1]=0x01;
                store_history_record(control_type,0,data);
							}
                relay_state &= ~(BIT3 | BIT4); // 激活继电器4和5
            }
            else{
                set_fire_delay_started();
            }
        } else {
            clear_fire_extinguisher_start();
            clear_fire_delay_started();
            if(!(relay_state&BIT3)){
                data[0]=0x03;
                data[1]=0x00;
                swgPrt("灭火装置停止\n");
                store_history_record(control_type,0,data);
            }
            relay_state |= (BIT3 | BIT4);  // 关闭继电器4和5
        }
    }
    #endif

    
    
    // 火警信号（干节点）控制 (BIT7) - 火警时闭合
    if (is_fire_alarm) {
//        relay_state &= ~BIT7; // 激活继电器8
        relay_state &= ~BIT8; // 激活继电器9
        relay_state &= ~BIT9; // 激活继电器10
			
//				swgPrt("关闭四个220v\n");
        relay_state |= BIT10; // 关闭继电器11
        relay_state |= BIT11; // 关闭继电器12
        relay_state |= BIT12; // 关闭继电器13
        relay_state |= BIT13; // 关闭继电器14
				
    } else {
//        relay_state |= BIT7; //	关闭继电器9
        relay_state |= BIT8; //	关闭继电器9
        relay_state |= BIT9;  // 关闭继电器10
			if(sensor_gas_signal){
//				swgPrt("激活四个220v\n");
        relay_state &= ~BIT10; // 激活继电器11
        relay_state &= ~BIT11; // 激活继电器12
        relay_state &= ~BIT12; // 激活继电器13
        relay_state &= ~BIT13; // 激活继电器14
				
			}
    }
    
    // 如果继电器状态有变化，更新硬件
    if (old_relay_state != relay_state) {
        relay_control(relay_state);
        zhuban_status[5] = ~((uint8_t)relay_state); // 更新输出情况
        zhuban_status[7] = is_auto_mode; // 更新自动/手动模式状态
				swgPrt("hhhh\n");
    }
}

// 定义服务器指令相关变量
uint8_t server_cmd_signal = 0;        // 服务器指令信号量
char server_cmd_content[100] = {0};  // 服务器下发的指令具体内容

void process_server_cmd(void) {
    // 处理服务器指令
    int cmd_type = 0;
    if(server_cmd_signal){
        swgPrt("处理服务器指令: %s\n", server_cmd_content);
//        
//        getJsonData_setok();
        // Local update URL example omitted.
        // 解析服务器指令
        if (strstr(server_cmd_content, "CMD") != NULL) {
            swgPrt("接收到了CMD指令\n");
            if(strstr(server_cmd_content,"CMD1")!=NULL){
                cmd_type=1;
                
                while(json_dequeue()){
                    swgDelay1ms(100);
                }
                swgPrt("缓冲发完了\n");
            }
            else if(strstr(server_cmd_content,"CMD2")!=NULL){
                cmd_type=2;
            }
            else if(strstr(server_cmd_content,"CMD3")!=NULL){
                cmd_type=3;
            }
            swgPrt("cmd_type:%d\n",cmd_type);
            // return;
            server_cmd_signal=0;
            if(cmd_type){
                // 根据指令类型执行不同操作
                switch (cmd_type) {
                    case 1:  // 升级指令
                        swgPrt("收到升级指令\n");
												
												getJsonData_setok();
												sprintf((char*)all_BL_default_config.firmware_update_addr,"%s\r\n",server_cmd_content);
												
										
												Write_BL_Config_To_Flash(&all_BL_default_config, sizeof(Init_BL_Config_t));
												swgPrt("download_addr%s\n",all_BL_default_config.firmware_update_addr);
                        iap_interface_set_update_flage();//设置更新标志
                        swgPrt("待会要回传更新标志\n");
													iap_interface_reset_mcu();  // 复位MCU
                        break;
                        
                    case 2:  // 上传时间间隔设置
                        {   
                            swgPrt("修改上传时间间隔cmd_params:%s\n",server_cmd_content);
                            int D1 = 0, D2 = 0, D3 = 0, D4 = 0;
                            
                            sprintf((char*)server_cmd_content, "%s\r\n",server_cmd_content);
                            swgPrt("fixed_cmd_params:%s\n",server_cmd_content);
                            // if(sscanf(strIn, "\{\"CMD2\":\"[%d,%d,%d", &D1, &D2, &D3) == 3) {
                            //     swgPrt("D1:%d,D2:%d,D3:%d\n", D1, D2, D3);
                            // }
		                    if(sscanf(server_cmd_content, "{\"CMD2\":[%d,%d,%d,%d", &D1, &D2, &D3, &D4) == 4) {
                                all_default_config.PC_upload_interval = D1;
                                all_default_config.sensor_upload_interval = D2;
                                all_default_config.controller_upload_interval = D3;
																all_default_config.update_upload_interval=D4;
                                save_config();
																getJsonData_setok();
                                }
    
                            else{
                                swgPrt("上传时间间隔参数格式错误\n");
															
																getJsonData_setfail();
																		
                            }
                        }
                        break;
                    case 3:  // 设置ip和端口
                        {   
													static char ip_temp[100]={0};
													static int port_temp=0;
                          swgPrt("设置ip和端口cmd_params:%s\n",server_cmd_content);
													if(sscanf(server_cmd_content,"{\"CMD3\":\"%d,%40[^\"]\"}",&port_temp,ip_temp)==2){
														swgPrt("strIn:%s\n",server_cmd_content);
														swgPrt("cmd3 port=%d, ip=%s\n",port_temp,ip_temp);
														all_BL_default_config.data_communicate_port=port_temp;
														strncpy((char*)all_BL_default_config.data_communicate_addr, ip_temp, sizeof(ip_temp) - 1);
														swgPrt("all_BL_default_config.addr=%s port=%d\n",(char*)all_BL_default_config.data_communicate_addr,all_BL_default_config.data_communicate_port);
														Write_BL_Config_To_Flash(&all_BL_default_config, sizeof(all_BL_default_config));
																getJsonData_setok();
														swgSetFlag(_4G_RECONNECT_FLAG);
                                }
    
                            else{
                                swgPrt("ip和端口设置错误\n");
																swgPrt("strIn:%s\n",strIn);
															
																getJsonData_setfail();
																		
                            }
                        }
                        break;

                    default:
                        swgPrt("未知指令类型: %d\n", cmd_type);
                        break;
                }
            }
        }
    }
    server_cmd_signal = 0;
}

//void process_server_cmd(void) {
//    // 处理服务器指令
//    if(server_cmd_signal){
//        swgPrt("处理服务器指令: %s\n", server_cmd_content);
//        // 解析服务器指令
//        if (strstr(server_cmd_content, "CMD") != NULL) {
//            int cmd_type = 0;
//            char cmd_params[80] = {0};
//            
//            // 提取CMD后的数字和参数
//            if (sscanf(server_cmd_content, "\"CMD%d\":%s", &cmd_type, cmd_params) >= 1) {
//                swgPrt("指令类型: %d, 参数: %s\n", cmd_type, cmd_params);
//                
//                // 根据指令类型执行不同操作
//                switch (cmd_type) {
//                    case 1:  // 升级指令
//                        swgPrt("收到升级指令\n");
//												iap_interface_reset_mcu();  // 复位MCU
//                        break;
//                        
//                    case 2:  // 上传时间间隔设置
//                        {
//                            int D1 = 0, D2 = 0, D3 = 0;
//                            // 解析参数 [D1,D2,D3]
//                            if (sscanf(cmd_params, "[%d,%d,%d]", &D1, &D2, &D3) >= 3) {
//                                swgPrt("设置上传时间间隔: PC=%d, sensor=%d, 分区控制器=%d\n", D1, D2, D3);
//                                all_default_config.PC_upload_interval = D1;
//                                all_default_config.sensor_upload_interval = D2;
//                                all_default_config.controller_upload_interval = D3;
//                                save_config();
//                            } else {
//                                swgPrt("上传时间间隔参数格式错误\n");
//                            }
//                        }
//                        break;

//                    default:
//                        swgPrt("未知指令类型: %d\n", cmd_type);
//                        break;
//                }
//            }
//        }
//    }
//    server_cmd_signal = 0;
//}



// 火灾延时启动标志位相关函数
static uint16_t fire_delay_last_ms;
static uint32_t fire_delay_remaining_ms;

void set_fire_delay_started(void)
{
    // 继电器任务会重复请求，只在本轮开始时读取已确认的秒数。
    if (fire_delay_started) return;
    if (get_emergency_stop_signal()) {
        web_signal_fire = 0;
        return;
    }
    delay_auto_mode = auto_mode_signal;
    remote_delay_cancelled = 0;
    fire_delay_last_ms = (uint16_t)swg1ms;
    fire_delay_remaining_ms = (uint32_t)all_default_config.fire_delay_default_num * 1000u;
    fire_delay_started = 1;
}

void clear_fire_delay_started(void)
{
    fire_delay_started = 0;
    fire_delay_remaining_ms = 0;
}

uint8_t fire_delay_elapsed(void)
{
    if (!fire_delay_started) return 0;
    // TIM4 每 65536 ms 回绕。仅对相邻采样做 16 位差，剩余时间保留 32 位。
    uint16_t now = (uint16_t)swg1ms;
    uint16_t elapsed = (uint16_t)(now - fire_delay_last_ms);
    fire_delay_last_ms = now;
    if (elapsed >= fire_delay_remaining_ms) {
        fire_delay_remaining_ms = 0;
        return 1;
    }
    fire_delay_remaining_ms -= elapsed;
    return 0;
}

uint8_t get_fire_delay_started(void)
{
    return fire_delay_started;
}

// 灭火器启动标志位相关函数
void set_fire_extinguisher_start(void)
{
    fire_extinguisher_start = 1;
}

void clear_fire_extinguisher_start(void)
{
    fire_extinguisher_start = 0;
}

uint8_t get_fire_extinguisher_start(void)
{
    return fire_extinguisher_start;
}

void set_reset_system_signal(void)
{
    swgPrt("请重启系统\n");
    reset_system_signal = 1;
}

void clear_reset_system_signal(void)
{
    reset_system_signal = 0;
}

uint8_t get_reset_system_signal(void)
{   
    return reset_system_signal;
}

