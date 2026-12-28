"""Host-only checks of the panel key, alarm sources, relays and UART4 byte stream."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
HAL = ROOT / 'USER/STM32/McuHal'
LIB = ROOT / 'USER/swgLIB'


def source(path):
    return path.read_bytes().decode('gbk', errors='replace').replace('\r\n', '\n')


def part(text, start, end):
    i = text.index(start)
    return text[i:text.index(end, i)]


MOCKS = r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define BOOLEAN int
#define swgPrt(...) ((void)0)
#define getJsonData_emergency(...) ((void)0)
#define swgGetSysTime() 123
#define swgSetFlag(...) ((void)0)
#define print_history(...) ((void)0)
#define relay_control(...) ((void)0)
#define CAN_Id_Extended 4
#define CAN_RTR_DATA 0
typedef struct { unsigned ExtId, IDE, RTR, DLC; uint8_t Data[8]; } CanRxMsg;
static unsigned mask, reset, stop, emergency, delay, started;
#define __get_PRIMASK() mask
#define __disable_irq() (mask = 1)
#define __set_PRIMASK(x) (mask = (x))
#define get_reset_system_signal() reset
#define set_reset_system_signal() (reset = 1)
#define get_emergency_stop_signal() stop
#define get_emergency_start_signal() emergency
#define get_auto_mode_signal() auto_mode_signal
#define get_sound_light_status() 1
#define enable_sound_light() ((void)0)
#define get_fire_extinguisher_start() started
#define clear_fire_extinguisher_start() (started=0)
#define set_fire_delay_started() (delay=1)
#define clear_fire_delay_started() (delay=0)
#define get_global_fault_signal() global_fault_signal
#define max_trig 500
#define l_max_num 10
static struct { uint8_t detector_default_num, ziban_default_num, print_flag[4]; }
    all_default_config = {0, 40, {1,1,1,1}};
static struct { uint8_t alive, faults, warning, temp_alarm_level, smoke_alarm_level,
    co_alarm_level, H2_alarm_level, H2_exceed_alarm, voc_alarm_level; } all_sensor_params[200];
static struct { int temp_alarm, smoke_alarm, co_alarm, h2_alarm, voc_alarm; } detector_alarms[200];
static uint8_t IO_relation[21][500], can_err, can1_err_signal, can2_err_signal, ziban_warning_num;
static uint8_t global_alarm_signal, global_fire_signal, global_fault_signal, web_signal_fire;
static uint8_t auto_mode_signal, sensor_fire_signal, sensor_gas_signal, manual_alarm_signal;
static uint8_t main_power_flag, battery_fault_flag, log_display;
static uint16_t relay_state = 0xffff;
static unsigned uploads;
static uint8_t frame[8];
static void can2_web_upload(unsigned cmd, uint8_t *data, unsigned size, unsigned type) {
    assert(!mask && cmd == 0x10 && size == 8 && type == data[3]);
    memcpy(frame, data, 8);
    ++uploads;
}
'''


def firmware(devices, scenarios):
    evt = source(HAL/'swgEvtProc/swgEvtProc.c')
    relay = source(HAL/'RELAY_CONTROL/relay.c')
    store = source(LIB/'swgStore/swgStore.h')
    can = source(HAL/'swgBoard/can.c')
    header = source(HAL/'swgBoard/can.h')
    signal = source(ROOT/'USER/STM32/Main/signal/signal.c')
    irq = source(HAL/'swgMcu/stm32f2xx_it.c')
    return '\n'.join([
        MOCKS,
        '\n'.join(f'#define BIT{i} (1u << {i})' for i in range(16)),
        devices,
        part(source(HAL/'swgEvtProc/swgEvtProc.h'), '#define Extern_ID_num', '\n\n'),
        part(store, '#define HISTORY_MAX_COUNT', 'extern log_history'),
        part(store, '\n#define warning_type', '\n\n'),
        # The legacy error branch only logs, leaving the ring pointers undefined.
        # Fail the simulation immediately if a caller supplies an unknown type.
        part(source(LIB/'swgStore/swgStore.c'), 'log_history Log_history;', 'void init_log_history(')
            .replace(r'swgPrt("store_history_record:type error1\n");', 'assert(0 && "invalid history type"); return;'),
        part(header, '#else\ntypedef struct{\n\tuint8_t alive;', '#endif')[len('#else'):],
        part(header, 'typedef struct can_wait_Node', 'void can_initQueue('),
        part(can, 'ziban_Params can_ziban_data[', ';') + ';',
        part(source(HAL/'swgBoard/swgBoard.c'), 'uint8_t ID_Onlinelist[Extern_ID_num]', 'void module_4G_init('),
        part(source(HAL/'RELAY_CONTROL/relay.h'), 'typedef struct{', 'extern OUT_Config'),
        part(relay, 'OUT_Config out_configs[', 'void Init_out_trig('),
        'static void load_table(void) {',
        part(relay, 'for(uint32_t i = 0; i < web_IN_num;', '#endif'),
        '}',
        part(relay, 'void set_trig(', 'void clr_trig('),
        relay[relay.index('void OUT_judge('):],
        part(evt, 'uint8_t zhuban_status[', 'void swg1msProc('),
        part(source(HAL/'swgEvtProc/swgUnit1.c'), 'void binding_task(', 'BOOLEAN paral_Unit('),
        part(signal, 'void update_global_signals(', 'uint8_t get_global_fault_signal('),
        part(signal, 'void update_relay_state(', 'uint8_t server_cmd_signal'),
        'static void receive(CanRxMsg *RxMessage){ uint8_t ID;',
        part(irq, 'else if(RxMessage->ExtId>>24==0x1E){', 'void CAN1_RX0_IRQHandler(')[len('else '):],
        scenarios,
    ])


OUT = ROOT / 'tempOut' / 'mute-test'

DEVICES = r'''
#undef get_sound_light_status
#undef enable_sound_light
static uint8_t sound_light_enable = 1;
uint8_t get_sound_light_status(void);
void enable_sound_light(void);
void BUZZER_On(uint8_t);
void BUZZER_Send(uint16_t);
static uint8_t mains=1, battery_fault;
#define adc_zhudian_on() mains
#define adc_weidong_on() battery_fault
#define Prt2bx(a,b) ((void)(a),(void)(b))
static struct { uintptr_t M0AR; uint32_t NDTR; } stream;
#define DMA1_Stream4 (&stream)
enum { DISABLE, ENABLE };
static int busy;
#define DMA_GetCurrDataCounter(ptr) ((ptr)->NDTR)
#define DMA_GetCmdStatus(ptr) busy
#define DMA_ClearFlag(ptr,flag) ((void)0)
#define DMA_Cmd(ptr,v) (busy=(v))
'''


def test_source():
    panel = ROOT/'USER/STM32/Main/LED_KEY_BOARD'
    key = source(panel/'led_key.c')
    signal = source(ROOT/'USER/STM32/Main/signal/signal.c')
    evt = source(HAL/'swgEvtProc/swgEvtProc.c')
    screen = source(HAL/'diwen_monitor/diwen.c')
    screen_h = source(HAL/'diwen_monitor/diwen.h')
    uart = source(HAL/'swgMcu/swgUart.c')
    devices = '\n'.join([
        DEVICES,
        part(source(panel/'led_key.h'), 'typedef enum', 'void LED_On('),
        part(key, 'static const uint16_t LED_Masks', 'uint8_t self_check_delay_offline_detect'),
        part(screen_h, '#define SCREEN_PAGES', '#define PAGE_ENTER_FLAG1'),
        part(screen_h, 'typedef struct {', 'extern screen_send_t'),
        part(screen, 'uint8_t screen_buffer[', 'void screen_DMA_add_byte('),
        part(uart, 'void UART4_DMA_Send(', 'uint8_t UART4_DMA_TX_Completed(')
            .replace('(uint32_t)screen_buffer', '(uintptr_t)screen_buffer'),
        part(screen, 'void screen_DMA_add_data(', 'uint8_t screen_current_page'),
        part(screen, 'void BUZZER_Send(', 'int sensor_view_temp'),
        part(signal, 'void enable_sound_light(', 'uint8_t web_signal_fire'),
        part(signal, 'void set_manual_alarm_signal(', 'void clear_manual_alarm_signal(')
            .replace('clear_emergency_start_stop_signal();', 'stop=emergency=0;'),
        '#define emergency_start_signal emergency\n#define emergency_stop_signal stop',
        part(signal, 'void set_emergency_start_signal(', 'void set_emergency_stop_signal('),
    ])
    cases = '\n'.join([
        part(evt, 'void Lamp_task(', 'BOOLEAN reset_task('),
        part(key, 'static void check_mute_key(', 'void KEY_Check('),
        part(source(HAL/'swgMcu/swgUart.h'), '#define CRC_POLY', '\n'),
        part(uart, 'uint8_t crc8_update(', 'void swgRTbx('),
        part(uart, 'uint8_t RT_data[4];', 'char swgRT_Rbx('),
        TESTS,
    ])
    return firmware(devices=devices, scenarios=cases)


TESTS = r'''
static int finish_dma(void) {
    static const uint8_t prefix[]={0x5A,0xA5,5,0x82,0,0xA0,0};
    if(!busy) return -1;
    assert(stream.NDTR >= 8 && stream.M0AR==(uintptr_t)screen_buffer);
    uint8_t *end=(uint8_t*)stream.M0AR + stream.NDTR;
    int ticks=memcmp(end-8,prefix,7)==0 ? end[-1] : -1;
    busy=0; stream.NDTR=0;
    return ticks;
}
static int flush(void) {
    screen_DMA_send();
    return finish_dma();
}
static void key(uint8_t copy, int corrupt) {
    uint8_t frame[]={0x66,4,copy,0};
    frame[3]=calculateCRC(frame,3)^corrupt;
    for(int i=0;i<4;i++) RT_store(frame[i]);
    check_mute_key();
}
static void report_inputs(const uint8_t *inputs) {
    CanRxMsg msg={0x1e0100f5,4,0,3,{0}};
    memcpy(msg.Data,inputs,3);
    receive(&msg);
}
static void scan(void) {
    Lamp_task();
    binding_task();
    update_global_signals();
    update_relay_state();
}
static void quiet(void) {
    assert(!get_sound_light_status() && LED_IsOn(LED_MUTE));
}
static void audible(void) {
    assert(get_sound_light_status() && !LED_IsOn(LED_MUTE));
}
int main(void) {
    all_default_config.ziban_default_num=1;
    all_default_config.detector_default_num=2;
    all_sensor_params[1].alive=20;
    all_sensor_params[2].alive=20;
    const uint8_t first[]={1,0,0}, second[]={1,1,0}, none[]={0,0,0};
    load_table();
    CanRxMsg msg={0x1e0100f5,4,0,3,{1,0,0}};
    receive(&msg);
    scan();
    BUZZER_task();
    assert(flush()==125 && !(relay_state & (BIT0|BIT1)));
    unsigned other_outputs=relay_state & ~(BIT0|BIT1);
    BUZZER_task();  // positive request waiting for the next 100 ms TX
    key(0,0); key(4,1);
    audible();
    key(4,0);
    quiet();
    assert(Log_history.control_len==1);
    update_relay_state();
    assert((relay_state & (BIT0|BIT1))==(BIT0|BIT1));
    assert((relay_state & ~(BIT0|BIT1))==other_outputs);
    screen_DMA_send();
    memset(screen_send_data.buffer,0x7d,sizeof(screen_send_data.buffer));
    assert(finish_dma()==0);  // next screen update cannot overwrite the DMA snapshot
    for(int n=0;n<20;++n) key(4,0);
    quiet();
    assert(Log_history.control_len==1);
    check_mute_key(); check_mute_key();

    for(int n=0;n<36000;n++) {
        if(n%5==0) report_inputs(first);
        all_sensor_params[1].alive=20;
        all_sensor_params[2].alive=20;
        scan(); quiet();
        if(n%20==0) receive(&msg);  // repeated input report
        if(n%10==0) {
            LED_task_send(0);  // local LED cache cleared during self-check
            BUZZER_task();
            assert(flush()<=0 && !get_sound_light_status());
        }
    }
    key(4,0); audible(); assert(Log_history.control_len==2);
    BUZZER_task(); assert(flush()==125);

    disable_sound_light();
    report_inputs(second); scan(); audible();
    disable_sound_light();
    report_inputs(second); scan(); quiet();
    report_inputs(none); scan(); quiet();
    report_inputs(first); scan(); audible();

    // A valid transient between scans still counts. An echo or an invalid frame cannot unmute.
    disable_sound_light();
    report_inputs(second); report_inputs(first); scan(); audible();
    disable_sound_light();
    report_inputs(first); scan(); quiet();
    CanRxMsg bad={0x1e01f500,4,0,3,{1,1,0}};
    receive(&bad); scan(); quiet();
    bad.ExtId=0x1e0100f5; bad.DLC=2; receive(&bad); scan(); quiet();
    bad.DLC=5; bad.Data[1]=2; receive(&bad); scan(); quiet();
    bad.Data[1]=1; receive(&bad); scan(); audible();
    disable_sound_light();
    receive(&bad); scan(); quiet();
    report_inputs(first); scan(); quiet();

    // General warning and first detail are different frames for a single fire.
    disable_sound_light();
    all_sensor_params[1].warning=2; scan(); audible();
    disable_sound_light();
    for(int n=0;n<50;n++){
        all_sensor_params[1].alive=20; all_sensor_params[2].alive=20;
        report_inputs(first); scan(); quiet();
    }
    all_sensor_params[1].temp_alarm_level=1; scan(); quiet();
    all_sensor_params[1].temp_alarm_level=3; scan(); quiet();
    all_sensor_params[1].smoke_alarm_level=1; scan(); audible();
    disable_sound_light();
    all_sensor_params[2].smoke_alarm_level=1; scan(); audible();
    disable_sound_light();
    all_sensor_params[2].warning=2; scan(); quiet();
    all_sensor_params[1].co_alarm_level=1; scan(); audible();
    disable_sound_light();
    all_sensor_params[1].co_alarm_level=3; scan(); quiet();
    all_sensor_params[1].H2_alarm_level=1; scan(); audible();
    disable_sound_light();
    all_sensor_params[2].voc_alarm_level=1; scan(); audible();
    disable_sound_light();
    all_sensor_params[2].faults=4; scan(); quiet();
    all_sensor_params[2].faults=3; scan(); audible();
    disable_sound_light(); scan(); quiet();
    all_sensor_params[2].faults=0; scan(); quiet();
    all_sensor_params[2].faults=3; scan(); audible();

    disable_sound_light(); mains=0; Lamp_task(); audible();
    disable_sound_light(); Lamp_task(); quiet();
    battery_fault=1; Lamp_task(); audible();
    disable_sound_light(); set_manual_alarm_signal(); audible();
    disable_sound_light(); set_manual_alarm_signal(); quiet();
    set_emergency_start_signal(); audible();

    all_default_config.detector_default_num=0;
    disable_sound_light(); can_err=3; scan(); audible();
    disable_sound_light(); scan(); quiet();
    can_err=0; scan(); quiet(); can_err=1; scan(); audible();
    disable_sound_light(); can_err=0;
    can_ziban_data[1].alive=0;
    // The original scanner first retires the online flag, then counts offline ticks.
    scan(); quiet(); assert(!ID_Onlinelist_ziban[1]);
    for(int i=0;i<10;i++){ scan(); quiet(); }
    scan(); audible();
    disable_sound_light(); scan(); quiet();

    // Detector offline is not a new alarm on every scan. A delayed log
    // must not undo a second mute after the filtered fault was acknowledged.
    all_default_config.ziban_default_num=0;
    all_default_config.detector_default_num=1;
    mains=1; battery_fault=0;
    all_sensor_params[1].alive=2;
    scan(); quiet();
    global_fault_signal=0;
    ID_Onlinelist[1]=0;
    all_sensor_params[1].alive=0;
    warning_message_task(); quiet();
    global_fault_signal=1;
    warning_message_task(); audible();
    disable_sound_light();
    for(int i=0;i<215;i++){ warning_message_task(); quiet(); }
    all_sensor_params[1].alive=2;
    scan(); quiet();
    ID_Onlinelist[1]=0;
    all_sensor_params[1].alive=0;
    for(int i=0;i<200;i++){ warning_message_task(); quiet(); }
    warning_message_task(); audible();
    disable_sound_light();

    // A full screen queue must not contain a partial buzzer frame.
    memset(screen_send_data.buffer,0xaa,sizeof(screen_send_data.buffer));
    screen_send_data.send_len=SCREEN_BUFFER_SIZE-1;
    screen_DMA_send();
    assert(stream.NDTR==SCREEN_BUFFER_SIZE-1 && finish_dma()==-1);
    assert(flush()==0);
    // Exercise the three original buzzer durations without changing control outputs.
    enable_sound_light();
    emergency=0;
    global_fire_signal=0; global_alarm_signal=1;
    BUZZER_task(); assert(flush()==62);
    global_alarm_signal=0; global_fault_signal=1;
    BUZZER_task(); assert(flush()==1);
    disable_sound_light();
    LED_task_send(0); BUZZER_task(); assert(flush()==0);
    // Zone 40 is a real address. Reject out-of-range reports.
    all_default_config.ziban_default_num=40;
    CanRxMsg edge={0x1e2900f5,4,0,3,{1,0,0}};
    receive(&edge); scan(); quiet();
    edge.ExtId=0x1e2800f5; receive(&edge); scan(); audible();
    disable_sound_light(); receive(&edge); scan(); quiet();
    puts("PASS 3600 simulated seconds, key frames, LED/relay gates, screen DMA, alarm edges");
    return 0;
}
'''

if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-Wno-unused-variable',
                    '-x', 'c', '-', '-o', 'mute.exe'], cwd=OUT, input=test_source().encode(), check=True)
    subprocess.run([str(OUT/'mute.exe')], cwd=OUT, timeout=10, check=True)
