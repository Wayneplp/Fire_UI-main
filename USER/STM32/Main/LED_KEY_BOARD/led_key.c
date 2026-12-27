#include "led_key.h"
//======task========
//task1:软串口切换为发，输出灯的信息，转换模式为收，等待100ms
//用于灯信息的输出
/*
 * Lamp_message位定义:
 * 0x01   - 故障
 * 0x02   - 火警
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

// LED控制位掩码数组
static const uint16_t LED_Masks[] = {
    0x01,   // 故障
    0x02,   // 报警
    0x04,   // 自检
    0x08,   // 系统故障
    0x10,   // 声光启动
    0x20,   // 声光故障
    0x40,   // 消音指示
    0x80,   // 主电工作
    0x100,  // 备电工作
    0x200,  // 电源故障
    0x400   // 火警
};

uint16_t Lamp_message=0x0080;//灯信息输出

// 按键标志位存储
uint32_t Key_flags = 0;

void LED_On(LED_Type led)
{
    if(led < sizeof(LED_Masks)/sizeof(LED_Masks[0])) {
        Lamp_message |= LED_Masks[led];
    }
}

void LED_Off(LED_Type led)
{
    if(led < sizeof(LED_Masks)/sizeof(LED_Masks[0])) {
        Lamp_message &= ~LED_Masks[led];
    }
}
uint8_t LED_IsOn(LED_Type led)
{
    if(led < sizeof(LED_Masks)/sizeof(LED_Masks[0])) {
        return (Lamp_message & LED_Masks[led]) ? 1 : 0;
    }
    return 0;
}

void LED_Tog(LED_Type led)
{
    if(led < sizeof(LED_Masks)/sizeof(LED_Masks[0])) {
        Lamp_message ^= LED_Masks[led];
    }
}
void LED_task_send(uint16_t message)
{
    if(message==0xFFFF||message==0x0000){
        Lamp_message=message;
    }
    static uint8_t c1;
    static uint8_t c2;
    c1=Lamp_message>>8;
    c2=Lamp_message;
//    swgInitPrtIO_OUT();
    Prt2bx(c1, c2);
//    swgInitPrtIO_IN();
}       

// 设置按键标志位
void KEY_SetFlag(KEY_Type key)
{
    Key_flags |= (1 << key);
}

// 清除按键标志位
void KEY_ClearFlag(KEY_Type key)
{
    Key_flags &= ~(1 << key);
}

// 获取按键标志位状态
uint8_t KEY_GetFlag(KEY_Type key)
{
    return (Key_flags & (1 << key)) ? 1 : 0;
}

uint8_t self_check_delay_offline_detect=0;

#if 0
void self_check_task(void){
    swgPrt("self_check_task\n");
    LED_On(LED_SELF_CHECK);    //切换自检灯
    LED_task_send(1);        //发送灯信息
    swgPrt5("\n============================\n");
    swgDelay1ms(100);
    print_current_time();       //打印时间
    swgPrt5("----------------------------\n");
    swgDelay1ms(100);
    swgPrt5("设备自检开启\n");
    swgDelay1ms(100);
	swgPrt5("仓内主机ID：%d\n",GetBoardId());
    swgDelay1ms(100);
	ptn5("1、检测在线模块\n");
    swgDelay1ms(100);
	// int time=2;//倒计时2s
	// while(time--){
	// 	update_Onlinelist();
	// 	swgDelay1s(1);
	// 	LAMP_TOG;
	// 	}
	swgPrt5("在线模块ID: \n探测器: ");
	for(int i=0;i<Extern_ID_num;i++){
		if(ID_Onlinelist[i]){
			swgPrt5(" %d号",i);
            swgDelay1ms(10);
			}
		}
	swgPrt5("\n分区控制器: ");
	for(int i=0;i<ziban_ID_num;i++){
		if(ID_Onlinelist_ziban[i]){
			swgPrt5(" %d号",i);
            swgDelay1ms(10);
			}
		}
        ptn5("\n");
        swgPrt5("----------------------------\n");
        ptn5("2、探测器及分区控制器状态\n");
        swgPrt5("探测器在线数量：%d\n",zhuban_status[0]);
        swgPrt5("分区控制器在线数量：%d\n",zhuban_status[1]);
        swgPrt5("探测器故障数量：%d\n",zhuban_status[2]);
        swgPrt5("报警数量：%d\n",zhuban_status[3]);
        swgPrt5("报警最高等级：%d\n",zhuban_status[4]);
        swgPrt5("----------------------------\n");
        swgPrt5("3、仓内主机继电器开启状况：\n");
        for(int i=0;i<8;i++){
            swgPrt5("%d号继电器：",i+1);
            if(zhuban_status[5] & (1<<i)) {swgPrt5("开启\n");}  else {swgPrt5("关闭\n");}
        }
        swgPrt5("----------------------------\n");
        swgPrt5("4、仓内主机检测火警状况：\n");
        for(int i=0;i<8;i++){
            swgPrt5("%d号火警检测：",i+1);
            if(zhuban_status[6] & (1<<i)) {swgPrt5("异常\n");}  else {swgPrt5("正常\n");}
            }
        swgPrt5("----------------------------\n");
        swgPrt5("5、仓内主机继电器模式：");
        if(zhuban_status[7]) {swgPrt5("自动\n");}  else {swgPrt5("手动\n");}    
        swgPrt5("-------------------------------\n");
    swgPrt5("自检结束\n");
    swgPrt5("==========================\n\n\n");
    swgDelay1ms(100);
    LED_Off(LED_SELF_CHECK);
    LED_task_send(0x0);
    self_check_delay_offline_detect=50;

    
    KEY_ClearFlag(KEY_SELF_CHECK);
}
#else

static void DMA_print_unit(const char *text)
{
    UART5_PrintText(text, 0);
}

// 自检按原分隔线宽度分行。每个 GBK 汉字占两列，编号和“号”一起换行。
#define PRINT_ID_COLUMNS 28
static char print_buffer[64];

static void print_append_id(unsigned id)
{
    char item[12];
    int n = snprintf(item, sizeof(item), " %u号", id);
    size_t used = strlen(print_buffer);

    if (n <= 0 || n >= (int)sizeof(item)) return;
    if (used + n > PRINT_ID_COLUMNS) {
        print_buffer[used] = '\n';
        print_buffer[used + 1] = 0;
        DMA_print_unit(print_buffer);
        used = 0;
    }
    memcpy(print_buffer + used, item, n + 1);
}

BOOLEAN self_check_task(void){
	static int Ex_i=0;
	swgBeginTask;
	
	while(1){
        if(KEY_GetFlag(KEY_SELF_CHECK)){
						swgPrt("用户自检begin\n");
//            LED_On(LED_SELF_CHECK);    //切换自检灯
//            swgPrt("66666\n");
//            LED_On(LED_SOUND_LIGHT_FAULT);    //手动灯亮
            set_manual_mode_signal();
//            swgPrt("66666\n");
			set_manual_mode_signal();//手动模式
					
            LED_task_send(1);        //发送灯信息
//            swgPrt("xxxx1%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            //==================================================================
            swgDelayXms(200);//直接取100可能会出现时间不准导致200ms才进来
//						swgPrt("time1:%d\n",swg1ms);
            UART5_PrintText("\n=========自检开始===========\n", 1);
            print_current_time();
//						swgPrt("time2:%d\n",swg1ms);
            DMA_print_unit("----------------------------\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
//						swgPrt("time3:%d\n",swg1ms);
            DMA_print_unit("1、检测在线模块\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("在线模块ID: \n");
            Ex_i = 0;
            strcpy(print_buffer, "探测器: ");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
//						swgPrt("time4:%d\n",swg1ms);
//            for(;Ex_i<5;Ex_i++){
//            swgPrt("xxxx2%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            for(;Ex_i<Extern_ID_num;Ex_i++){
                if(ID_Onlinelist[Ex_i]){
                    print_append_id(Ex_i);
                }
								if(Ex_i%2==0){
//									swgPrt("time_end:%d\n",swg1ms);
									swgDelayXms(50);
//								swgPrt("time_begin:%d\n",swg1ms);
								}
            }
						Ex_i=0;
//					swgPrt("time5:%d\n",swg1ms);
            DMA_print_unit(print_buffer);
						
//            swgPrt("xxxx3%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("\n");
            strcpy(print_buffer, "分区控制器: ");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
//					swgPrt("time6:%d\n",swg1ms);
            for(;Ex_i<ziban_ID_num;Ex_i++){
                if(can_ziban_data[Ex_i].alive){
                    print_append_id(Ex_i);
                }
								if(Ex_i%5==0){
									swgDelayXms(88);
								}
            }
						Ex_i=0;
//					swgPrt("time7:%d\n",swg1ms);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("----------------------------\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("2、探测器及分区控制器状态\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "探测器设定数量：%d\n",all_default_config.detector_default_num);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "分区控制器设定数量：%d\n",all_default_config.ziban_default_num);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "灭火器延时设定：%d\n",all_default_config.fire_delay_default_num);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("----------------------------\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("----------------------------\n");
            snprintf(print_buffer, sizeof(print_buffer), "探测器在线数量：%d\n",zhuban_status[0]);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "分区控制器在线数量：%d\n",zhuban_status[1]);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "探测器故障数量：%d\n",zhuban_status[2]);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "报警数量：%d\n",zhuban_status[3]);
            DMA_print_unit(print_buffer);
//            swgPrt("xxxx4%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            snprintf(print_buffer, sizeof(print_buffer), "报警最高等级：%d\n",zhuban_status[4]);
            DMA_print_unit(print_buffer);
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("----------------------------\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("3、仓内主机继电器开启状况：\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("----------------------------\n");
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            DMA_print_unit("=========设备自检结束===========\n");
//            swgPrt("xxxx5%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            LED_Off(LED_SELF_CHECK);
//            swgPrt("xxxx6%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            LED_task_send(0x0);
						set_manual_mode_signal();//手动模式
//            swgPrt("xxxx7%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
            swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
            uint8_t data[2]={0,0};
            data[0]=1;
            data[1]=1;
//					swgPrt("time8:%d\n",swg1ms);
            store_history_record(control_type,0,data);
//						swgPrt("time9:%d\n",swg1ms);
//            swgPrt("xxxx%d\n",LED_IsOn(LED_SOUND_LIGHT_FAULT));
						swgPrt("用户自检end\n");
            KEY_ClearFlag(KEY_SELF_CHECK);
        }
        swgDelayXms(88);//直接取100可能会出现时间不准导致200ms才进来
	}
	
	swgEndTask;
}
#endif

// 名称     page
// 总图9000 00
// 信息查询9100 01
// 火灾警报记录9110 10 
// 气体警报记录9120 11
// 联动记录9130 12
// 故障记录9140 13
// 传感器数据9150 14
// 系统设置9200 02 
// 密码设置9210 20
// 打印设置9220 21
// 探测器设置9230 22
// 分区控制器设置9240 23
// 灭火器延时设置9250 24
// 系统自检9300 03
// 声光控制9400 04
// 系统信息9500 05
// 系统复位9600 06
// 系统初始化9610 60
// 系统复位9620 61
// 按键检测函数
uint8_t screen_current_page_temp = 0;//用于存储当前在哪一页，便于薄膜按键控制

uint8_t KEY_screen_dir=0;

void KEY_Check(void)
{
	// swgPrt("screen_current_page_temp: %x\n",screen_current_page_temp);
    uint8_t data[HISTORY_DATA_LEN]={0,0};


    // 检查复位键
    if(KEY_GetFlag(KEY_RESET)) {
        if(log_display) {
            // print_current_time();
            swgPrt("用户点击：复位\n");
        }
        data[0]=1;
        data[1]=3;
        store_history_record(control_type,0,data);
        swgDelay1s(1);
        while(dequeue_log()){
        swgDelay1s(1);};//清空需要打印的记录
				while(json_dequeue()){
					swgDelay1s(1);
				}
				while(can2_dequeue()){
					swgDelay1ms(20);
				}
        reset_save_history();
				all_default_config.timestamp=swgGetSysTime();
				Write_Config_To_Flash(&all_default_config, sizeof(Init_Config_t));

				swgPrt("times: %d",all_default_config.timestamp);
				save_config();
        
        // swgCheckAndSaveHistory();//先保存记录再重启
        LED_task_send(0xFFFF);
        swgDelay1s(2);
        screen_reset_task();
        iap_interface_reset_mcu();
        KEY_ClearFlag(KEY_RESET);
    }

    // 检查消音键
    if(KEY_GetFlag(KEY_MUTE)) {
        if(log_display) {
            swgPrt("用户点击：消音\n");
            // print_current_time();
        }
        data[0]=1;
        data[1]=2;
        store_history_record(control_type,0,data);
        toggle_sound_light();//切换声光报警器状态
        KEY_ClearFlag(KEY_MUTE);
    }

    // 检查自检键
    if(KEY_GetFlag(KEY_SELF_CHECK)) {
        self_check_task();
        // 这里可以调用 self_check_key() 函数
    }
    else{
        LED_Off(LED_SELF_CHECK);//因为软串口总是把这个弄亮
    }

    // 检查上键
    if(KEY_GetFlag(KEY_UP)) {
        KEY_screen_dir=1;
            swgPrt("上\n");
        // if(log_display) {
        //     swgPrt("上\n");
        // }
        
        // // 根据当前页面执行上翻页操作
        // switch(screen_current_page_temp) {
        //     case 0xFF:  // 主界面
        //         break;
        //     case 0x01:  // 信息查询
        //         break;
        //     case 0x02:  // 系统设置
        //         break;
        //     case 0x21:  // 打印设置
        //         break;
        //     case 0x05:  // 系统信息
        //         break;
        //     case 0x06:  // 系统复位
        //         break;
        //     case 0x60:  // 设备初始化
        //         break;
        //     case 0x61:  // 设备复位
        //         break;
        //     //========================以上为上下键操作========================

        //     case 16:  // 火灾警报记录
        //         screen_operation_flag = 0x18;  // 火灾警报上翻页
        //         break;
        //     case 17:  // 气体警报记录
        //         screen_operation_flag = 0x28;  // 气体警报上翻页
        //         break;
        //     case 18:  // 联动记录
        //         screen_operation_flag = 0x38;  // 联动上翻页
        //         break;
        //     case 19:  // 故障记录
        //         screen_operation_flag = 0x48;  // 故障上翻页
        //         break;
        //     case 20:  // 传感器数据
        //         screen_operation_flag = 0x58;  // 传感器数据上翻页
        //         break;
        //     case 0x15:  // 分区设置
        //         screen_operation_flag = 0x78;  // 分区设置上翻页
        //         break;
        //     case 0x22:
        //         all_default_config.detector_num_temp++;
        //         swgPrt("探测器数量增加\n");
        //         break;
        //     case 0x23:
        //         all_default_config.ziban_num_temp++;
        //         swgPrt("分区及控制器数量增加\n");
        //         break;
        //     case 0x24:
        //         all_default_config.fire_delay_temp++;
        //         swgPrt("灭火器延时增加\n");
        //         break;
        //     default:
        //         break;
        // }
        
        // // 处理上翻页操作
        // screen_touch_task();
        
        KEY_ClearFlag(KEY_UP);
    }

    // 检查下键
    if(KEY_GetFlag(KEY_DOWN)) {
        KEY_screen_dir=2;
            swgPrt("下\n");
        // if(log_display) {
        //     swgPrt("下\n");
        // }
        
        // // 根据当前页面执行下翻页操作
        // switch(screen_current_page_temp) {
        //     case 16:  // 火灾警报记录
        //         screen_operation_flag = 0x19;  // 火灾警报下翻页
        //         break;
        //     case 17:  // 气体警报记录
        //         screen_operation_flag = 0x29;  // 气体警报下翻页
        //         break;
        //     case 18:  // 联动记录
        //         screen_operation_flag = 0x39;  // 联动下翻页
        //         break;
        //     case 19:  // 故障记录
        //         screen_operation_flag = 0x49;  // 故障下翻页
        //         break;
        //     case 20:  // 传感器数据
        //         screen_operation_flag = 0x59;  // 传感器数据下翻页
        //         break;
        //     case 0x15:  // 分区设置
        //         screen_operation_flag = 0x79;  // 分区设置下翻页
        //         break;
        //     case 0x22:
        //         all_default_config.detector_num_temp--;
        //         swgPrt("探测器数量减少\n");
        //         break;
        //     case 0x23:
        //         all_default_config.ziban_num_temp--;
        //         swgPrt("分区及控制器数量减少\n");
        //         break;
        //     case 0x24:
        //         all_default_config.fire_delay_temp--;
        //         swgPrt("灭火器延时减少\n");
        //         break;
        //     default:
        //         break;
        // }
        
        // // 处理下翻页操作
        // screen_touch_task();
        
        KEY_ClearFlag(KEY_DOWN);
    } 
    
    // 检查确认键
    if(KEY_GetFlag(KEY_CONFIRM)) {
        KEY_screen_dir=3;
            swgPrt("用户点击：确定\n");
        // if(log_display) {
        //     swgPrt("用户点击：确定\n");
        //     print_current_time();
        // }
        // // 根据当前页面执行确认操作
        // switch(screen_current_page_temp) {
        //     case 0x22:  // 探测器设置页面
        //         all_default_config.detector_default_num = all_default_config.detector_num_temp;
        //         screen_operation_flag = 0x68;  // 保存配置
        //         if(log_display) {
        //             swgPrt("探测器数量已设置为: %d\n", all_default_config.detector_default_num);
        //         }
        //         break;
        //     case 0x23:
        //         all_default_config.ziban_default_num = all_default_config.ziban_num_temp;
        //         screen_operation_flag = 0x68;  // 保存配置
        //         if(log_display) {
        //             swgPrt("分区及控制器数量已设置为: %d\n", all_default_config.ziban_default_num);
        //         }
        //         break;
        //     case 0x24:
        //         all_default_config.fire_delay_default_num = all_default_config.fire_delay_temp;
        //         screen_operation_flag = 0x68;  // 保存配置
        //         if(log_display) {
        //             swgPrt("灭火器延时已设置为: %d\n", all_default_config.fire_delay_default_num);
        //         }
        //         break;
        //     case 0x60:  // 设备初始化页面
        //         screen_operation_flag = 0x66;  // 设备初始化
        //         if(log_display) {
        //             swgPrt("执行设备初始化\n");
        //         }
        //         break;
        //     case 0x61:  // 设备复位页面
        //         screen_operation_flag = 0x67;  // 系统复位
        //         if(log_display) {
        //             swgPrt("执行系统复位\n");
        //         }
        //         break;
        //     default:
        //         break;
        // }
        
        KEY_ClearFlag(KEY_CONFIRM);
    }
}

