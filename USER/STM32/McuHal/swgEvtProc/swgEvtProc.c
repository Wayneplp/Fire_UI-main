#include "swgEvtProc.h"
#include "swgTime.h"
#include "ConfigModuleNoBlock.h"
#include "led_key.h"
#include "swgPrt1.h"
#include "swgBoard1.h"

int flash_flag1=0;
int flash_flag2=0;//让4Gsend发完的标志位

//定义任务状态机编号

//======task========
//task1:软串口切换为发，输出灯的信息，转换模式为收，等待100ms
//用于灯信息的输出
/*
 * Lamp_message位定义:
 * 0x01   - 故障
 * 0x02   - 报警
 * 0x04   - 自检
 * 0x08   - 系统故障
 * 0x10   - 声光启动
 * 0x20   - 声光故障
 * 0x40   - 消音指示
 * 0x80   - 主电工作
 * 0x100  - 备电工作
 * 0x200  - 电源故障
 * 0x400  - 火警
 */
uint8_t ziban_warning_num=0;

void Lamp_task(){
	//主电备电指示灯
	 uint8_t data[2]={0};
	 if(adc_zhudian_on()){
		LED_On(LED_MAIN_POWER);
		LED_Off(LED_BACKUP_POWER);
	 }
	 else{
		LED_Off(LED_MAIN_POWER);
		LED_On(LED_BACKUP_POWER);
	 }
	 if(!adc_zhudian_on()){
		if(!main_power_flag){
            enable_sound_light();  // 主电故障首次出现
			swgPrt("主电故障\n");// 
			data[0]=41;
			data[1]=41;
			store_history_record(fault_type,41,data);
			main_power_flag=1;
		}
	 }
	 else{
		main_power_flag=0;
	 }

	 
	 if(adc_weidong_on()){
		if(!battery_fault_flag){
            enable_sound_light();  // 备电故障首次出现
		swgPrt("备电故障\n");// 
		data[0]=41;
		data[1]=42;
		store_history_record(fault_type,41,data);
		battery_fault_flag=1;
		}
	 }
	 else{
		battery_fault_flag=0;
	 }
	 if(battery_fault_flag||main_power_flag){
		LED_On(LED_POWER_FAULT);
	 }
	 else{
		LED_Off(LED_POWER_FAULT);
	 }



	 //火警报警
	//  swgPrt("get_global_fire_signal=%d\n",get_global_fire_signal());
	 if(get_global_fire_signal()){
		 LED_On(LED_FIRE);
	 }
	 else{
		LED_Off(LED_FIRE);
	 }


	 //可燃气体报警
	 if(get_global_alarm_signal()){
		LED_On(LED_GAS_ALARM);
	 }


	 
	 //故障
	 if(get_global_fault_signal()){	
			//代表探测器出现了故障或主电断开或探测器数量不对
		 LED_On(LED_FAULT);
		 if(log_display){
			// if(zhuban_status[2])
			// 	swgPrt("故障灯亮原因: 探测器故障, 故障数量=%d\n", zhuban_status[2]);
			// if(!adc_zhudian_on())
			// 	swgPrt("故障灯亮原因: 主电断开\n");
			// if(zhuban_status[0]!=all_default_config.detector_default_num)
			// 	swgPrt("故障灯亮原因: 探测器数量不对, 当前=%d, 应为=%d\n", zhuban_status[0], all_default_config.detector_default_num);
			// if(zhuban_status[1]!=all_default_config.ziban_default_num)
			// 	swgPrt("故障灯亮原因: 子板数量不对, 当前=%d, 应为=%d\n", zhuban_status[1], all_default_config.ziban_default_num);
	 	}	
	 }
	 else{
		LED_Off(LED_FAULT);
	 }
	 //if(zhuban_status[6]||adc_weidong_on()||ziban_warning_num){
	//  if(adc_weidong_on()||ziban_warning_num){//主板8个输入不在作为报警标志
	// 	LED_On(LED_FIRE);
	//  }
	 
	 if(LED_IsOn(LED_GAS_ALARM)|| LED_IsOn(LED_FIRE)||ziban_warning_num){
		LED_On(LED_SOUND_LIGHT_START);
	 }
	 else{
		LED_Off(LED_SOUND_LIGHT_START);
	 }
	 if(can_err){
		LED_On(LED_SYSTEM_FAULT);
	 }	
	 else{
		LED_Off(LED_SYSTEM_FAULT);
	 }
	 if(!get_sound_light_status()){
		LED_On(LED_MUTE);
	 }
	 else{
		LED_Off(LED_MUTE);
	 }
	 LED_task_send(0x01);
}

void BUZZER_task(){
	// swgPrt("get_global_fire_signal=%d\n",get_global_fire_signal());
	// swgPrt("get_global_alarm_signal=%d\n",get_global_alarm_signal());
	// swgPrt("get_global_fault_signal=%d\n",get_global_fault_signal());

	 if(get_global_fire_signal()){
		BUZZER_On(100);//火警或者火警响1000ms/1s
	 }
	 else if(get_global_alarm_signal()){	
		BUZZER_On(50);
	 }
	 else if(get_global_fault_signal()){
		BUZZER_On(1);//备电工作响50ms/1s
	 }
	 else{
		BUZZER_On(0);//正常工作不响
	 }
	 
	BUZZER_Check();		//蜂鸣器任务
}


BOOLEAN reset_task(){
	swgBeginTask;
	swgWaitFlag(reset_key_flag);
	
	MAX_TEMP=72;
	MAX_CO=20;
	MAX_H2=20;
	MAX_SMOKE=20;
	MAX_VOC=20;
	swgEndTask;
}


uint16_t MAX_TEMP=71;
uint16_t MAX_CO=20;
uint16_t MAX_H2=20;
uint16_t MAX_SMOKE=20;
uint16_t MAX_VOC=20;
//检测已选设备各传感器是否超标
BOOLEAN ISEXCEEDED_task(){
	uint8_t i=1;
	uint8_t i_temp=0;
	uint8_t i_co=0;
	uint8_t i_h2=0;
	uint8_t i_voc=0;
	uint8_t i_smoke=0;
	while(i++<Extern_ID_num){//i其实就是ID号
		if(ID_Onlinelist[i]){
				//swgPrt("ID:%x Temp:%x\n",i,all_sensor_params[i].temp0);
			if(all_sensor_params[i].temp0>MAX_TEMP){
				//swgPrt("ID:%x Temp:%x\n",i,all_sensor_params[i].temp0);
				i_temp=1;
				}
			if(all_sensor_params[i].co_concentration>MAX_CO){
				i_co=1;
				}
			if(all_sensor_params[i].H2>MAX_H2){
				i_h2=1;
				}
			if(all_sensor_params[i].smoke>MAX_SMOKE){
				//swgPrt("ID:%x smoke:%x\n",i,all_sensor_params[i].smoke);
				i_smoke=1;
				}
			if(all_sensor_params[i].H2>MAX_VOC){
				i_voc=1;
				}
		}
	}
	i=1;
	
	if(i_temp){
		swgSetFlag(TEMP_EXCEEDED);
	}
	else{
		swgClrFlag(TEMP_EXCEEDED);
	}
	if(i_co){
		swgSetFlag(CO_EXCEEDED);
	}
	else{
		swgClrFlag(CO_EXCEEDED);
	}
	if(i_smoke){
		swgSetFlag(SMOKE_EXCEEDED);
	}
	else
		swgClrFlag(SMOKE_EXCEEDED);
	if(i_voc){
		swgSetFlag(VOC_EXCEEDED);
	}
	else
		swgClrFlag(VOC_EXCEEDED);
	if(i_h2){
		swgSetFlag(H2_EXCEEDED);
	}
	else
		swgClrFlag(H2_EXCEEDED);
	return 1;
}

//======================================
//以下query_sensor函数按需调用
//外接模块发送查询指令
BOOLEAN extern_sensor_task(){
	static uint8_t i=1;
	static uint8_t can_data[8]={0};
	swgBeginTask;
	while(i++<Extern_ID_num){//i其实就是ID号，从1到200号
		if(ID_Onlinelist[i]){
			//=================================================================
			//==========================发送查询指令===========================
			can_data[0]=0xA7;
			can_data[1]=0x41;
			can_data[2]=0x0;
			swgDelayXms(1);//跳出，下次再发送
			//查询传感器数值报文,返回三个字节数据：CO，温度，烟雾标志
			can_data[0]=0xab;
			can_data[1]=0x01;
			can_data[2]=0x0;
			Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			
			//查询外接温度传感器数值
			can_data[0]=0xab;
			can_data[1]=0x02;
			can_data[2]=0x0;
			Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			
			//查询烟雾传感器数值
			can_data[0]=0xab;
			can_data[1]=0x03;
			can_data[2]=0x0;
			Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
		
			//查询传感器报警标志
			can_data[0]=0xa7;
			can_data[1]=0x21;
			can_data[2]=0x10;
			//Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			
			//查询氢气传感器报警标志
			can_data[0]=0xa7;
			can_data[1]=0x21;
			can_data[2]=0x06;
			//Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			
			//查询VOC传感器报警标志
			can_data[0]=0xa7;
			can_data[1]=0x21;
			can_data[2]=0x07;
			//Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			//查询传感器高中低报警标志
			can_data[0]=0xa7;
			can_data[1]=0x21;
			can_data[2]=0x15;
			//Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			//查询传感器浓度值7
			can_data[0]=0xab;
			can_data[1]=0x11;
			can_data[2]=0x0;
			Query_Sensor(i,can_data);
			swgDelayXms(10);//跳出，下次再发送0
			//查询故障状态
			can_data[0]=0xa7;
			can_data[1]=0x42;
			can_data[2]=0x0;
			//Query_Sensor(i,can_data);
			swgDelayXms(1);//跳出，下次再发送
			}
			
		}
	i=1;
	swgEndTask;

}


uint8_t data_u4[16];
uint8_t data_u4_send[16];
BOOLEAN monitor_receive(){
	swgBeginTask;
	swgWaitFlagX(touch_monitor);
		if (data_u4[0] == 0x83) {
			switch (data_u4[1]) {
				case 0x00:
					break;
				case 0x06:
					{
						switch(data_u4[2]){
							case 0x00:
								swgSetFlag(silent_flag);
								can_ziban_data[5].relay[0]=1-can_ziban_data[5].relay[0];
								break;
							case 0x01:
								swgSetFlag(self_check_flag);
								can_ziban_data[5].relay[1]=1-can_ziban_data[5].relay[1];
								break;
							case 0x02:
								break;
							case 0x03:
								break;
							default:
								break;
						}

					}
					break;
				default:
					// ′|àí?????′?¨ò?μ??é??￡¨è?1?Dèòa￡?
					break;
			}
		}

		swgEndTask;
		return 0;
	}


uint8_t data_u1[3] = {0};	
// BOOLEAN web_receive_task(){
// 	swgBeginTask;
// 	swgWaitFlag(web_received_flag);//接收到网页信息
// 	if(data_u1[0]){	//子板的两个继电器
// 		switch (data_u1[0]){
// 			case 0x01:	//继电器1
// 				//swgPrt("jidianqi1gengxin\n");
// 				can_ziban_data[5].relay[0]=1-can_ziban_data[5].relay[0];
// 				ziban_OUT(0x05, can_ziban_data[0x05].relay);
// 				break;
// 			default:
// 				break;
// 			}
// 		data_u1[0]=0;
// 		}
// 	if(data_u1[1]){	//4路控制按键+2路继电器
// 		switch (data_u1[1]){
			
// 			case 0x01:	//阀9
// 				relay_state^=0x100;//继电器9开关

// 				break;
// 			case 0x04:	//阀10

// 				break;
// 			case 0x10:	//消音		//pc13 
// 				swgSetFlag(silent_flag);
// 				relay_state^=0x400;
// 				break;
// 			case 0x20:	//自检		//pc14
// 				swgSetFlag(self_check_flag);
// 				relay_state^=0x800;
				
// 				break;
// 			case 0x40:	//控制按钮3	//pc15
// 				relay_state^=0x1000;

// 				break;
// 			case 0x80:	//
// 				can_ziban_data[5].relay[1]=1-can_ziban_data[5].relay[1];
// 				ziban_OUT(0x05, can_ziban_data[0x05].relay);

// 				break;
// 			}
// 		data_u1[1]=0;
// 		}
// 	if(data_u1[2]){	//8路继电器
// 		#if 0
// 		switch (data_u1[2]){
// 			case 0x01:	//阀1
// 				relay_state^=0x01;//继电器1开关

// 				break;
// 			case 0x02:	//阀2
// 				relay_state^=0x02;//继电器2开关

// 				break;
// 			case 0x04:	//阀3
// 				relay_state^=0x04;//继电器3开关

// 				break;
// 			case 0x08:	//阀4
			
// 				relay_state^=0x08;//继电器4开关

// 				break;
// 			case 0x10:	//阀5
// 				relay_state^=0x10;//继电器5开关

// 				break;
// 			case 0x20:	//阀6
// 				relay_state^=0x20;//继电器6开关

// 				break;
// 			case 0x40:	//阀7
// 				relay_state^=0x40;//继电器7开关
// 				break;
// 			case 0x80:	//阀8
// 				relay_state^=0x80;//继电器8开关
// 				break;
// 			}
// 		data_u1[2]=0;
// 		#else
// 		relay_state=relay_state^data_u1[2];

// 		#endif

// 		}

// 	swgEndTask;

// }





/*
//存储主板上一些状态信息，0~4字节分别代表
(0)alivenum,
(1)ziban_alive_num,
(2)faults_num,
(3)warning_num,
(4)warning-highest
(5)继电器状况 relay_status
(6)输入状况 input_status,代表了8个输入引脚状态，对应火警信号
(7)仓内主机自动手动模式上传
*/
uint8_t zhuban_status[8]={0};
uint8_t sensor_fault_list[Extern_ID_num]={0};
// 中断只锁存有效分区输入的上升沿，不操作声光输出或普通联动计数。
// 两次扫描之间已恢复的新事件仍可提示，重复报文不再次提示。
static volatile uint8_t zone_sound_pending;
void sample_zone_sound(uint8_t id, const uint8_t *input)
{
    static uint8_t previous[ziban_ID_num + 1];
    if (!id || id > ziban_ID_num || id > all_default_config.ziban_default_num ||
        get_reset_system_signal() || input[0] > 1 || input[1] > 1 || input[2] > 1) return;
    uint8_t active = input[0] | (input[1] << 1) | (input[2] << 2);
    if (active & ~previous[id]) zone_sound_pending = 1;
    previous[id] = active;
}

// 消音单独跟踪每台探测器的实时通道。历史锁存、等级变化和重报不产生新事件。
static void check_detector_sound(unsigned id, uint8_t offline_ticks)
{
    enum {
        HEAT = 1, SMOKE = 2, CO = 4, HYDROGEN = 8, VOC = 16,
        SENSOR_FAULT = 32, DEVICE_FAULT = 64, SUMMARY = 128,
        WAIT_DETAIL = 256, WAIT_FAULT = 512, OFFLINE_NOTIFIED = 1024
    };
    static uint16_t previous[Extern_ID_num];
    uint16_t active = 0, old, raised;
    old = previous[id];

    if (!ID_Onlinelist[id]) {
        // 新离线可能先触发总故障，之后才写历史。两者只提示一次。
        if (!offline_ticks && !get_global_fault_signal()) old |= WAIT_FAULT;
        if (!(old & OFFLINE_NOTIFIED) &&
            (offline_ticks == 200 || ((old & WAIT_FAULT) && get_global_fault_signal()))) {
            old |= OFFLINE_NOTIFIED;
            enable_sound_light();
        }
        previous[id] = old;
        return;
    }

    if (all_sensor_params[id].warning > 1) active |= SUMMARY;
    if (all_sensor_params[id].temp_alarm_level) active |= HEAT;
    if (all_sensor_params[id].smoke_alarm_level) active |= SMOKE;
    if (all_sensor_params[id].co_alarm_level) active |= CO;
    if (all_sensor_params[id].H2_alarm_level) active |= HYDROGEN;
    if (all_sensor_params[id].voc_alarm_level) active |= VOC;
    if (all_sensor_params[id].faults == 2) active |= SENSOR_FAULT;
    if (all_sensor_params[id].faults == 3) active |= DEVICE_FAULT;
    raised = active & ~old;

    // 同一火警的汇总帧和温/烟明细可能相隔数秒，先到的帧已提示过。
    if ((raised & SUMMARY) && ((old | active) & (HEAT | SMOKE))) raised &= ~SUMMARY;
    if ((active & SUMMARY) && !(active & (HEAT | SMOKE)) &&
        ((raised & SUMMARY) || (old & WAIT_DETAIL))) active |= WAIT_DETAIL;
    if ((old & WAIT_DETAIL) && (active & (HEAT | SMOKE)) != (HEAT | SMOKE))
        raised &= ~(HEAT | SMOKE);

    previous[id] = active;
    if (raised) enable_sound_light();
}

void warning_message_task(){
	//统计在线外接探测器数量并-1s，统计故障数量，统计预警/报警数量，统计最高预警等级
	uint8_t alive_num=0;//探测器在线数量
	uint8_t ziban_alive_num=0;
	uint8_t faults_num=0;//故障数量
	uint8_t warning_num=0;
	uint8_t warning_highest=0;
	uint8_t data[2];
	static uint8_t sensor_offline_log[Extern_ID_num]={0};		//记录已经加入历史记录的离线探测器
	static uint8_t ziban_offline_log[ziban_ID_num + 1] = {0}; // 记录已加入历史记录的离线子板
    static uint8_t last_can_errors;
    uint8_t bus_errors = can_err & 3;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    uint8_t zone_event = zone_sound_pending;
    zone_sound_pending = 0;
    __set_PRIMASK(mask);
    if (zone_event || (bus_errors & ~last_can_errors)) enable_sound_light();
    last_can_errors = bus_errors;
	for(int i=1;i<all_default_config.detector_default_num+1;i++){
		if (i < Extern_ID_num) check_detector_sound(i, sensor_offline_log[i]);
        if(ID_Onlinelist[i]==0){//探测器未在线,给3s时间确认
			//swgPrt("探测器%d未在线,log=%d\n",i,sensor_offline_log[i]);
			if(sensor_offline_log[i]==200){
				data[0] = 1;
				data[1] = i;
				store_history_record(fault_type,i,data);
				sensor_offline_log[i]++;
			}
			else if (sensor_offline_log[i]>240)//防止超过uint8_t范围
			{
				sensor_offline_log[i]=201;
			}
			else{
				sensor_offline_log[i]++;
			}
		}
		else{
			sensor_offline_log[i]=0;
			if(all_sensor_params[i].alive){
				all_sensor_params[i].alive--;
				alive_num++;
				}
			else{
				ID_Onlinelist[i]=0;
				swgPrt("sensor %d off\n",i);
			}
			// if(all_sensor_params[i].faults!=0&& all_sensor_params[i].faults!=4){
			if(all_sensor_params[i].faults){
				faults_num++;
				}
			//说明有warning信息
			if(all_sensor_params[i].warning>1){
				// swgPrt("warning=%d\n",i);
				warning_num++;
				warning_highest=all_sensor_params[i].warning>warning_highest?all_sensor_params[i].warning:warning_highest;

				if(all_sensor_params[i].warning>=1){//设置或清除触发状况
					set_trig(sensor_IN_base+i);
					}
				}
				// else{
				// 	clr_trig(sensor_IN_base+i);
				// 	}
				//传感器故障记录,如果故障等级发生变化，则记录
			if(all_sensor_params[i].faults&&(all_sensor_params[i].faults!=sensor_fault_list[i])){//设置或清除触发状况
				sensor_fault_list[i]=all_sensor_params[i].faults;
				data[0] = 0;
				data[1] = all_sensor_params[i].faults;
				store_history_record(fault_type,i,data);
				}
			
			// 传感器的两个字节分别代表传感器类型和传感器报警等级
			// 0：温度，1：co，2：烟雾，3：氢气，4：voc
			#if 1
			if(all_sensor_params[i].temp_alarm_level&&detector_alarms[i].temp_alarm==0){
				data[0] = 51;
				data[1] = all_sensor_params[i].temp_alarm_level;
				detector_alarms[i].temp_alarm = 1;
				sensor_fire_signal=1;
				store_history_record(warning_type,i,data);
				swgPrt("温度报警%d\n",i);
			}
			if(all_sensor_params[i].smoke_alarm_level&&detector_alarms[i].smoke_alarm==0){
				data[0] = 52;
				data[1] = all_sensor_params[i].smoke_alarm_level;
				detector_alarms[i].smoke_alarm = 1;
				sensor_fire_signal=1;
				store_history_record(warning_type,i,data);
				swgPrt("烟雾报警%d\n",i);
			}
			if(all_sensor_params[i].co_alarm_level&&detector_alarms[i].co_alarm==0){
				data[0] = 1;
				data[1] = all_sensor_params[i].co_alarm_level;
				detector_alarms[i].co_alarm = 1;
				sensor_gas_signal=1;
				store_history_record(sensor_type,i,data);
				swgPrt("co报警%d\n",i);
			}	
			if(all_sensor_params[i].H2_alarm_level&&detector_alarms[i].h2_alarm==0){
				data[0] = 2;
				data[1] = all_sensor_params[i].H2_exceed_alarm;
				detector_alarms[i].h2_alarm = 1;
				sensor_gas_signal=1;
				store_history_record(sensor_type,i,data);
				swgPrt("氢气报警%d\n",i);
			}
			if(all_sensor_params[i].voc_alarm_level&&detector_alarms[i].voc_alarm==0){
				data[0] = 3;
				data[1] = all_sensor_params[i].voc_alarm_level;
				detector_alarms[i].voc_alarm = 1;
				sensor_gas_signal=1;
				store_history_record(sensor_type,i,data);
				swgPrt("voc报警%d\n",i);
			}
			#endif
		}
	}
	//子板3个输入作为触发条件
	for(int i=1;i<=ziban_ID_num && i<=all_default_config.ziban_default_num;i++){
		if(ID_Onlinelist_ziban[i]==0){ // 子板未在线
			// swgPrt("ziban:%d\n",ziban_offline_log[i]);
			
			if(ziban_offline_log[i]==10){
                enable_sound_light();
				data[0] = 2;
				data[1] = 1;
				swgPrt("分区控制器离线%d\n",i);//没这一行会塞住
				store_history_record(fault_type, i, data);
				ziban_offline_log[i]++;
			}
			else if(ziban_offline_log[i]>201){
				ziban_offline_log[i]=101;
			}
			else{
				ziban_offline_log[i]++;
			}
			continue; // 离线不再处理后续
		} else {
			ziban_offline_log[i]=0;
			if(can_ziban_data[i].alive){
				can_ziban_data[i].alive--;
				ziban_alive_num++;
				}
			else{
				ID_Onlinelist_ziban[i]=0;
			}
			for(int j=0;j<3;j++){
				if(can_ziban_data[i].input[j]==1){
					set_trig(ziban_IN_base+i*3+j);
					sensor_fire_signal=1;
					ziban_warning_num=1;
					continue;
					}
					//clr_trig(ziban_IN_base+i*3+j);
			}
		}
	}
	if((can_err&0x01)&&(can1_err_signal==0)){
		swgPrt("can1总线错误\n");
		can1_err_signal=1;
		data[0]=2;
		data[1]=1;
		store_history_record(fault_type,0,data);
	}
	else if((can_err&0x02)&&(can2_err_signal==0)){
		swgPrt("can2总线错误\n");
		can2_err_signal=1;
		data[0]=2;
		data[1]=2;
		store_history_record(fault_type,0,data);
	}


	zhuban_status[0]=alive_num;
	zhuban_status[1]=ziban_alive_num;
	zhuban_status[2]=faults_num;
	zhuban_status[3]=warning_num;
	// swgPrt("warning_num=%d\n",warning_num);
	zhuban_status[4]=warning_highest;
}



//此部分一定要慎重，尽量不把程序放到1ms时间片内执行
void swg1msProc(void)
{	
	can1_dequeue();		//检测can1队列中是否有需要发送的can帧
	can1_dequeue();		//检测can1队列中是否有需要发送的can帧

	//暂时屏蔽，等上位机开始做的时候再发送，可能做一个启动报文之类的东西
	can2_dequeue();		//检测can2队列中是否有需要发送的can帧
//	can2_dequeue();		//检测can2队列中是否有需要发送的can帧
	
	readkey();			//主板8个输入信息

	usart2_idle_loop(20);
	ConfigModuleBlockDelay++;
	ConfigModuleNoBlockCnt++;
}


void swg10msProc(void)					
{
	// test_task();
	BIND_Cmd();		//绑定关系修改命令（原本是专门用来配置绑定的，但是后来加入了一些类shellcmd指令）
	if(flash_flag1>=50){
		flash_flag2=0;
		flash_flag1=0;
	}
	if(flash_flag1==10){
		Write_Config_To_Flash(&all_default_config, sizeof(Init_Config_t));
		swgPrt("Write_Config_To_Flash\n");
		flash_flag2=1;
	}
	if(flash_flag1>=1){
		flash_flag2=1;
		flash_flag1++;
	}
	process_server_cmd();	//处理服务器指令
	// //swgParseCmd();	//调试命令cmd
	// //swgDebugUnit();
	paral_Unit();
	
}

void swg50msProc(void)	//14us
{
	#if 0
	static INT32U bk1us = 0;
	static INT32U cnt = 0;

	swgRec(bk1us);
	#endif

	//extern_sensor_task();//放在100ms会卡死
	if(flash_flag2==0){
		json_dequeue();		//4G发送json串及命令
	}
	KEY_Check();              // 检测薄膜按键状态
	screen_touch_task();
	if(KEY_screen_dir)
	swgPrt("global_dir:%x local_dir:%x KEY_screen_dir:%x arrows_dir[0]:%x arrows_dir[1]:%x\n",global_dir,local_dir,KEY_screen_dir,arrows_dir[0],arrows_dir[1]);
	screen_task(global_dir,KEY_screen_dir);//global_dir是全局地址，local_dir是本地地址，KEY_screen_dir是按键方向
	update_global_signals();	

	update_relay_state();
	//更新总信号量

	#if 0
	if(++cnt>40)
	{
		cnt = 0;
		swgPrt1("50ms=%d\n",swgNow1us(bk1us));
	}
	#endif
	
	
}

// 新增200ms定时任务
void swg200msProc(void)
{
	screen_finger_task(arrows_dir[0],arrows_dir[1]);  //更新薄膜按键选择按键箭头显示
	process_key1_key3_longpress();
	
}



void swg100msProc(void)			//90us
{

#if 0
	static INT32U bk1us = 0;
	static INT32U cnt = 0;

	swgRec(bk1us);
#endif

	static uint8_t cnt_200ms = 0; // 计数器用于200ms任务
	cnt_200ms++;
	if(cnt_200ms >= 2)
	{
		cnt_200ms = 0;
		swg200msProc();
	}
	if((!KEY_GetFlag(KEY_SELF_CHECK))&&(!swgIsFlag(save_history_log_to_flash))) {
		dequeue_log();			//打印历史记录，首先判断是否在自检状态，如果在自检状态则不打印
	}
	
	self_check_task();
	//LAMP_TOG;
	Lamp_task();				//向灯和按键子板发送灯信息
	
	binding_task();			

    screen_DMA_send();  // 发送前按当前消音状态合并蜂鸣指令



	// 每两次调用swg100msProc时，调用一次200ms任务
}

void print_sensor1_data(void){
	int i=27;
	char buf[512];
	snprintf(buf, sizeof(buf),
		"all_sensor_params[%d].temp_alarm_level=%d\n"
		"all_sensor_params[%d].smoke_alarm_level=%d\n"
		"all_sensor_params[%d].co_alarm_level=%d\n"
		"all_sensor_params[%d].H2_alarm_level=%d\n"
		"all_sensor_params[%d].voc_alarm_level=%d\n"
		"all_sensor_params[%d].alive=%d\n"
		"all_sensor_params[%d].faults=%d\n"
		"all_sensor_params[%d].warning=%d\n"
		"detector_alarms[%d].temp_alarm=%d\n"
		"detector_alarms[%d].smoke_alarm=%d\n"
		"detector_alarms[%d].co_alarm=%d\n"
		"detector_alarms[%d].h2_alarm=%d\n"
		"zhuban_status[0]=%d\n"
		"zhuban_status[1]=%d\n"
		"zhuban_status[2]=%d\n"
		"zhuban_status[3]=%d\n"
		"zhuban_status[4]=%d\n"
		"zhuban_status[5]=%d\n"
		"zhuban_status[6]=%d\n"
		"zhuban_status[7]=%d\n",
		i, all_sensor_params[i].temp_alarm_level,
		i, all_sensor_params[i].smoke_alarm_level,
		i, all_sensor_params[i].co_alarm_level,
		i, all_sensor_params[i].H2_alarm_level,
		i, all_sensor_params[i].voc_alarm_level,
		i, all_sensor_params[i].alive,
		i, all_sensor_params[i].faults,
		i, all_sensor_params[i].warning,
		i, detector_alarms[i].temp_alarm,
		i, detector_alarms[i].smoke_alarm,
		i, detector_alarms[i].co_alarm,
		i, detector_alarms[i].h2_alarm,
		zhuban_status[0],
		zhuban_status[1],
		zhuban_status[2],
		zhuban_status[3],
		zhuban_status[4],
		zhuban_status[5],
		zhuban_status[6],
		zhuban_status[7]
	);
	swgPrt("%s", buf);
}

void swg1sProc(void)
{	
	// print_sensor1_data();
	// 系统时间递增
	swgSysTimeIncrement();
  swgCheckAndSaveHistory();//5min存一次
	BUZZER_task();		//蜂鸣器任务
	send_to_diwen_1s();
	get_auto_mode_signal();
	
}


void swg10sProc(void)
{    
    static uint16_t min5_count = 0;  // 5分钟计数器
    
    min5_count++;
    if(min5_count >= 30) {  // 10s * 30 = 300s = 5min
        min5_count = 0;
        swg5minProc();
    }
    
    update_Onlinelist();
	json_enqueue("AT+QLTS=2\r\n");//查询时间
	json_enqueue("AT+CSQ\r\n");//查询信号强度
//	swgPrt6("AT+QLTS=2\n");//查询时间
//	swgPrt6("AT+CSQ\n");//查询信号强度
//		
		
//	swgTimeQuery();//查询时间和信号强度
		
//	swgPrt6("AT+CSQ\n");//查询信号强度
	// for(int i=0;i<ziban_ID_num;i++){
	// 	if(ID_Onlinelist_ziban[i]){
	// 		swgPrt("%d\t",i);
	// 		}
	// 	}
	// ptb1('\n');
	// send_4G_task();
		
}

void swg5minProc(void)
{   
//	json_enqueue("+QIURC: \"recv\",0,4\n");
}







