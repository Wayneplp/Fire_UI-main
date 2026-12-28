#include "relay.h"
//消防项目 14个输出 2B  4个继电器，10个输出IO

/*
继电器							位
J1: 	4		PH0			BIT10
J2: 	3		PC15		BIT11
J3: 	2		PC14		BIT12
J4: 	1		PC13		BIT13		//移除

IO		RLY		footpin
J8:		10		PC0			BIT9
J9:		9		PC1			BIT8
J10:	8		PA4			BIT7
J11:	7		PA5			BIT6
J12:	6		PA6			BIT5
J14:	5		PA7			BIT4
J15:	4		PC4			BIT3
J17:	3		PC5			BIT2
J18:	2		PB0			BIT1
J19:	1		PB1			BIT0
*/

// 按键状态定义
#define KEY_STATE_IDLE    0
#define KEY_STATE_DETECT  1
#define KEY_STATE_COUNT   2
#define KEY_STATE_RELEASE 3

// 按键防抖时间（单位：ms）
#define KEY_DEBOUNCE_TIME 20

// 按键状态变量
static uint8_t key_state = KEY_STATE_IDLE;
static uint32_t key_count = 0;
static uint32_t key_value = 0;
// static uint32_t key_last_value = 0;

// 按键映射函数
static uint32_t map_key_input(void) {
    uint32_t input_status = 0;
    
    //读取8个输入引脚状态到input_status
    input_status |= (!((GPIOB->IDR)&GPIO_Pin_14)) << 0;  //key1 
    input_status |= (!((GPIOB->IDR)&GPIO_Pin_15)) << 1;  //key2
    input_status |= (!((GPIOC->IDR)&GPIO_Pin_8)) << 2;   //key3
    input_status |= (!((GPIOC->IDR)&GPIO_Pin_9)) << 3;   //key4
    input_status |= (!((GPIOA->IDR)&GPIO_Pin_8)) << 4;   //key5
    input_status |= (!((GPIOA->IDR)&GPIO_Pin_15)) << 5;  //key6
    input_status |= (!((GPIOC->IDR)&GPIO_Pin_10)) << 6;  //key7
    // input_status |= (!((GPIOC->IDR)&GPIO_Pin_11)) << 7;  //key8  手报要求自锁
    
    // // 添加微动开关状态到BIT8
    // if(adc_weidong_on()) {
    //     input_status |= (1 << 8);
    // }
    return input_status;
}

// 急停按下独立消抖，不能等到其他按键全部释放才处理。
#define STOP_KEYS (BIT1 | BIT3)
#define START_KEYS (BIT0 | BIT2)
static uint8_t inhibit_start;
static uint8_t released_start_keys;

// 长按任务每 200 ms 执行，保留中间 1 ms 采样发现的松开或急停。
uint8_t emergency_start_keys(uint8_t *released)
{
    uint32_t keys = map_key_input();
    *released = released_start_keys;
    released_start_keys = 0;
    if (get_reset_system_signal() || (keys & STOP_KEYS)) inhibit_start = 1;
    if (inhibit_start) return 0;
    return keys & START_KEYS;
}

// 按键检测函数
void check_key_state(void) {
    uint32_t current_value = map_key_input();
    static uint8_t stop_ticks[2];
    uint32_t stop_events = 0;
    static uint8_t release_ticks;
    released_start_keys |= START_KEYS & ~current_value;
    if (current_value & STOP_KEYS) inhibit_start = 1;
    if (inhibit_start) {
        released_start_keys = START_KEYS;
        if (current_value & (START_KEYS | STOP_KEYS)) release_ticks = 0;
        else if (++release_ticks >= KEY_DEBOUNCE_TIME) {
            inhibit_start = 0;
            release_ticks = 0;
        }
    }
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t bit = i == 0 ? BIT1 : BIT3;
        if (!(current_value & bit)) stop_ticks[i] = 0;
        else if (stop_ticks[i] < KEY_DEBOUNCE_TIME && ++stop_ticks[i] == KEY_DEBOUNCE_TIME)
            stop_events |= bit;
    }
    switch(key_state) {
        case KEY_STATE_IDLE:
            if(current_value != 0) {  // 有按键按下
                key_count = 0;
                key_state = KEY_STATE_DETECT;
            }
            break;
            
        case KEY_STATE_DETECT:
            if(++key_count >= KEY_DEBOUNCE_TIME) {
                if(current_value != 0) {  // 确认按键按下
                    key_value = current_value;
                    key_state = KEY_STATE_COUNT;
                } else {
                    key_state = KEY_STATE_IDLE;
                }
                key_count = 0;
            }
            break;
            
        case KEY_STATE_COUNT:
            if(current_value == 0) {  // 按键释放
                key_count = 0;
                key_state = KEY_STATE_RELEASE;
            }
            break;
            
        case KEY_STATE_RELEASE:
            if(++key_count >= KEY_DEBOUNCE_TIME) {
                if(current_value == 0) {  // 确认按键释放
                    key_signal = key_value & ~STOP_KEYS;  // 急停已在按下时处理
					swgPrt("key_signal=%d\n",key_signal);
                }
                key_state = KEY_STATE_IDLE;
                key_count = 0;
            }
            break;
    }
    key_signal |= stop_events;
}

/*8个输入 

端子		按键号			引脚			位号
J29 	1			PB14		BIT0
J30		2			PB15		BIT1
J31		3			PC8			BIT2
J32		4			PC9			BIT3
J33		5			PA8			BIT4
J34		6			PA15		BIT5	
J35		7			PC10		BIT6
J36		8			PC11		BIT7
*/

void readkey(void) {
    // 检测按键状态
    check_key_state(); 
	uint8_t data[2]={0};
    // 处理按键信号
    if(key_signal != 0) { // 如果有按键信号
        // 处理普通按键（低8位）
        // 处理微动开关（BIT8）- 手动报警按钮
		for(int i=0;i<7;i++){
			if(key_signal&(1<<i)){
				zhuban_key_status[i]++;
			}
		}
        if(key_signal & (1<<8)) { // 如果是微动开关按下
            // set_trig(40); // 设置触发器40（手动报警触发）
			swgPrt("微动开关按下\n");
			//检测到电源故障
			// set_manual_alarm_signal();
			// data[0]=2;
			// data[1]=1;
			// store_history_record(control_type,0,data);
        }
        
        // 按键1 - 紧急启动按钮
        if(key_signal & (1<<0)) { // 如果按键1按下
			//要延时响应5s
            // set_emergency_start_signal(); // 设置紧急启动信号量
			// swgPrt("紧急启动按钮按下\n");
			// data[0]=2;
			// data[1]=2;
			// store_history_record(control_type,0,data);
        }
        
        // 按键2 - 紧急停止按钮
        if(key_signal & (1<<1)) { // 如果按键2按下
            set_emergency_stop_signal(); // 设置紧急停止信号量
			swgPrt("紧急停止按钮按下\n");
			data[0]=2;
			data[1]=3;
			store_history_record(control_type,0,data);
        }
        
        // 按键3 - 主机上紧急启动按钮
        if(key_signal & (1<<2)) { // 如果按键3按下
			//要延时响应5s
            // set_emergency_start_signal(); // 设置紧急启动信号量
			// swgPrt("主机上紧急启动按钮按下\n");
			// data[0]=2;
			// data[1]=4;
			// store_history_record(control_type,0,data);
        }
        
        // 按键4 - 主机上紧急停止按钮
        if(key_signal & (1<<3)) { // 如果按键4按下
			set_emergency_stop_signal(); // 设置紧急停止信号量
			swgPrt("主机上紧急停止按钮按下\n");
			data[0]=2;
			data[1]=5;
			store_history_record(control_type,0,data);
        }
        
        // 按键5 - 手动自动切换
        if(key_signal & (1<<4)) { // 如果按键5按下
            toggle_auto_mode_signal(); // 切换自动/手动模式	
			if(get_auto_mode_signal()){
				swgPrt("自动模式，auto_mode_signal=%d\n",get_auto_mode_signal());
				LED_Off(LED_SOUND_LIGHT_FAULT);
				// clear_emergency_start_stop_signal();
				swgPrt("自动模式，auto_mode_signal=%d\n",get_auto_mode_signal());
			}
			else{
				LED_On(LED_SOUND_LIGHT_FAULT);
				swgPrt("手动模式，auto_mode_signal=%d\n",get_auto_mode_signal());
			}
			data[0]=2;
			data[1]=6;
			store_history_record(control_type,get_auto_mode_signal(),data);
        }
        
        // 按键6 - 预留1
        if(key_signal & (1<<5)) { // 如果按键6按下
            // set_trig(37); // 设置触发器37（预留1触发）
			swgPrt("预留1按钮按下\n");
        }
        
        // 按键7 - 预留2
        if(key_signal & (1<<6)) { // 如果按键7按下
            // set_trig(38); // 设置触发器38（预留2触发）
			swgPrt("预留2按钮按下\n");
        }
        
        // // 按键8 - 预留3
        // if(key_signal & (1<<7)) { // 如果按键8按下
        //     // set_trig(39); // 设置触发器39（预留3触发）
		// 	swgPrt("预留3手动报警按钮按下\n");
		// 	set_manual_alarm_signal();
		// 	data[0]=2;
		// 	data[1]=1;
		// 	store_history_record(control_type,0,data);
        // }

        
        key_signal = 0;  // 清除信号量
    }
	static uint8_t count=0;
	static uint8_t flag=0;
	if(count<100){
		count++;
	}
	else{
		if((!(GPIOC->IDR&GPIO_Pin_11))&&flag==0){
			swgPrt("手报按下\n");
			flag=1;
			set_manual_alarm_signal();
			data[0]=2;
			data[1]=1;
			store_history_record(control_type,0,data);
		}
	}
    
    // #if 1
    // zhuban_status[6]=0;
    // for(int i=0;i<8;i++){
    //     zhuban_status[6]|=(trig_maps[i+32].IS_trig<<i);
    // }
    // #endif
}


//第一维情况类型，第二维can输入，第三维IO输入情况，数值：16进制输出控制
//第一维测试用0，
const uint16_t output_select[state_max][can_max][input_max]={{{0x3FF,0x3FE,0x3FD,0x3FB,0x3F7,0x3EF,0x3DF,0x3BF,0x37F,0x2FF,0x1FF}}};

//uint16_t relay_state=0x3FE;//
uint16_t relay_state=0x03FFF;//
//uint16_t relay_state=0x0;//

uint8_t relay_can_data=0;
uint8_t relay_input_data=0;
uint16_t access_out_select(uint8_t state,uint8_t can_data,uint8_t input_data){
	//const uint16_t (*ptr1)[can_max][input_max] = output_select;	//指向第一个维度
	//const uint16_t (*ptr2)[input_max]=ptr1[state];
	
	switch(can_data){//将can_data进行映射
		case 0x0:
			can_data=0;
			break;
		case 0x1:
			can_data=1;
			break;
		case 0x2:
			can_data=2;
			break;
		case 0x3:
			can_data=3;
			break;
		}
	//const uint16_t *ptr3=ptr2[can_data];
	switch(input_data){
		case 0x0:
			input_data=0x0;
			break;
		case 0x01:
			input_data=0x01;
			break;
		case 0x02:
			input_data=0x01;
			break;
		case 0x03:
			input_data=0x01;
			break;
		}
	return output_select[state][can_data][input_data];
}

void monitor1_send(uint16_t addr, uint16_t data){
	static uint8_t cmd[16]={0};
	cmd[0] =  0x5A; 					  //报头
	cmd[1] =  0xA5; 					  // 
	cmd[2] =  0x05; 					   // 长度
	cmd[3] =  0x82; 					//单片机向屏发数据标志
	cmd[4] =  0x15	;//(uint8_t)(addr >> 8); 	  // 地址
	cmd[5] =  00;//(uint8_t)(addr >> 0); 	  // 地址
	cmd[6] =  0;//(uint8_t)(data >> 8); 	  //数据
	cmd[7] =  (uint8_t)(data >> 0); 	  // 数据
	for(int i=0;i<8;i++){
		ptb4(cmd[i]);
		}
}

void relay_control(uint16_t relay_state){
	swgPrt("relay_state%x\n",relay_state);

//	swgPrt("%d,%d,%d,%d,%d,%d,%d,%d\n",zhuban_status[2],main_power_flag,battery_fault_flag,zhuban_status[0],all_default_config.detector_default_num,zhuban_status[1],all_default_config.ziban_default_num,can_err);
	if(relay_state&BIT0)				//relay1 - 箱上蜂鸣器（24V）（故障、火警启动）
		GPIO_SetBits(GPIOB,GPIO_Pin_1); 
	else
		GPIO_ResetBits(GPIOB,GPIO_Pin_1);
	if(relay_state&BIT1)				//relay2 - 声光报警（24V）（火警启动）
		GPIO_SetBits(GPIOB,GPIO_Pin_0); 
	else
		GPIO_ResetBits(GPIOB,GPIO_Pin_0);
	if(relay_state&BIT2)				//relay3 - 放气指示牌（24V）（火警启动）
		GPIO_SetBits(GPIOC,GPIO_Pin_5); 
	else
		GPIO_ResetBits(GPIOC,GPIO_Pin_5);
	if(relay_state&BIT3)				//relay4 - 灭火装置（24V）（火警时，自动状态下，会联动启动，手动状态下不联动）
		GPIO_SetBits(GPIOC,GPIO_Pin_4); 
	else
		GPIO_ResetBits(GPIOC,GPIO_Pin_4);
	if(relay_state&BIT4)				//relay5 - 灭火装置（24V）（火警时，自动状态下，会联动启动，手动状态下不联动）
		GPIO_SetBits(GPIOA,GPIO_Pin_7); 
	else
		GPIO_ResetBits(GPIOA,GPIO_Pin_7);
	if(relay_state&BIT5)				//relay6 - 预留（24V）
		GPIO_SetBits(GPIOA,GPIO_Pin_6); 
	else
		GPIO_ResetBits(GPIOA,GPIO_Pin_6);
	if(relay_state&BIT6)				//relay7 - 预留（24V）
		GPIO_SetBits(GPIOA,GPIO_Pin_5); 
	else
		GPIO_ResetBits(GPIOA,GPIO_Pin_5);
	if(relay_state&BIT7)				//relay8 - 火警信号（干节点）（火警时，节点闭合接通）
		GPIO_SetBits(GPIOA,GPIO_Pin_4); 
	else
		GPIO_ResetBits(GPIOA,GPIO_Pin_4);
	if(relay_state&BIT8){
		GPIO_SetBits(GPIOC,GPIO_Pin_1); 
		LAMP_TOG;
	}
	else
		GPIO_ResetBits(GPIOC,GPIO_Pin_1);
	if(relay_state&BIT9)
		GPIO_SetBits(GPIOC,GPIO_Pin_0); 
	else
		GPIO_ResetBits(GPIOC,GPIO_Pin_0);
	
	if(relay_state&BIT10)
		GPIO_ResetBits(GPIOC,GPIO_Pin_13); 
	else
		GPIO_SetBits(GPIOC,GPIO_Pin_13);
	if(relay_state&BIT11)
		GPIO_ResetBits(GPIOC,GPIO_Pin_14); 
	else
		GPIO_SetBits(GPIOC,GPIO_Pin_14);
	if(relay_state&BIT12)
	{
		GPIO_ResetBits(GPIOC,GPIO_Pin_15);
	}
	else
		GPIO_SetBits(GPIOC,GPIO_Pin_15);
	if(relay_state&BIT13)			
		GPIO_ResetBits(GPIOB,GPIO_Pin_8); 
	else
		GPIO_SetBits(GPIOB,GPIO_Pin_8);

}


//=======任意绑定==============
//初始化数组
//||================|===================================||
//||   \trigID		|				|					||
//||    \			|	0~31号		|	32~max_trig-1	||	
//|| outID	\		|	留给网页		|	留给其他			||	
//||----------------|---------------|-------------------||
//||	  输出ID		|l1所有相关输出	|	l2所有相关输出ID			||
//||（0~l_max_num-1)	|的ID			|					||
//||----------------|---------------|-------------------||
//||	l_max_num~	|				|					||
//||2l_max_num-1	|		空		|	l3所有相关输出ID|		|
//||-===============|===================================||
//||threshold		|	1-max_out
// 备注：j=0可以，代表的是存储空间，出现0就表示已经没有后续，所以不要出现ID为0的输出
OUT_Config out_configs[max_out];//千万不要有ID号为0的输出
IN_Mapping trig_maps[max_trig];
	//定义一个2*max_out * max_trig+1的二维数组，如果限制每个触发条件为x则可以缩小至3*x*max_trig
//uint8_t IO_relation[2*max_out][max_trig+1]={{0}};
void Init_out_trig(void) {
	// 首先检查Flash中的数据是否有效
	if (!CheckArrayFlashValid(ADDR_FLASH_SECTOR_11)) {
		// 如果数据无效，需要初始化数组为0
		memset(IO_relation, 0, sizeof(IO_relation));
		
		#if 0
		// 直接将0-7号写死为1-8号继电器输出
		for(int i = 0; i < 8; i++) {
			IO_relation[0][i] = i + 1;
		}
		#endif
		
		// 写入Flash
		WriteArrayToFlash(IO_relation, ADDR_FLASH_SECTOR_11);
	} else {
		// 数据有效，从Flash读取（考虑4字节头部偏移）
		uint32_t currentAddress = ADDR_FLASH_SECTOR_11 + 4;
		for(int i = 0; i < 2*l_max_num+1; i++) {
			for(int j = 0; j < max_trig; j++) {
				IO_relation[i][j] = *((volatile uint8_t*)currentAddress);
				if(IO_relation[i][j] == 0xFF) {
					IO_relation[i][j] = 0;
				}
				currentAddress += 1;
			}
		}
		
		#if 1
		// 直接将0-7号写死为1-8号继电器输出
		for(int i = 0; i < 8; i++) {
			IO_relation[0][i] = i + 1;
		}
		#endif
	}

	#if 1
	// 1级触发条件：0~31号
	for(uint32_t i = 0; i < web_IN_num; i++) {
		trig_maps[i].cnt1 = 0;
		trig_maps[i].cnt2 = 0;
		trig_maps[i].cnt3 = 0;
		trig_maps[i].IS_trig = 0;
		for(int j = 0; j < l_max_num; j++) {
			if(IO_relation[j][i]!=0&&IO_relation[j][i]!=255) {
				trig_maps[i].l1_relay[j] = IO_relation[j][i];
				trig_maps[i].cnt1++;
			} else {
				break;
			}
		}
	}

	// 2、3级触发条件32~max_trig-1
	for(uint32_t i = main_IN_base; i < max_trig; i++) {
		trig_maps[i].cnt1 = 0;
        trig_maps[i].cnt2 = 0;
        trig_maps[i].cnt3 = 0;
		trig_maps[i].IS_trig = 0;
		for(int j = 0; j < l_max_num; j++) {
			if(IO_relation[j][i]!=0&&IO_relation[j][i]<max_out) {
				trig_maps[i].l2_relay[j] = IO_relation[j][i];
				trig_maps[i].cnt2++;
			} else {
				break;
			}
		}
		for(int j = l3_base; j < 2*l_max_num; j++) {
			if(IO_relation[j][i]!=0&&IO_relation[j][i]<max_out) {
				trig_maps[i].l3_relay[j-l3_base] = IO_relation[j][i];
				trig_maps[i].cnt3++;
				}
			else{
				break;
				}
			}
		}
	//更新输出配置
	//阈值对应关系是1~maxout对应这些输出
	for(uint32_t j=1;j<max_out;j++){//1~max_out号输出
		out_configs[j].Is_auto=1;
		out_configs[j].web=0;
		out_configs[j].l2_cnt=0;
		out_configs[j].l3_cnt=0;
		out_configs[j].threshold=IO_relation[2*l_max_num][j];//输出的ID从1开始
		out_configs[j].Is_opened=0;
		}
	#endif
}

//根据网页控制信息设置输出是否自动
void web_control_lock(uint8_t ID,uint8_t data){

	#if 0
	if(ID>(web_IN_base+web_IN_num-1))//id号超出范围，直接返回 id号范围是0-31
		return;
	swgPrt("trig_maps[ID].cnt1=%d\n",trig_maps[ID].cnt1);//打印触发条件对应输出的数量		
	for(uint8_t i=0;i<trig_maps[ID].cnt1;i++){//auto==0说明手动，也就是data=0锁关
		out_configs[trig_maps[ID].l1_relay[i]].Is_auto=data;
		swgPrt("out_configs[%d].Is_auto=%d\n",trig_maps[ID].l1_relay[i],out_configs[trig_maps[ID].l1_relay[i]].Is_auto);
		if(data){
			swgPrt("%d号继电器自动 \n",ID);
		}
		else{
			swgPrt("%d号继电器手动 \n",ID);
		}
	}
	#endif
	//1.6修改，仓内主机自动手动
	for(int i=1;i<9;i++){
		out_configs[i].Is_auto=data;
		}
	if(data){
			swgPrt("仓内主机自动\n");
	}
	else{
		swgPrt("仓内主机手动\n");
		for(int i=1;i<9;i++){
			out_configs[i].web=out_configs[i].Is_opened;
		}
	}

}
/*
id:0-7
注意第三个字节05是根据主板id决定
第7个字节01表示自动，00表示手动
00帧自动手动模式，01自动，00手动
55 00 05 00 F5 08 00 00 00 00 00 00 00 00 0A 
01帧 				01开，00关
第7个字节01表示开，00表示关
55 01 05 00 F5 08 00 01 00 00 00 00 00 00 0A 
*/
//判断来自网页的触发信息，后期可以根据ID号将网页控制和2、3级触发条件分区
void web_trig(uint8_t ID,uint8_t data){	
	swgPrt("web_trig: %d\n",ID);
	if(ID>(web_IN_base+web_IN_num-1))//id号超出范围，直接返回
		return;
	swgPrt("trig_maps[ID].cnt1=%d\n",trig_maps[ID].cnt1);
	for(uint8_t i=0;i<trig_maps[ID].cnt1;i++){
		out_configs[trig_maps[ID].l1_relay[i]].web=data;	//相当于开启了标志位，表示网页点过一次
		if(data){
			swgPrt("web_trig_set: %d\n",ID);
		}
		else{
			swgPrt("web_trig_clear: %d\n",ID);
		}
		}
		uint8_t id = ID;
		uint8_t data1[HISTORY_DATA_LEN]={1,0};
	if(id <= 31) {   //0-31号网页触发
		store_history_record(control_type,id,data1);
		swgPrt("网页触发: %d号%s\n",id,data1[0]==1?"触发":"触发消失  ");
	} 
}

//通过trig更新输出的2级，3级触发数量

void set_trig(uint32_t ID){
	//超出范围相关处理
	if(ID>(max_trig-1)||trig_maps[ID].IS_trig)//id号超出范围或者已经触发
		return;
	//历史记录相关处理
	uint8_t data[HISTORY_DATA_LEN]={1,0};	
	uint32_t id = ID;
	if(id > 31&&id<40) {//32-39主板触发
		//由于现在固定了主板触发，所以不需要进行历史记录
		// data[0]=11;
		// data[1]=id-31;
		// return;
		//store_history_record(warning_type,id,data);
		//swgPrt("主板触发: %d号%s\n",id,data[0]==1?"触发":"触发消失");
	}
	else if(id==40){//40号触发
		data[0]=40;
		data[1]=40;
		store_history_record(warning_type,id,data);
		if(log_display){
			swgPrt("手动报警触发: %d号%s\n",id,data[0]==1?"触发":"触发消失");
		}
	}
	else if(id==41){//备电工作
		data[0]=41;
		data[1]=41;
		// store_history_record(fault_type,id,data);//直接在lamp task里写了
		if(log_display){
			swgPrt("备电工作\n");
		}
	}
	else if(id>100&&id<300){//100-299五合一触发
		// data[0]=1;
		// data[1]=all_sensor_params[id-100].warning;
		// store_history_record(sensor_type,id,data);
		sensor_fire_signal=1;
		data[0] = 53;
		id=id-100;
		data[1] = id;
		store_history_record(warning_type,id,data);
	}
	else if(id>=300&&id<500){//300-399子板触发，需要注意id号范围是0-255
		id=id-300;
		data[0]=33;
		data[1]=id;
		store_history_record(warning_type,id,data);
		swgPrt("子板触发: %d号%s\n",id,"触发");
	}
	//触发对应输出相关处理
	trig_maps[ID].IS_trig=1;
	swgPrt("##set%d\n",ID);
	swgPrt("trig_maps[%d].cnt2=%d\n",ID,trig_maps[ID].cnt2);
		
	for(uint8_t i=0;i<trig_maps[ID].cnt2;i++){
		out_configs[trig_maps[ID].l2_relay[i]].l2_cnt++;
		swgPrt("%d号触发%d\n",ID,trig_maps[ID].l2_relay[i]);
		}
	for(uint8_t i=0;i<trig_maps[ID].cnt3;i++){
		out_configs[trig_maps[ID].l3_relay[i]].l3_cnt++;
		}

	
}
void clr_trig(uint32_t ID){
	int type=10;
	
	if((ID>max_trig-1)||(!trig_maps[ID].IS_trig))//id号超出范围或者未触发触发
		return;

	if(ID > 31&&ID<40) {//32-39主板触发
		return;
	}
	trig_maps[ID].IS_trig=0;
	for(uint8_t i=0;i<trig_maps[ID].cnt2;i++){
		out_configs[trig_maps[ID].l2_relay[i]].l2_cnt--;
		}
	for(uint8_t i=0;i<trig_maps[ID].cnt3;i++){
		out_configs[trig_maps[ID].l3_relay[i]].l3_cnt--;
		}
	if(log_display){
		swgPrt("clr%d\n",ID);
	}
	uint8_t data[HISTORY_DATA_LEN]={0,0};
	if(ID==41){
		type=fault_type;
		data[0]=41;
		data[1]=40;
	}
	if(ID>300){
		ID-=300;}
	store_history_record(type,ID,data);
}
// 紧急启动单独保留按钮来源，不向普通报警的锁存计数写入触发。
#define EMERGENCY_L2 1u
#define EMERGENCY_L3_KEY1 2u
#define EMERGENCY_L3_KEY3 4u
static uint8_t emergency_routes[max_out];

static uint8_t zone_online(unsigned id)
{
    return id && id <= ziban_ID_num && id <= all_default_config.ziban_default_num &&
           ID_Onlinelist_ziban[id] && can_ziban_data[id].alive;
}

void clear_ziban_emergency(unsigned id)
{
    if (id && id <= ziban_ID_num) {
        unsigned base = ziban_OUT_base + 2 * id;
        emergency_routes[base] = emergency_routes[base + 1] = 0;
    }
}

static void add_emergency_route(unsigned output, uint8_t flag)
{
    // 不允许未配置的地址在后面上线时补启动。
    if (output >= ziban_OUT_base + 2 && output < max_out &&
        zone_online((output - ziban_OUT_base) / 2))
        emergency_routes[output] |= flag;
}

void request_ziban_emergency(unsigned key)
{
    if (key != 1 && key != 3) return;
    if (!get_emergency_start_signal()) memset(emergency_routes, 0, sizeof(emergency_routes));
    // 配置工具中主板输入 1 对应 32，输入 3 对应 34，不能合并两键的绑定。
    const IN_Mapping *map = &trig_maps[main_IN_base + key - 1];
    for (unsigned i = 0; i < map->cnt2; ++i)
        add_emergency_route(map->l2_relay[i], EMERGENCY_L2);
    for (unsigned i = 0; i < map->cnt3; ++i)
        add_emergency_route(map->l3_relay[i], key == 1 ? EMERGENCY_L3_KEY1 : EMERGENCY_L3_KEY3);
}

// 判断、执行和 CAN 出队共用同一条件。普通报警仍按原模式处理。
static uint8_t output_requested(unsigned output)
{
    const OUT_Config *out = &out_configs[output];
    uint8_t route = emergency_routes[output];
    if (route && get_emergency_start_signal() && get_fire_extinguisher_start() &&
        !get_emergency_stop_signal() && !get_reset_system_signal()) {
        if (route & EMERGENCY_L2) return 1;
        // 同一按钮只计一次。手动模式不借用以前自动模式的报警计数。
        unsigned votes = !!(route & EMERGENCY_L3_KEY1) + !!(route & EMERGENCY_L3_KEY3);
        if (auto_mode_signal) votes += out->l3_cnt;
        if (out->threshold && votes >= out->threshold) return 1;
    }
    if (!auto_mode_signal) return out->web == 1;
    return out->l2_cnt != 0 || (out->threshold != 0 && out->l3_cnt >= out->threshold);
}

void OUT_judge(void)
{
    // 主板 1..8 仍由 update_relay_state 控制。
    for (unsigned i = 9; i < max_out; ++i) {
        out_configs[i].Is_opened = output_requested(i);
    }
}

uint8_t ziban_output_allowed(unsigned id, unsigned channel)
{
    if (channel >= 2 || !zone_online(id) || get_reset_system_signal() ||
        get_emergency_stop_signal() || (map_key_input() & STOP_KEYS)) return 0;
    return output_requested(ziban_OUT_base + 2 * id + channel);
}

void OUT_execute(){
	#if 0  //主板上被固定了
	//uint8_t k=0;
	//8个继电器作为1-8号
	for(int i=1;i<9;i++){
		//out_configs[i].Is_opened=0;//relaystate中0表示开1表示关
		#if 1
		if(out_configs[i].Is_opened^((relay_state>>(i-1))&0x01)){//表示相同
			continue;
			}		
		relay_state^=(0x01<<(i-1));
		if(out_configs[i].Is_opened){//需要开启继电器
			swgPrt("open: %d\n",i);
			uint8_t data[2] = {1, out_configs[i].Is_opened}; // 1表示开启，0表示关闭
			store_history_record(out_type, i, data);
			}
		else{
			swgPrt("close: %d\n",i);
			uint8_t data[2] = {1, out_configs[i].Is_opened}; // 1表示开启，0表示关闭
			store_history_record(out_type, i, data);
		}
		#endif
		#if 0
		k=(1-out_configs[i].Is_opened)<<(i-1);
		relay_state=(relay_state&~(1<<(i-1)))|k;

		#endif
		}//控制1-8号继电器正常工作，且按照输出中1表示开启
	#endif
	//子板继电器通过can去发送开关
    // 保留原表的输出编号。只在已配置且在线的分区上记录命令状态变化。
    for (unsigned i = 1; i <= ziban_ID_num && i <= all_default_config.ziban_default_num; ++i) {
        if (!ID_Onlinelist_ziban[i] || !can_ziban_data[i].alive) continue;
        for (unsigned j = 0; j < 2; ++j) {
            uint8_t output = ziban_OUT_base + 2 * i + j;
            uint8_t state = out_configs[output].Is_opened;
            if (!ziban_output_allowed(i, j)) state = 0;
            if (can_ziban_data[i].relay[j] != state) {
                uint8_t data[2] = {4, (j + 1) * 10 + state};
                can_ziban_data[i].relay[j] = state;
                store_history_record(control_type, i, data);
            }
        }
    }
}
//=====================================================================================================

