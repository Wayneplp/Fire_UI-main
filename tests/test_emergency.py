"""Replay physical key inputs through the firmware's CAN1 queue, without a board."""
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
#define GPIO_Pin_8 BIT8
#define GPIO_Pin_9 BIT9
#define GPIO_Pin_10 BIT10
#define GPIO_Pin_11 BIT11
#define GPIO_Pin_14 BIT14
#define GPIO_Pin_15 BIT15
static struct port { unsigned IDR; } pa={0xffff}, pb={0xffff}, pc={0xffff};
#define GPIOA (&pa)
#define GPIOB (&pb)
#define GPIOC (&pc)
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
static struct { uint8_t detector_default_num, fire_delay_default_num, ziban_default_num, print_flag[4]; }
    all_default_config = {0, 90, 40, {1,1,1,1}};
static struct { uint8_t alive, faults, warning, temp_alarm_level, smoke_alarm_level,
    co_alarm_level, H2_alarm_level, H2_exceed_alarm, voc_alarm_level; } all_sensor_params[200];
static struct { int temp_alarm, smoke_alarm, co_alarm, h2_alarm, voc_alarm; } detector_alarms[200];
static uint8_t IO_relation[21][500], can_err, can1_err_signal, can2_err_signal, ziban_warning_num;
static uint8_t global_alarm_signal, global_fire_signal, global_fault_signal, web_signal_fire;
static uint8_t auto_mode_signal, sensor_fire_signal, sensor_gas_signal, manual_alarm_signal;
static uint8_t main_power_flag, battery_fault_flag, log_display;
static uint16_t relay_state = 0xffff;
static unsigned uploads, tx_id, open_frames;
static uint8_t frame[8], tx[2];
static void can2_web_upload(unsigned cmd, uint8_t *data, unsigned size, unsigned type) {
    assert(!mask && cmd == 0x10 && size == 8 && type == data[3]);
    memcpy(frame, data, 8);
    ++uploads;
}
static void can_tx1_extend(unsigned id, uint8_t *data, unsigned size) {
    assert(size == 2);
    tx_id = id;
    if (data[0] || data[1]) ++open_frames;
    memcpy(tx, data, size);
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
        part(relay, '#define KEY_STATE_IDLE', 'void check_key_state('),
        relay[relay.index('#define EMERGENCY_L2 '):],
        part(evt, 'uint8_t zhuban_status[', 'void swg1msProc('),
        part(source(HAL/'swgEvtProc/swgUnit1.c'), 'void binding_task(', 'BOOLEAN paral_Unit('),
        part(signal, 'void update_global_signals(', 'uint8_t get_global_fault_signal('),
        part(signal, 'void update_relay_state(', 'uint8_t server_cmd_signal'),
        part(can, 'can_send_queue can1_queue;', 'void can2_enqueue('),
        '#define can1_Qtx can1_enqueue',
        part(can, 'void ziban_OUT(', 'void Submodule('),
        'static void receive(CanRxMsg *RxMessage){ uint8_t ID;',
        part(irq, 'else if ((RxMessage->ExtId & 0xFF00FFFFu)', 'void CAN1_RX0_IRQHandler(')[len('else '):],
        scenarios,
    ])


TEST_HELPERS = r'''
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
'''


OUT = ROOT / 'tempOut' / 'emergency-test'

DEVICES = r'''
#include <stdlib.h>
#undef swgGetSysTime
static uint32_t now, key_signal;
static uint16_t ticks=64000;
#define swg1ms ticks
#define swgNow1ms(x) ((uint16_t)(ticks-(x)))
static uint8_t zhuban_key_status[8];
#define swgGetSysTime() now
#define LED_On(...) ((void)0)
#define LED_Off(...) ((void)0)
#define emergency_start_signal emergency
#define emergency_stop_signal stop
#define get_fire_delay_started() delay
#define set_fire_extinguisher_start() (started=1)
#define swgBeginTask
#define swgEndTask return 1
#define swgDelayXms(ms) return 0
#define swgDelay1ms(ms) ((void)0)
#define LED_task_send(x) ((void)0)
#define __disable_fault_irq() ((void)0)
static unsigned reboot;
#define NVIC_SystemReset() (++reboot)
'''


def test_source():
    signal = source(ROOT/'USER/STM32/Main/signal/signal.c')
    relay = source(HAL/'RELAY_CONTROL/relay.c')
    unit = source(HAL/'swgEvtProc/swgUnit1.c')
    iap = source(ROOT/'USER/iap/iap_interface.c')
    devices = '\n'.join([
        DEVICES,
        part(signal, 'void set_emergency_start_signal(', 'uint8_t get_emergency_start_signal('),
        part(signal, 'void toggle_auto_mode_signal(', 'uint8_t get_auto_mode_signal('),
        part(signal, 'void set_manual_alarm_signal(', 'void clear_manual_alarm_signal('),
    ])
    cases = '\n'.join([
        part(relay, 'void check_key_state(', 'const uint16_t output_select'),
        part(unit, 'void process_key1_key3_longpress(', 'void binding_task('),
        part(unit, 'BOOLEAN fire_extinguisher_delay_start(', 'BOOLEAN query_extern_sensor('),
        part(iap, 'void iap_interface_reset_mcu(', 'void iap_interface_delay_ms('),
        TEST_HELPERS,
        CASES,
    ])
    return firmware(devices=devices, scenarios=cases)


CASES = r'''
static void keys(unsigned n) {
    while (n--) readkey();
}
static void hold(unsigned key) {
    unsigned active = emergency;
    if (key==1) pb.IDR &= ~BIT14;
    else pc.IDR &= ~BIT8;
    keys(25);
    process_key1_key3_longpress();
    now+=86400; // adjusting wall clock must not trigger the button
    ticks+=2999;
    process_key1_key3_longpress();
    assert(emergency==active);
    ticks++;
    process_key1_key3_longpress();
    assert(emergency && !stop);
    pb.IDR |= BIT14;
    pc.IDR |= BIT8;
    keys(25);
    process_key1_key3_longpress();
    poll();
    if (!started) {
        assert(delay);
        for (unsigned id=1; id<=ziban_ID_num; ++id)
            assert(!can_ziban_data[id].relay[0] && !can_ziban_data[id].relay[1]);
        fire_extinguisher_delay_start();
    }
    assert(started);
    poll();
    assert(!(relay_state & (BIT3|BIT4)));
}
static void expect(unsigned id, unsigned a, unsigned b) {
    send(id);
    if (tx[0]!=a || tx[1]!=b) {
        fprintf(stderr,"zone %u expected %u,%u got %u,%u\n",id,a,b,tx[0],tx[1]);
        exit(1);
    }
}
int main(int argc, char **argv) {
    assert(!reset && argc==4);
    unsigned key = argv[1][0]-'0';
    auto_mode_signal = argv[2][0]-'0';
    unsigned scenario = argv[3][0]-'0';
    // An invalid report must never arm the emergency routing for a board.
    report(0,0,3); report(41,0,3); report(255,0,3); report(1,0,2);
    CanRxMsg bad={0x1e01f500,4,0,3,{0,0,0}};
    receive(&bad);
    bad.ExtId=0x1e0100f5; bad.Data[0]=2; receive(&bad);
    bad.Data[0]=0; bad.RTR=2; receive(&bad);
    assert(!can_ziban_data[0].alive && !can_ziban_data[1].alive);
    if (scenario==1) {
        load_table();
        for (unsigned i=1;i<=40;++i) report(i,0,3);
        poll(); hold(key);
        for (unsigned i=1;i<=40;++i) expect(i,0,0);
        assert(!open_frames);
        puts("PASS empty table, all 40 zones inhibited");
        return 0;
    }
    if (scenario==2) {
        IO_relation[10][32]=13; IO_relation[11][32]=13;  // duplicate is still one vote
        IO_relation[10][34]=13;
        IO_relation[12][32]=14; IO_relation[11][34]=14;
        IO_relation[20][13]=2;  // disabled threshold for 14
        IO_relation[0][32]=11; IO_relation[0][34]=12;  // invalid address zero
        IO_relation[1][32]=99; IO_relation[1][34]=99;
        load_table(); report(1,0,3); poll();
        hold(key); hold(key); expect(1,0,0);
        hold(4-key); expect(1,1,0);
        assert(!out_configs[13].l3_cnt && !out_configs[99].Is_opened);
        puts("PASS threshold, two distinct keys, invalid bindings");
        return 0;
    }
    if (scenario==3) {
        IO_relation[10][32]=13; IO_relation[10][34]=13;
        IO_relation[10][303]=13; IO_relation[20][13]=2;
        load_table(); report(1,1,3); poll();
        expect(1,0,0);
        // The unmodified alarm scan latches ordinary inputs in both modes.
        assert(out_configs[13].l3_cnt==1);
        hold(key); expect(1,auto_mode_signal,0);
        assert(out_configs[13].l3_cnt==1); // emergency votes remain separate
        puts("PASS ordinary votes only apply in automatic mode");
        return 0;
    }
    IO_relation[0][32]=13;
    IO_relation[1][32]=92;
    IO_relation[0][34]=14;
    IO_relation[1][34]=91;
    IO_relation[2][32]=15; IO_relation[2][34]=16;  // zone 2 offline at button press
    IO_relation[0][303]=17;  // ordinary alarm, no emergency binding
    load_table();
    report(1,0,3); report(3,0,5); report(40,0,5);
    poll(); expect(1,0,0);
    if (scenario==4) {
        web_signal_fire=1; started=1;
        poll(); expect(1,0,0); expect(40,0,0);
        web_signal_fire=0; set_manual_alarm_signal();
        poll(); expect(1,0,0); expect(40,0,0);
        assert(!open_frames && !emergency);
        puts("PASS web and manual alarm cannot impersonate emergency keys");
        return 0;
    }
    if (scenario==8) {
        if (key==1) pb.IDR &= ~BIT14; else pc.IDR &= ~BIT8;
        keys(25); process_key1_key3_longpress();
        // Realistic schedule. Board 1 disappears, 40 still reports every 500 ms.
        for (unsigned step=1; step<=30; ++step) {
            ticks+=100; keys(100);
            if (step%5==0) report(40,0,5);
            if (step%2==0) process_key1_key3_longpress();
            if (step<30) assert(!emergency);
            poll();
        }
        assert(emergency && !can_ziban_data[1].alive);
        fire_extinguisher_delay_start();
        report(1,0,3); poll();
        expect(1,0,0); expect(40,key==3,key==1);
        puts("PASS heartbeat loss during long press");
        return 0;
    }
    if (scenario==9) {
        pb.IDR &= ~BIT14; pc.IDR &= ~BIT8;
        keys(25); process_key1_key3_longpress();
        ticks+=2900;
        pb.IDR |= BIT14; keys(25); pb.IDR &= ~BIT14; keys(25);
        ticks+=100; process_key1_key3_longpress(); poll();
        fire_extinguisher_delay_start(); poll();
        expect(1,0,1);
        assert(Log_history.control[0].data[1]==4);
        ticks+=3000; process_key1_key3_longpress(); poll();
        expect(1,1,1);
        unsigned records=Log_history.control_len;
        ticks+=4000; process_key1_key3_longpress(); poll();
        assert(Log_history.control_len==records);
        puts("PASS independent hold times, interrupted press, no repeat");
        return 0;
    }
    hold(key);
    expect(1,key==1,key==3);
    expect(40,key==3,key==1);
    expect(3,0,0);
    assert(!out_configs[13].l2_cnt && !out_configs[14].l2_cnt);
    assert(!trig_maps[32].IS_trig && !trig_maps[34].IS_trig);
    assert(!Log_history.warning_len && Log_history.control_len==4);
    poll(); assert(Log_history.control_len==4);
    if (scenario==5) {
        report(2,0,3); poll(); expect(2,0,0);
        ziban_OUT(1,can_ziban_data[1].relay);
        for (int i=0;i<20;++i) { report(40,0,3); poll(); }
        assert(!can_ziban_data[1].alive);
        report(1,0,3); poll();
        assert(can1_dequeue() && !tx[0] && !tx[1]);
        expect(1,0,0); expect(40,key==3,key==1);
        report(2,0,3); poll();
        hold(key); expect(1,key==1,key==3); expect(2,key==1,key==3);
        ziban_OUT(40,can_ziban_data[40].relay);
        all_default_config.ziban_default_num=1;
        assert(can1_dequeue() && !tx[0] && !tx[1]);
        poll(); all_default_config.ziban_default_num=40;
        report(40,0,3); poll(); expect(40,0,0);
        puts("PASS no late start on connect, reconnect or config change");
        return 0;
    }
    if (scenario==6) {
        ziban_OUT(1,can_ziban_data[1].relay);
        ziban_OUT(40,can_ziban_data[40].relay);
        unsigned before = open_frames;
        iap_interface_reset_mcu();
        assert(reboot && reset && open_frames==before && !can1_queue.len);
        puts("PASS reset inhibits pending ON frames before draining queue");
        return 0;
    }
    if (scenario==7) {
        ziban_OUT(1,can_ziban_data[1].relay);
        set_manual_alarm_signal();
        assert(!emergency && can1_dequeue() && !tx[0] && !tx[1]);
        poll(); expect(1,0,0);
        hold(4-key); expect(1,key==3,key==1);
        puts("PASS cleared emergency cannot leak into next start");
        return 0;
    }
    // Another start key is being held when the stop input arrives.
    ziban_OUT(1,can_ziban_data[1].relay);
    if(key==1) pc.IDR &= ~BIT8; else pb.IDR &= ~BIT14;
    keys(25); process_key1_key3_longpress();
    if(key==1) pb.IDR &= ~BIT15; else pc.IDR &= ~BIT9;
    assert(can1_dequeue() && !tx[0] && !tx[1]);  // before the next key scan
    keys(25);
    assert(stop && !emergency && Log_history.control_len==5);
    ticks+=4000; process_key1_key3_longpress(); poll();
    assert(stop && !emergency && (relay_state & (BIT3|BIT4))==(BIT3|BIT4));
    expect(1,0,0); expect(40,0,0);
    pb.IDR |= BIT15; pc.IDR |= BIT9; keys(25);
    ticks+=4000; process_key1_key3_longpress(); poll();
    assert(stop && !emergency); expect(1,0,0);
    pb.IDR |= BIT14; pc.IDR |= BIT8; keys(25);
    process_key1_key3_longpress();
    assert(Log_history.control_len==8);
    hold(4-key); expect(1,key==3,key==1);
    printf("PASS input %u, auto %u, source-specific CAN, board 1/40\n",key,auto_mode_signal);
    return 0;
}
'''

if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-Wno-unused-variable',
                    '-finput-charset=UTF-8', '-x', 'c', '-', '-o', 'emergency.exe'],
                   cwd=OUT, input=test_source().encode(), check=True)
    for key in ('1', '3'):
        for mode in ('0', '1'):
            for scenario in range(10):
                subprocess.run([str(OUT/'emergency.exe'), key, mode, str(scenario)],
                               cwd=OUT, timeout=10, check=True)
