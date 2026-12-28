"""Compile the actual partition paths against in-memory CAN, history and relay stubs."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'tempOut' / 'zone-test'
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
static unsigned mask, saved, reset, stop, emergency, delay, started;
#define __get_PRIMASK() mask
#define __disable_irq() (mask = 1)
#define __set_PRIMASK(x) (mask = (x))
#define get_reset_system_signal() reset
#define set_reset_system_signal() (reset = 1)
#define save_config() (++saved)
#define get_emergency_stop_signal() stop
#define get_emergency_start_signal() emergency
#define get_auto_mode_signal() auto_mode_signal
#define get_sound_light_status() 1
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
static unsigned uploads, tx_id;
static uint8_t frame[8], tx[2];
static void can2_web_upload(unsigned cmd, uint8_t *data, unsigned size, unsigned type) {
    assert(!mask && cmd == 0x10 && size == 8 && type == data[3]);
    memcpy(frame, data, 8);
    ++uploads;
}
static void can_tx1_extend(unsigned id, uint8_t *data, unsigned size) {
    assert(size == 2);
    tx_id = id;
    memcpy(tx, data, size);
}
'''


def firmware():
    evt = source(HAL/'swgEvtProc/swgEvtProc.c')
    relay = source(HAL/'RELAY_CONTROL/relay.c')
    store = source(LIB/'swgStore/swgStore.h')
    can = source(HAL/'swgBoard/can.c')
    header = source(HAL/'swgBoard/can.h')
    signal = source(ROOT/'USER/STM32/Main/signal/signal.c')
    irq = source(HAL/'swgMcu/stm32f2xx_it.c')
    screen = source(HAL/'diwen_monitor/diwen.c')
    return '\n'.join([
        MOCKS,
        '\n'.join(f'#define BIT{i} (1u << {i})' for i in range(16)),
        part(source(HAL/'swgEvtProc/swgEvtProc.h'), '#define Extern_ID_num', '\n\n'),
        part(store, '#define HISTORY_MAX_COUNT', 'extern log_history'),
        part(store, '\n#define warning_type', '\n\n'),
        part(source(LIB/'swgStore/swgStore.c'), 'log_history Log_history;', 'void init_log_history('),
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
        relay[relay.index('static uint8_t output_requested('):],
        part(evt, 'uint8_t zhuban_status[', 'void swg1msProc('),
        part(source(HAL/'swgEvtProc/swgUnit1.c'), 'void binding_task(', 'BOOLEAN paral_Unit('),
        part(signal, 'static uint8_t main_fire_latched;', 'uint8_t get_global_fault_signal('),
        part(signal, 'void update_relay_state(', 'uint8_t server_cmd_signal'),
        part(can, 'can_send_queue can1_queue;', 'void can2_enqueue('),
        '#define can1_Qtx can1_enqueue',
        part(can, 'void ziban_OUT(', 'void Submodule('),
        'static void receive(CanRxMsg *RxMessage){ uint8_t ID;',
        part(irq, 'else if ((RxMessage->ExtId & 0xFF00FFFFu)', 'void CAN1_RX0_IRQHandler(')[len('else '):],
        'static void confirm(unsigned op){ switch(op){',
        part(screen, 'case 0x68:  // 保存配置', 'default:'),
        '}}',
        TESTS,
    ])


TESTS = r'''
static void report(unsigned id, unsigned bits, unsigned len) {
    CanRxMsg msg = {0x1e0000f5u | id<<16, 4, 0, len,
                    {bits&1, (bits>>1)&1, (bits>>2)&1, 1, 1}};
    receive(&msg);
}
static void poll(void) {
    binding_task();
    update_global_signals();
    update_relay_state();
    assert(!mask);
}
static void send(unsigned id) {
    ziban_OUT(id, can_ziban_data[id].relay);
    assert(can1_dequeue() && tx_id == (0x1e00f500u | id<<16));
}
int main(int argc, char **argv) {
    confirm(0x68);
    assert(saved==1 && !reset);
    IO_relation[0][303] = 13;           // zone 1 input 1 -> output 1
    IO_relation[10][303] = 14;          // output 2 requires two different inputs
    IO_relation[10][304] = 14;
    IO_relation[20][14] = 2;
    IO_relation[0][422] = 92;           // zone 40 input 3 -> output 2
    if(argc==2){
        auto_mode_signal = strcmp(argv[1], "auto-empty")==0;
        if(auto_mode_signal) memset(IO_relation,0,sizeof IO_relation);
        load_table();
        for(unsigned pass=0; pass<3; ++pass) {
            for(unsigned i=1; i<=40; ++i) report(i,7, (i%2) ? 3 : 5);
            poll();
            for(unsigned i=1; i<=40; ++i){
                send(i);
                assert(!tx[0] && !tx[1]);
                ziban_repeat_active_alarms(i);
            }
        }
        assert(global_fire_signal && !delay && Log_history.warning_len==120);
        assert(Log_history.control_len==0 && !out_configs[13].l2_cnt);
        assert(uploads==120 + 3*120);
        printf("PASS %s: 120 alarms, no output, no duplicate history\n",argv[1]);
        return 0;
    }
    load_table();

    report(0,7,3); report(41,7,3); report(255,7,3);
    all_default_config.ziban_default_num = 1;
    report(2,7,3);
    all_default_config.ziban_default_num = 40;
    report(1,7,2); report(1,7,4);
    CanRxMsg bad = {0x1e01f500, 4, 0, 3, {1,0,0}};
    receive(&bad);
    bad.ExtId = 0x1e0100f5; bad.RTR = 2; receive(&bad);
    bad.RTR = 0; bad.IDE = 0; receive(&bad);
    bad.IDE = 4; bad.Data[1] = 2; receive(&bad);
    poll();
    assert(!uploads && !zhuban_status[1] && !global_fire_signal);

    report(1,1,3); poll(); send(1);
    assert(!tx[0] && !tx[1] && global_fire_signal && !delay);
    assert(Log_history.warning_len==1 && !Log_history.control_len);
    assert(frame[0]==33 && frame[1]==3 && frame[2]==3 && frame[3]==1);
    ziban_repeat_active_alarms(1);
    assert(uploads==2 && Log_history.warning_len==1);
    auto_mode_signal=1;
    poll(); send(1);
    assert(!tx[0] && !tx[1] && !out_configs[13].l2_cnt);

    report(1,1,5); poll(); send(1);
    assert(tx[0] && !tx[1] && !delay && Log_history.control_len==1);
    assert(frame[0]==4 && frame[1]==11 && frame[2]==1 && frame[3]==3);
    report(1,1,3); poll();
    assert(Log_history.warning_len==1 && out_configs[14].l3_cnt==1);
    report(1,3,5); poll(); send(1);
    assert(tx[0] && tx[1] && Log_history.warning_len==2 && Log_history.control_len==2);

    report(40,4,5); poll(); send(40);
    assert(!tx[0] && tx[1] && Log_history.warning[2].ID==122);
    assert(frame[0]==4 && frame[1]==21 && frame[2]==40);
    ziban_OUT(40,can_ziban_data[40].relay);
    stop=1;
    assert(can1_dequeue() && !tx[0] && !tx[1]);
    poll(); send(1);
    assert(!tx[0] && !tx[1] && global_fire_signal);
    stop=0;
    poll();
    ziban_OUT(1,can_ziban_data[1].relay);
    auto_mode_signal=0;
    assert(can1_dequeue() && !tx[0] && !tx[1]);
    poll();
    report(2,1,3); report(2,0,3); poll();
    assert(Log_history.warning[3].ID==6 && !trig_maps[306].IS_trig);

    auto_mode_signal=1;
    report(3,7,3); poll(); send(3);
    assert(!tx[0] && !tx[1] && !delay && (relay_state & BIT3));
    for(unsigned i=1; i<=40; i++) report(i,7,3);
    poll();
    assert(Log_history.warning_len==120 && zhuban_status[1]==40);
    uint8_t found[123]={0};
    for(int i=0; i<120; ++i){
        history_unit r=Log_history.warning[i];
        assert(r.ID>=3 && r.ID<=122 && r.data[0]==33 && r.data[1]==r.ID);
        assert(!found[r.ID]++);
    }
    assert(!delay && !sensor_fire_signal);
    sensor_fire_signal=1; poll(); assert(delay);  // independent main detector path
    reset=1; confirm(0x68);
    assert(reset && saved==2);
    poll(); send(1);
    assert(!tx[0] && !tx[1] && !global_fire_signal);
    puts("PASS save / real reset, manual, automatic, threshold, stop, queued output, 120 inputs");
    return 0;
}
'''

if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-Wno-unused-variable', '-finput-charset=UTF-8',
                    '-x', 'c', '-', '-o', 'zone.exe'], cwd=OUT, input=firmware().encode(), check=True)
    for args in ([], ['manual'], ['auto-empty']):
        subprocess.run([str(OUT/'zone.exe'), *args], cwd=OUT, timeout=10, check=True)
