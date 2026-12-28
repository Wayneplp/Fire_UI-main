#include "swgUnit1.h"

#if Unit1
//=============================================================================

#if 0
BOOLEAN swgPowerOnInit()
{
	return true;
}

BOOLEAN swgPowerOn(void)
{
	return true;
}


BOOLEAN swgPowerOff(void)
{
	return true;
}


void swgActUnit(void)
{}
#endif

swgUartX swgUart6,*pUart;	

BOOLEAN bytCmp(INT8U byt1[], INT8U byt2[], INT8U len)
{
	INT8U i = 0;

	for(i=0;i<len;i++)
	{
		if(byt1[i]!=byt2[i])
			return false;
	}

	return true;
}
//里边的回车很奇怪，是0x0d,0x0a

uint8_t cmp_data[6]={0x0d,0x0a,0x4f,0x4b,0x0d,0x0a};		//不知道什么回车
BOOLEAN swgChgIP(void)
{
	//static INT8U cnt = 0;
	swgBeginTask;		//开始普通阻塞任务

	ptn6("+++");
	swgUart6.rxLen = 0;		//发送完立刻改为从头开始接收
	swgDelayXms(2000);
	swgUart6.rxDat[swgUart6.rxLen]=0;//给字符串末位补0表示字符串结束
	#if 1
	if(!bytCmp(swgUart6.rxDat,"\r\nOK\r\n",6))
	{
		
		swgPrt("wrg 4g1\n");
		swgPrt("len=%d,=%s=\n",swgUart6.rxLen,swgUart6.rxDat);
		swgUart6.rxDat[swgUart6.rxLen]=0;
		//swgClrFlag(F_Task1);
		//swgBreakTask;
	}
	#endif

	ptn6("AT+SOCK=TCP,192.0.2.1,0\n");
	swgUart6.rxLen = 0;
	swgDelayXms(1000);
	swgUart6.rxDat[swgUart6.rxLen]=0;
	//swgPrt(swgUart6.rxDat); 
	swgPrt((char *)swgUart6.rxDat);	
	#if 1
	if(!bytCmp(swgUart6.rxDat,"AT+SOCK",5))
	{
		swgPrt("wrg 4g2\n");
		swgClrFlag(F_Task1);
		swgBreakTask;
	}
	#endif

	ptn6("AT+S\n");
	swgUart6.rxLen = 0;
	swgDelayXms(1000);
	swgUart6.rxDat[swgUart6.rxLen]=0;
	//swgPrt(swgUart6.rxDat); 
	swgPrt((char *)swgUart6.rxDat);	
	#if 1
	if(!bytCmp(swgUart6.rxDat,"AT+S",4))
	{
		swgPrt("wrg 4g3\n");
		swgClrFlag(F_Task1);
		swgBreakTask;
	}	
	#endif
	
	swgPtn("\n...4G已配置好！\n\n");

	swgClrFlag(F_Task1);
	
	swgEndTask;	
}


BOOLEAN Task1(void)
{
	swgBeginTask;

	swgDelayXms(100);
	swgPtn("Task1\n");

	swgClrFlag(F_Task1);
	
	swgEndTask;
}

BOOLEAN Task2(void)
{
	swgBeginTask;

	swgDelayXms(200);
	swgPtn("Task2\n");

	swgClrFlag(F_Task2);
	
	swgEndTask;
}

BOOLEAN Task3(void)
{
	swgBeginTask;

	swgDelayXms(300);
	swgPtn("Task3\n");

	swgClrFlag(F_Task3);
	
	swgEndTask;
}

#if 0
BOOLEAN Motor1Task(void)
{
	INT8U flag;
	
	swgBeginTask;

	swgPtn("begin init\n");
	//UartMotorInit(0x00);
	swgPtn("5160 Init ok\n");


	//swgPos5160(0x00,0xffff);
	swgPtn("send zero\n");
	while(1)
	{
		//Motor_Event_Finish(0x00);
		if(swgIsFlag(F_T5160Arr1))
		{
			swgDelayXms(50);
			break;
		}
		swgDelayXms(200);
		swgPtn("Judge\n");
		break;
	}

	swgPtn("zero ok\n");


	//swgPos5160(0x00,0xc800);
	while(1)
	{
		//Motor_Event_Finish(0x00);
		if(swgIsFlag(F_T5160Arr1))
		{
			swgDelayXms(50);
			break;
		}
		swgDelayXms(200);
		swgPtn("Judge2\n");
		break;
	}
	swgPtn("pos ok\n");


	swgClrFlag(F_Task1);
	
	swgEndTask;
}
#endif

#if 0
BOOLEAN testParalTask(void)
{
	swgBeginParalTask;
	Motor1Task();
	Motor2Task();
	swgEndParalTask;
}
#endif
/*
CMD指令功能说明：

1. CMD%d %d %d %d 格式指令:
   - cmd 0: 将当前 IO_relation 数组写入 flash
   - cmd 1: 修改 IO_relation[row][col] 的值为 value
   - cmd 2: 同 cmd 0，将当前 IO_relation 数组写入 flash
   - cmd 3: 打印 IO_relation[row][col] 的值和 OUT_threshold[col] 的值
   - cmd 4: 清空 IO_relation 数组（全部置0）
   - cmd 5: 清除历史记录
   - cmd 6: 重新输入指令
   - cmd 7: 切换错误显示开关
   - CMD8 0 0 0 切换日志显示开关
   - cmd 9: 系统复位
   - cmd 11: 查询指定触发器(row)对应的输出映射

2. HISTORY %d %d 格式指令:
   - source: 历史记录类型(0-故障,1-警告,2-控制,3-传感器,4-触发,5-输出)
   - index: 查看第几条记录

3. ID %d %d 格式指令:
   - cmd 0: 查询当前板卡ID
   - cmd 1: 设置板卡ID为指定值
*/

void BIND_Cmd(void)
{	

	static int cmd = 0;
	static int row = 0;
	static int col = 0;
	static int value = 0;
	static int source = 0;
	static int index = 0;
	static int id = 0;	//主板id	
	static int detector_num = 0;
	static char ip_temp[100]={0};
	static int port_temp=0;
	//原本cmd
	if(swgIsFlag(CMD_FLAG))
	{
		swgPrt("收到：%s\n",strIn);
		if(sscanf(strIn,"CMD%d %d %d %d",&cmd,&row,&col,&value)==4){//4个参数
			swgClrFlag(CMD_FLAG);
			swgPrt("修改IO_relation\n");
			switch(cmd)
			{
				case 0://写入flash
					WriteArrayToFlash(IO_relation, FLASH_START_ADDRESS); 
					break;
				case 1://修改IO_relation,修改IO_relation[row][col]的值
					IO_relation[row][col]=value; 
					break;
				case 2://和0一样，写入flash
					WriteArrayToFlash(IO_relation, FLASH_START_ADDRESS); 
					break;
				case 3://打印IO_relation[row][col]的值
					swgPrt("IO_relation[%d][%d]=%d\n",row,col,IO_relation[row][col]);
					swgPrt("OUT_threshold[%d]=%d\n",col,out_configs[col].threshold);
					break;
				case 4://清空IO_relation
					for(int i=0;i<max_trig;i++){
						for(int j=0;j<(2*l_max_num+1);j++){
							IO_relation[j][i]=0;
							}
						}
					WriteArrayToFlash(IO_relation, FLASH_START_ADDRESS);
					break;
				case 5://清除历史记录
					swgPrt("清除历史记录\n");
					swgClrFlag(CMD_FLAG);
					swgEraseHistoryFlash();
					swgInitLogHistory();
					break;
				case 6://匹配失败，重新输入
					swgSetFlag(CMD_FLAG);
					break;
				case 7://打开错误显示
				
					error_display = 1-error_display;
					if(error_display){
						swgPrt("错误显示打开\n");
					}
					else{
						swgPrt("错误显示关闭\n");
					}
					break;
				case 8://打开日志显示
					log_display = 1-log_display;
					if(log_display){
						swgPrt("日志显示打开\n");
					}
					else{
						swgPrt("日志显示关闭\n");
					}
					break;
				case 9:
//					if(log_display){
//						swgPrt("复位\n");
//						swgDelay1s(1);
//						swgPrt(".");
//						swgDelay1s(1);
//						swgPrt(".");
//						swgDelay1s(1);
//						swgPrt(".");
//						swgDelay1s(1);
//						swgPrt("\n");
//					}
//					iap_interface_reset_mcu();
					swgPrt("virtual_reset\n");
				
					KEY_SetFlag(KEY_RESET);
					break;
				case 11:
					if(log_display){
						swgPrt("查询%d号触发对应的输出\n",row);
					}
					for(int i=0;i<l_max_num;i++){
						swgPrt("%d ",trig_maps[row].l2_relay[i]);
					}
					break;
				case 12://设置探测器数量
					swgPrt("设置探测器数量\n");
					all_default_config.detector_default_num = value;
					swgPrt("all_default_config.detector_default_num=%d\n",all_default_config.detector_default_num);
					save_config();
					break;
				case 13://设置分区及控制器数量
					swgPrt("设置分区及控制器数量\n");
                    if (value < 0 || value > ziban_ID_num) break;
                    all_default_config.ziban_num_temp = value;
					all_default_config.ziban_default_num = value;
					swgPrt("all_default_config.ziban_default_num=%d\n",all_default_config.ziban_default_num);
					save_config();
					break;
				case 14: //配置初始化
        			Config_LoadDefault();    // 表示第一次运行、
					swgPrt("清除历史记录\n");
					screen_operation_flag=0x66;
					break;
				case 15: //自检
					KEY_SetFlag(KEY_SELF_CHECK);
					swgPrt("自检\n");
					break;
				case 16: //初始化flash
					Config_LoadDefault();    // 表示第一次运行
					break;
				case 17:
//					sensor_gas_signal=1-sensor_gas_signal;
				swgPrt("电脑测试气体报警\n");
				break;
				case 18:
//					sensor_fire_signal=1-sensor_fire_signal;
//				global_fire_signal=0;
				swgPrt("电脑测试火警输出\n");
					break;
				case 19://测试下载固件
          iap_interface_set_update_flage();//设置更新标志
					swgPrt("即将重启\n");
					iap_interface_reset_mcu();  // 复位MCU
				break;
				case 20:
					toggle_sound_light();
				if(get_sound_light_status())
				{swgPrt("ON\n");}
				else{
					swgPrt("OFF\n");}
				
				break;
				case 21:
					KEY_SetFlag(KEY_SELF_CHECK);
				swgPrt("上位机发送自检\n");
				break;
				
				default:
					swgPrt("未知命令\n");
					break;
			}
		}
		else if(sscanf(strIn,"HISTORY %d %d",&source,&index)==2){//查看历史记录
			swgPrt("查看历史记录\n");
			swgClrFlag(CMD_FLAG);
			history_unit record;
			
			// 添加调试信息
			swgPrt("当前记录数: source=%d, len=%d\n", source, 
				   source == 0 ? Log_history.faults_len :
				   source == 1 ? Log_history.warning_len :
				   source == 2 ? Log_history.control_len :
				   source == 3 ? Log_history.sensor_len :
				   source == 4 ? Log_history.trig_len :
				   Log_history.out_len);
			
			// 检查参数范围
			if(source >= 0 && source <= out_type && index >= 1) {
				// 重置到最新记录
				reset_history_view(source);
				
				// 移动到指定位置 (index从1开始，所以要减1)
				for(int i = 1; i < index; i++) {  // 修改：当index=1时不移动
					if(view_previous_record(source, &record) != 0) {
						swgPrt("记录不存在\n");
						return;
					}
				}
				
				// 获取并打印当前记录
				if(view_current_record(source, &record)==0) {
					print_history(&record);
				} else {
					swgPrt("记录不存在\n");
				}
			} else {
				swgPrt("参数错误\n");
			}
		}
		else if(sscanf(strIn,"ID %d %d",&cmd,&id)==2){
			switch(cmd){
				case 0:
					swgPrt("ID=%d\n",GetBoardId());
					break;
				case 1:
					all_default_config.boardId=id;
					save_config();
					break;
				default:
					swgPrt("命令错误\n");
					break;
			}
		}
		else if(sscanf(strIn,"CONFIG %d %d",&cmd,&detector_num)==2){
			swgPrt("all_default_config.detector_default_num=%d\n",all_default_config.detector_default_num);
			swgPrt("all_default_config.print_flag[0]=%d\n",all_default_config.print_flag[0]);
			swgPrt("all_default_config.print_flag[1]=%d\n",all_default_config.print_flag[1]);
			swgPrt("all_default_config.print_flag[2]=%d\n",all_default_config.print_flag[2]);
			swgPrt("all_default_config.print_flag[3]=%d\n",all_default_config.print_flag[3]);
			swgPrt("all_default_config.boardId=%d\n",all_default_config.boardId);
			swgPrt("all_default_config.password=%d\n",all_default_config.password);
			
		}
		else if(sscanf(strIn,"4G_RECONNECT%d",&cmd)==1){
			swgPrt("4G重连\n");
			swgSetFlag(_4G_RECONNECT_FLAG);
		}
		else if(sscanf(strIn,"SetIp:%d,%s",&port_temp,ip_temp)==2){
			swgPrt("port_temp=%d,ip_temp=%s",port_temp,ip_temp);
			
		}
		else if(sscanf(strIn,"SetInterval:%hhu,%hhu,%hhu,%hhu",
			&all_default_config.PC_upload_interval,&all_default_config.sensor_upload_interval,&all_default_config.controller_upload_interval,&all_default_config.update_upload_interval)==4){
				swgPrt("success:%hhu,%hhu,%hhu,%hhu\n",all_default_config.PC_upload_interval,all_default_config.sensor_upload_interval,all_default_config.controller_upload_interval,all_default_config.update_upload_interval);
				
			}
		else if(sscanf(strIn,"SetConfirm=%d",&value)==1){
			if(value==1){
				all_BL_default_config.data_communicate_port=port_temp;
				strncpy((char*)all_BL_default_config.data_communicate_addr, ip_temp, sizeof(ip_temp) - 1);
				swgPrt("all_BL_default_config.addr=%s port=%d\n",(char*)all_BL_default_config.data_communicate_addr,all_BL_default_config.data_communicate_port);
				Write_BL_Config_To_Flash(&all_BL_default_config, sizeof(all_BL_default_config));
        sprintf(connect_4G_cmd,"AT+QIOPEN=1,0,\"TCP\",\"%s\",%d,0,1\r\n",all_BL_default_config.data_communicate_addr,all_BL_default_config.data_communicate_port);

														swgSetFlag(_4G_RECONNECT_FLAG);
	
			}
		}
		else if(sscanf(strIn,"{\"CMD%d\":\"%d,%40[^\"]\"}",&cmd,&port_temp,ip_temp)==3){
			swgPrt("strIn:%s\n",strIn);
			swgPrt("cmd=%d, port=%d, ip=%s\n",cmd, port_temp,ip_temp);
			
		}
		
		
	}

	swgClrFlag(CMD_FLAG);//防止重复触发
}
void swgParseCmd(void)
{	

	static int cmd = 0;
	//原本cmd
	if(swgIsFlag(F_PCCmdOk))
	{
		swgClrFlag(F_PCCmdOk);
		swgPtn(strIn);
		sscanf(strIn,"CMD%d",&cmd);
		switch(cmd)
		{
			case 99:
				fStopAll = 1;
				break;
			case 1:
				swgSetFlag(F_Task1);
				break;
			case 2:
				swgSetFlag(F_Task2);
				break;
			case 3:
				swgSetFlag(F_Task3);
				break;
		}
	}
	//以0xFF结尾的cmd，用于设置绑定关系，先修改全局的IO_relation，然后等待一个level为0的cmd结束输入并写入系统，重启即可切换绑定关系
	static int level = 0;
	static int trig = 0;
	static int OUT = 0;
	static int threshold=0;
	if(swgIsFlag(BIND_CMD_OK))//仅仅用作调试，上位机采取这种方式不合适，上位机直接传输修改某个数组的值
	{
		swgClrFlag(BIND_CMD_OK);
		swgPtn(strIn);
		sscanf(strIn,"CMD%d %d %d %d",&level,&trig,&OUT,&threshold);
		
		switch(level)
		{
			case 0:
				//已经输入完成，开始写flash操作
				#if 1	//预设绑定关系写入flash
					swgPrt("写入flash\n");
					WriteArrayToFlash(IO_relation, FLASH_START_ADDRESS);
				#endif
				break;
			case 1:
				//网页操作，0~31号trig
				if(IO_relation[l1_base][trig]==OUT)
					break;
				for(int i=0;i<l_max_num-1;i++){//插入到第0个，最后的就删除
					IO_relation[l_max_num-1-i+l1_base][trig]=IO_relation[l_max_num-2-i+l1_base][trig];
					}
				IO_relation[l1_base][trig]=OUT;
				break;
			case 2:
				//2级控制
				if(IO_relation[l2_base][trig]==OUT)
					break;
				for(int i=0;i<l_max_num-1;i++){//插入到第0个，最后的就删除
					IO_relation[l_max_num-1-i+l2_base][trig]=IO_relation[l_max_num-2-i+l2_base][trig];
					}
				IO_relation[l2_base][trig]=OUT;
				break;
			case 3:
				IO_relation[2*l_max_num][OUT]=threshold;
				if(IO_relation[l3_base][trig]==OUT)
					break;
				//3级控制（需要考虑阈值设定）
				for(int i=0;i<l_max_num-1;i++){//插入到第0个，最后的就删除
					IO_relation[l_max_num-1-i+l3_base][trig]=IO_relation[l_max_num-2-i+l3_base][trig];
					}
				IO_relation[l3_base][trig]=OUT;
				swgPrt("threshold[2]=%d\n",out_configs[OUT].threshold);
				swgPrt("IO_relation=%d\n",IO_relation[2*l_max_num][OUT]);
				break;
			case 4:
				for(int i=0;i<max_trig;i++){
					for(int j=0;j<(2*l_max_num+1);j++){
						IO_relation[j][i]=0;
						}
					}
				WriteArrayToFlash(IO_relation, FLASH_START_ADDRESS);
				break;
		}
	}
}

BOOLEAN swgSendCanX(void)
{
	swgBeginTask;

	while(1)
	{
		can_Prt2("S2 %d %d %d %d %d\n",all_sensor_params[6].temp0,all_sensor_params[6].co_concentration,all_sensor_params[6].smoke,all_sensor_params[6].H2,all_sensor_params[6].VOC);
		can_Prt2("S1 %d %d %d %d %d\n",all_sensor_params[2].temp0,all_sensor_params[2].co_concentration,all_sensor_params[2].smoke,all_sensor_params[2].H2,all_sensor_params[2].VOC);

		swgDelayXms(10);
	}
	
	swgEndTask;
}


//传感器硬件及五种传感器探测状况
BOOLEAN sensor_data_upload(){
	static uint8_t i=0;
	swgBeginTask;
	while(1){
	for(i=1;i<Extern_ID_num+1;i++){//1-200号
		if(ID_Onlinelist[i]){
			sensor_data_send(i);
			}
		swgDelayXms(9);
		}
	}
	swgEndTask;
}

//刷新实时数据显示，包含启用状况和实际数值
BOOLEAN sensor_state_data_upload(){
	static uint8_t i=0;
	swgBeginTask;
	while(1){
	for(i=1;i<Extern_ID_num+1;i++){//1-200号
		if(ID_Onlinelist[i]){
			sensor_state_data_send(i);
			}
		swgDelayXms(9);
		}
	}
	swgEndTask;
}

uint8_t warning_uploaded_list[200]={0};//0表示原本没有预警，1表示原本有预警
//五种传感器数值上升或超标
BOOLEAN sensor_warning_data_upload(){
	static uint8_t i=0;
	swgBeginTask;
	while(1){
	for(i=1;i<Extern_ID_num+1;i++){//1-200号
		if(ID_Onlinelist[i]){
			sensor_warning_data_send(i);
			}
		swgDelayXms(9);
		}
	}
	swgEndTask;
}



//子板数据定时上传
BOOLEAN ziban_data_upload(){
	static uint8_t i=0;
	swgBeginTask;
	while(1){
	for(i=1;i<ziban_ID_num+1;i++){//1-40
            if (i <= all_default_config.ziban_default_num && ID_Onlinelist_ziban[i]) {
                sensor_2_send(i);
                ziban_repeat_active_alarms(i);
            }
		swgDelayXms(49);
		}
	}
	swgEndTask;
}

BOOLEAN zhuban_data_upload(){
	swgBeginTask;
	while(1){
		sensor_status_upload();
		swgDelayXms(1000);
		}
	swgEndTask;
}

//向子板发送继电器信息
//查询是否online，在线即发送信息
BOOLEAN ziban_OUT_task(){					//发送继电器控制信息
	static uint8_t i=0;		//0号开始
	swgBeginTask;
	while(1){
		while(i<ziban_ID_num){
			i+=1;
            if (i <= all_default_config.ziban_default_num && ID_Onlinelist_ziban[i]) {
                ziban_OUT(i, can_ziban_data[i].relay);
            }
				swgDelayXms(9);
		}
		i=0;
	}
	swgEndTask;
	return 1;
}

BOOLEAN fire_extinguisher_delay_start(){
	static uint32_t fire_delay_timer = 0;  // 火灾延时计时器（秒）
	// swgPrt("fire-delay_timer= %d\n",fire_delay_timer);
	swgBeginTask;
		// 延时计时处理
		while(1){
			if(get_fire_delay_started()){
				// 先检查延时时间是否为0
				if(all_default_config.fire_delay_default_num == 0 ||get_emergency_start_signal()){
					// 延时时间为0，立即激活继电器4和5
					set_fire_extinguisher_start();
					clear_fire_delay_started(); // 清除标志位
					swgPrt("火灾延时时间为0，立即激活继电器4和5\n");
				} 
				else {
					// 延时时间不为0，进行延时处理
					swgDelayXms(1000);  // 延时1秒
					// 在延时过程中检查标志位是否被关闭
					if(!get_fire_delay_started()){
						swgPrt("延时期间标志位被关闭，停止计时\n");
						fire_delay_timer = 0; // 重置计时器
					} else {
						// 只有在标志位仍然开启的情况下才增加计时器
						fire_delay_timer++; // 增加1秒计数
						swgPrt("延时计时: %d/%d秒\n", fire_delay_timer, all_default_config.fire_delay_default_num);
						// 延时时间到，激活继电器4和5
						// swgPrt("default_delay:%d\n",all_default_config.fire_delay_default_num);
//						if(fire_delay_timer >= all_default_config.fire_delay_default_num-1){//-1因为启动有个1s延时
						if(fire_delay_timer > 0){//【20260409新增】立刻启动
							set_fire_extinguisher_start();
							clear_fire_delay_started(); // 使用signal.c中定义的函数清除标志位
							swgPrt("火灾延时结束，激活继电器4和5\n");
							fire_delay_timer=0;
						}
					}
				}
			}
			else{
				swgDelayXms(9);
			}
		}
	swgEndTask;
}

//======================================
//以下query_sensor函数按需调用
//外接模块发送查询指令
BOOLEAN query_extern_sensor(){
	static uint8_t i=1;
	static uint8_t can_data[8]={0};
	swgBeginTask;
	while(1){
		while(i<Extern_ID_num){//i其实就是ID号，从1到200号
			if(ID_Onlinelist[i]){
				//=================================================================
				//==========================发送查询指令===========================
				can_data[0]=0xA7;
				can_data[1]=0x41;
				can_data[2]=0x0;
				// Query_Sensor(i,can_data);
				//===================================================================
				//查询传感器数值报文,返回三个字节数据：CO，温度，烟雾标志
				can_data[0]=0xab;
				can_data[1]=0x01;
				can_data[2]=0x0;
				Query_Sensor(i,can_data);
				//查询外接温度传感器数值
				can_data[0]=0xab;
				can_data[1]=0x02;
				can_data[2]=0x0;
				//Query_Sensor(i,can_data);
				//查询烟雾传感器数值
				can_data[0]=0xab;
				can_data[1]=0x03;
				can_data[2]=0x0;
				Query_Sensor(i,can_data);
				//查询传感??报警标志
				can_data[0]=0xa7;
				can_data[1]=0x21;
				can_data[2]=0x10;
				// Query_Sensor(i,can_data);
				//查询氢气传感器报警标志
				can_data[0]=0xa7;
				can_data[1]=0x21;
				can_data[2]=0x06;
				// Query_Sensor(i,can_data);
				
				//查询VOC传感器报警标志
				can_data[0]=0xa7;
				can_data[1]=0x21;
				can_data[2]=0x07;
				// Query_Sensor(i,can_data);
				//查询传感器高中低报警标志
				can_data[0]=0xa7;
				can_data[1]=0x21;
				can_data[2]=0x15;
				Query_Sensor(i,can_data);
				
				//查询传感器浓度值7
				can_data[0]=0xab;
				can_data[1]=0x11;
				can_data[2]=0x0;
				Query_Sensor(i,can_data);
				
				//查询故障状态
				can_data[0]=0xa7;
				can_data[1]=0x42;
				can_data[2]=0x0;
				// Query_Sensor(i,can_data);
				}
				i++;
				swgDelayXms(19);//这里要看一次要发多少帧出去，如果太多，就要把这里时间变大
			}
	i=1;
	}
	swgEndTask;

}

// 按键1、3需检测按下5s后立刻响应，松开开始重置
void process_key1_key3_longpress(void)
{
    // 状态定义
    typedef enum {
        KEY_IDLE = 0,//未按下
        KEY_PRESSED,//按下
        KEY_RESPONDED//按下5s后响应
    } key_longpress_state_t;

    static key_longpress_state_t key1_state = KEY_IDLE;
    static uint32_t key1_press_time = 0;

    static key_longpress_state_t key3_state = KEY_IDLE;
    static uint32_t key3_press_time = 0;

    // 你需要在这里判断key1是否按下
    // b14和c8分别是按键1和按键3，该位为0表示按下
    int key1_is_down = ((GPIOB->IDR & GPIO_Pin_14) == 0); // 按键1按下为0
    int key3_is_down = ((GPIOC->IDR & GPIO_Pin_8) == 0);  // 按键3按下为0

    // key1状态机
    switch(key1_state) {
        case KEY_IDLE:
            if(key1_is_down) {
                key1_state = KEY_PRESSED;
                key1_press_time = swgGetSysTime();
            }
            break;
        case KEY_PRESSED:
            if(!key1_is_down) {
                // 松开，重置
                key1_state = KEY_IDLE;
                key1_press_time = 0;
                // // 可在此处做松开重置相关操作
                // swgPrt("紧急启动按钮松开，重置\n");
            } else if(swgGetSysTime() - key1_press_time >= 3) { // 3s
                // 5s后立刻响应
                set_emergency_start_signal(); // 设置紧急启动信号量
                uint8_t data[2] = {2,2};
                store_history_record(control_type,0,data);
                key1_state = KEY_RESPONDED;
            }
            break;
        case KEY_RESPONDED:
            if(!key1_is_down) {
                // 松开，重置
                key1_state = KEY_IDLE;
                key1_press_time = 0;
                // // 可在此处做松开重置相关操作
                // swgPrt("紧急启动按钮松开，重置\n");
            }
            break;
    }

    // key3状态机
    switch(key3_state) {
        case KEY_IDLE:
            if(key3_is_down) {
                key3_state = KEY_PRESSED;
                key3_press_time = swgGetSysTime();
            }
            break;
        case KEY_PRESSED:
            if(!key3_is_down) {
                // 松开，重置
                key3_state = KEY_IDLE;
                key3_press_time = 0;
                // // 可在此处做松开重置相关操作
                // swgPrt("主机上紧急启动按钮松开，重置\n");
            } else if(swgGetSysTime() - key3_press_time >= 3) { // 5s  【20260409新增】不再延时
                // 5s后立刻响应
                set_emergency_start_signal(); // 设置紧急启动信号量
                // swgPrt("主机上紧急启动按钮长按5s响应\n");
                uint8_t data[2] = {2,4};
                store_history_record(control_type,0,data);
                key3_state = KEY_RESPONDED;
            }
            break;
        case KEY_RESPONDED:
            if(!key3_is_down) {
                // 松开，重置
                key3_state = KEY_IDLE;
                key3_press_time = 0;
                // // 可在此处做松开重置相关操作
                // swgPrt("主机上紧急启动按钮松开，重置\n");
            }
            break;
    }
}

void binding_task(void){
	
	//1.探测器和子板主动上传报警信息，中断中存储到对应位置

	//2.将探测器和子板上传的信息处理为trig信息进行set/reset trig
	update_Onlinelist();
	if(!get_reset_system_signal()){
		warning_message_task();	//处理外接传感器报警信息以及子板输入作为trig
	}
	else{
	}
	//readkey();			//将主板8个输入信息作为触发及火警条件

	//3.set/reset trig同时会更新OUT中的触发数量，根据触发数量判断并更新Is_opened
	OUT_judge();		//根据阈值判断OUT是否需要更新开启状态

	//4.根据opened对不同输出作执行操作
	OUT_execute();		//根据OUT执行状态更新实际执行对应的变量

	//以下保证lay_state就是更新主板输出情况
}

//通过can2向web发送的信息都在这里
BOOLEAN paral_Unit(void)
{
	swgBeginParalTask;
	//can1
	swgParalTask(query_extern_sensor());//传感器数值定时查询
	swgParalTask(ziban_OUT_task());//向子板发送继电器信息
	//can2
	swgParalTask(sensor_data_upload());//传感器数值定时上传
	swgParalTask(sensor_state_data_upload());//刷新实时数据显示，包含启用状况和实际数值
	swgParalTask(sensor_warning_data_upload());//五种传感器数值上升或超标

	swgParalTask(ziban_data_upload());	//子板数据定时上传
	swgParalTask(zhuban_data_upload());	//主板数据，以及所有子板探测器状态上传
	//4G重连
	swgParalTask(module_4G_reconnect());//4G模块重连

	//"CMD2":[10,10,10]即可修改三种上传时间间隔
	if(!swgIsFlag(_4G_RECONNECT_FLAG)){
		swgParalTask(send_4G_task_PC());//4G模块发送任务_PC
		swgParalTask(send_4G_task_PC_emergency());//4G模块发送任务_PC
		swgParalTask(send_4G_task_ziban());//4G模块发送任务_子板
		swgParalTask(send_4G_task_ziban_emergency());//4G模块发送任务_子板
		swgParalTask(send_4G_task_sensor());//4G模块发送任务_传感器
		swgParalTask(send_4G_task_sensor_emergency());//4G模块发送任务_传感器
		swgParalTask(send_4G_task_update());//4G模块发送任务_更新
	}
	swgParalTask(fire_extinguisher_delay_start());//灭火器延时启动


	swgEndParalTask;
}





//测试的各个流程都可以放到这个地方了，可以并行执行
BOOLEAN swgDebugUnit(void)
{
	#if 0
	swgBeginParalTask;

	//流程1，例如电机1整个流程
	if(swgIsFlag(F_Task1))
	{
		swgParalTask(swgChgIP());
	}

	swgParalTask(swgSendCanX());

	#if 0
	//流程2，例如电机2整个流程
	if(swgIsFlag(F_Task2))
	{
		swgParalTask(Task2());
	}

	//流程3，例如电机3整个流程
	if(swgIsFlag(F_Task3))
	{
		swgParalTask(Task3());
	}	
	#endif
	

	if(fStopAll)
	{
		fStopAll=0;
		swgPtn("全部流程已停止\n");
	}

	swgEndParalTask;
	#endif
	return 1;
}


//=============================================================================
#endif



