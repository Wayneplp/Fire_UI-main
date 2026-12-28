"""Offline host test. Compile the firmware delay, relay logic and both setting paths."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
STM = ROOT / 'USER/STM32'
HAL = STM / 'McuHal'
OUT = ROOT / 'tempOut/fire-delay-test'


def read(path):
    return path.read_bytes().decode('gbk', errors='replace').replace('\r\n', '\n')


def part(text, first, after):
    pos = text.index(first)
    return text[pos:text.index(after, pos + len(first))]


STUBS = r'''
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
typedef bool BOOLEAN;
static struct { uint32_t IDR; } a={0xffff}, b={0xffff}, c={0xffff};
#define GPIOA (&a)
#define GPIOB (&b)
#define GPIOC (&c)
uint8_t fire_delay_stop_pressed(void);
typedef struct { uint32_t ExtId; uint8_t Data[8]; } CanRxMsg;
#define web_control_lock(...) ((void)0)
#define web_trig(...) ((void)0)
#define KEY_SetFlag(...) ((void)0)
typedef struct {
    uint8_t fire_delay_default_num, fire_delay_temp;
    uint8_t detector_default_num, ziban_default_num;
    uint32_t timestamp;
} Init_Config_t;
static Init_Config_t all_default_config, saved;
static uint16_t timer4, relay_state, pins;
static unsigned global_dir,local_dir,screen_operation_flag,screen_current_page;
static uint8_t zhuban_status[8], fStopAll;
static unsigned writes, starts, stops, displayed;
static uint16_t time_tmp[6]={2020};
int flash_flag1, flash_flag2;
#define swg1ms timer4
#define swgPrt(...) ((void)0)
#define swgTimeToTimestamp(...) 0
#define LED_On(...) ((void)0)
#define LED_Off(...) ((void)0)
#define relay_control(x) (pins=(x))
#define change_screen_page(x) ((void)0)
#define store_history_record(kind,id,data) do { \
    if ((data)[0]==3) {if ((data)[1]) ++starts; else ++stops;} \
} while(0)
static void Write_Config_To_Flash(Init_Config_t *cfg, size_t size) {
    assert(size==sizeof(saved)); saved=*cfg; ++writes;
}
static void send_to_screen(uint16_t addr, uint8_t *s) {
    assert(addr==0x6340 || addr==0x6345);
    assert(strlen((char *)s)==3);
    assert(atoi((char *)s)==(addr==0x6340 ? all_default_config.fire_delay_default_num :
                                          all_default_config.fire_delay_temp));
    ++displayed;
}
'''


def firmware():
    signal = read(STM/'Main/signal/signal.c')
    header = read(STM/'Main/signal/signal.h')
    relay = read(HAL/'RELAY_CONTROL/relay.c')
    unit = read(HAL/'swgEvtProc/swgUnit1.c')
    screen = read(HAL/'diwen_monitor/diwen.c')
    sh = read(HAL/'diwen_monitor/diwen.h')
    irq = read(HAL/'swgMcu/stm32f2xx_it.c')
    config = read(HAL/'swgConfig/init_config/init_config.c')
    event = read(HAL/'swgEvtProc/swgEvtProc.c')
    osal = ROOT / 'USER/swgLIB/swgOsal'
    os_h, os_c = read(osal/'swgOsal.h'), read(osal/'swgOsal.c')
    scheduler = part(unit, 'BOOLEAN paral_Unit(void)', 'BOOLEAN swgDebugUnit(void)')
    other_tasks = [s.strip().split('(')[1] for s in scheduler.splitlines()
                   if s.strip().startswith('swgParalTask(') and 'fire_extinguisher_delay_start' not in s]
    return '\n'.join([
        STUBS,
        '\n'.join(f'#define BIT{i} (1u<<{i})' for i in range(16)),
        part(header, 'extern uint8_t can_err', '#endif'),
        part(signal, 'uint8_t can_err=', 'uint8_t server_cmd_signal'),
        signal[signal.index('static uint16_t fire_delay_last_ms;'):],
        '\n'.join(f'#define GPIO_Pin_{i} BIT{i}' for i in range(16)),
        part(relay, '#define KEY_STATE_IDLE', 'const uint16_t output_select'),
        part(irq, 'void ProcessCAN2_FIFO0(', 'void CAN2_RX0_IRQHandler('),
        part(unit, 'BOOLEAN fire_extinguisher_delay_start(', 'BOOLEAN query_extern_sensor('),
        part(config, 'void save_config(void)', 'int extract_firmware_url('),
        part(sh, '#define SCREEN_SAVE_FIRE_DELAY', '\n'),
        'static void panel(unsigned key) { switch(global_dir) {',
        part(screen, 'case 0x9250:\n', 'case 0x9610:'),
        '}}',
        'static void touch(uint8_t op) { uint8_t RxBuffer[]={0,0,0,0,0x63,op};',
        part(irq, 'else if((RxBuffer[4]&0xFF)==0x63)', 'else if((RxBuffer[4]&0xFF)==0x64)')[5:],
        '}',
        'static void display(void) {',
        part(screen, 'if(global_dir==0x9250){', 'void screen_reset_task('),
        'static void save_event(void) { switch(screen_operation_flag) {',
        part(screen, 'case SCREEN_SAVE_FIRE_DELAY:', 'default:'),
        'default: assert(0); } screen_operation_flag=0; screen_current_page=0; }',
        'static void storage_tick(void) {',
        part(event, 'if(flash_flag1>=50)', 'process_server_cmd();'),
        '}',
        'typedef uint8_t INT8U; static bool reconnect;',
        '#define swgIsFlag(x) reconnect\n#define swgPtn(...) abort()',
        '#define LAMP_TOG ((void)0)\n#define swgDelay1ms(x) abort()',
        part(os_h, '#define MAX_PARALTASK', '\n'),
        part(os_h, '#define swgBeginParalTask', '#endif'),
        part(os_c, 'INT8U fOnTask[', 'INT16U swgGetMyID('),
        '\n'.join(f'#define {name}() false' for name in other_tasks),
        scheduler,
        TESTS,
    ])


TESTS = r'''
#define BOTH (BIT3 | BIT4)
static void outputs(bool on) {
    assert((pins & BOTH)==(on ? 0 : BOTH));
    assert((relay_state & BOTH)==(on ? 0 : BOTH));
    assert((zhuban_status[5] & BOTH)==(on ? BOTH : 0));
}
static void poll(void) {
    update_global_signals();
    update_relay_state();
}
static void init(unsigned seconds, bool automatic) {
    clear_fire_delay_started(); clear_fire_extinguisher_start();
    clear_reset_system_signal(); clear_emergency_start_stop_signal();
    sensor_fire_signal=manual_alarm_signal=global_fire_signal=web_signal_fire=0;
    auto_mode_signal=automatic;
    all_default_config.fire_delay_default_num=seconds;
    all_default_config.fire_delay_temp=seconds;
    timer4=65530; pins=relay_state=0xffff;
    fStopAll=starts=stops=0;
    zhuban_status[5]=0;
    poll(); outputs(false);
}
static void tick(unsigned ms) {
    timer4=(uint16_t)(timer4+ms);
    assert(!fire_extinguisher_delay_start());
}
static void start_request(unsigned source) {
    if (source==0) sensor_fire_signal=1;
    else if (source==1) set_manual_alarm_signal();
    else web_signal_fire=1;
    poll(); outputs(false); assert(get_fire_delay_started());
}
static void timing(unsigned seconds, unsigned source) {
    init(seconds,source!=2);
    start_request(source);
    unsigned due=seconds*1000;
    unsigned at=0;
    while (at+10<due) {
        tick(10); at+=10;
        if (at%50==0) poll();
        assert(!get_fire_extinguisher_start() && !starts);
        outputs(false);
    }
    if (due) {
        tick(9); poll();
        assert(!get_fire_extinguisher_start() && !starts);
        outputs(false);
        tick(1);
    } else tick(0);
    assert(get_fire_extinguisher_start() && !get_fire_delay_started());
    poll(); outputs(true);
    tick(50); poll(); outputs(true);
    assert(starts==1 && !stops);
}
static void config_path(bool touchscreen) {
    for (unsigned sec=0; sec<=90; ++sec) {
        init(0,true);
        global_dir=local_dir=0x9250;
        if (touchscreen) touch(0x30); else panel(2);
        assert(!all_default_config.fire_delay_temp);
        for (unsigned i=0;i<sec;++i) {
            if (touchscreen) touch(0x25); else panel(1);
        }
        if (sec==90) {
            if (touchscreen) touch(0x25); else panel(1);
        }
        assert(all_default_config.fire_delay_temp==sec);
        assert(!all_default_config.fire_delay_default_num && !screen_operation_flag);
        displayed=0; display(); assert(displayed==2);
        if (touchscreen) touch(0x35); else panel(3);
        assert(all_default_config.fire_delay_default_num==sec);
        assert(screen_operation_flag==SCREEN_SAVE_FIRE_DELAY);
        writes=0; save_event();
        assert(!get_reset_system_signal());
        for (int i=0;i<55;++i) storage_tick();
        assert(writes==1 && saved.fire_delay_default_num==sec);
        assert(!flash_flag1 && !flash_flag2);
        global_dir=0x9250; display(); assert(displayed==4);
        start_request(0);
    }
}
static void can_op(uint8_t op) {
    CanRxMsg frame={0x0201f500u,{op}};
    ProcessCAN2_FIFO0(&frame);
}
static void stop_during_delay(unsigned key, unsigned source) {
    init(2,source!=2); start_request(source); tick(1999);
    if (key==2) b.IDR &= ~BIT15; else c.IDR &= ~BIT9;
    readkey(); tick(1); poll(); outputs(false);
    for (int i=1; i<=60; ++i) {
        readkey(); tick(1);
        if (i%10==0) {poll(); outputs(false);}
    }
    b.IDR=c.IDR=0xffff;
    for (int i=1; i<=30; ++i) {
        readkey(); tick(1); poll(); outputs(false);
    }
    assert(get_emergency_stop_signal() && !web_signal_fire);
    assert(!get_fire_delay_started() && !get_fire_extinguisher_start() && !starts);
}
int main(void) {
    init(3,true); start_request(0);
    reconnect=true; paral_Unit();
    for (unsigned ms=10;ms<=3000;ms+=10) {
        timer4+=10;
        reconnect=(ms<=1000);
        paral_Unit();
        if (ms%50==0) poll();
        outputs(ms==3000);
    }
    puts("PASS 10ms task and 50ms relay polling across a 4G reconnect");
    config_path(false); config_path(true);
    puts("PASS both settings paths, display, range, queued storage and auto alarm (182 cases)");
    for (unsigned src=0;src<3;++src)
        for (unsigned sec=0;sec<=90;++sec) timing(sec,src);
    puts("PASS automatic detector, automatic manual alarm and remote request 0..90s (273 cases)");
    init(90,true); start_request(0);
    tick(31999); tick(25001); tick(32999); poll(); outputs(false);
    tick(1); poll(); outputs(true);
    puts("PASS uneven polling and two wraps during 90s");
    init(10,true); start_request(0); tick(9300);
    set_emergency_stop_signal(); poll(); tick(700); poll(); outputs(false);
    assert(!get_fire_delay_started() && !starts);
    set_manual_alarm_signal(); poll(); tick(9999); poll(); outputs(false);
    tick(1); poll(); outputs(true);
    puts("PASS stop and full delay on fresh manual alarm");
    init(5,false); start_request(2); tick(4950);
    web_signal_fire=0; poll(); web_signal_fire=1; poll();
    tick(4999); poll(); outputs(false); tick(1); poll(); outputs(true);
    puts("PASS remote cancel and restart without an intervening timer tick");
    init(2,false); start_request(2); tick(2000);
    assert(get_fire_extinguisher_start()); outputs(false);
    set_emergency_stop_signal(); poll(); tick(100); poll();
    assert(!web_signal_fire && !starts); outputs(false);
    puts("PASS stop after readiness but before relay update");
    for (int key=2; key<=4; key+=2)
        for (int source=0; source<3; ++source) stop_during_delay(key,source);
    puts("PASS physical stop held from 1 ms before deadline, both keys and all sources");
    init(5,false); can_op(2); poll(); tick(4999); can_op(3); can_op(2);
    tick(1); poll(); outputs(false);
    tick(4999); poll(); outputs(false); tick(1); poll(); outputs(true);
    puts("PASS back-to-back CAN2 cancellation and start between relay refreshes");
    init(5,true); start_request(0); tick(4000);
    can_op(3); tick(1000); poll(); outputs(true);
    init(5,true); start_request(0); tick(4000); can_op(0); can_op(2); poll();
    tick(4999); poll(); outputs(false); tick(1); poll(); outputs(true);
    puts("PASS remote off does not cancel detector, new mode does not reuse elapsed time");
    init(90,true); start_request(1); tick(1000);
    all_default_config.fire_delay_temp=0; touch(0x35); save_event();
    tick(50000); tick(38999); poll(); outputs(false); tick(1); poll(); outputs(true);
    set_emergency_stop_signal(); poll(); outputs(false);
    set_manual_alarm_signal(); poll(); tick(0); poll(); outputs(true);
    puts("PASS a changed setting only affects the next request");
    for (int automatic=0; automatic<2; ++automatic) {
        init(90,automatic); set_emergency_start_signal(); poll(); tick(0); poll(); outputs(true);
        init(90,automatic); start_request(automatic ? 0:2); tick(234);
        set_emergency_start_signal(); tick(1); poll(); outputs(true);
    }
    puts("PASS emergency bypass before and during countdown, in both modes");
    init(10,false); set_manual_alarm_signal(); poll(); tick(10000); poll(); outputs(false);
    assert(!get_fire_delay_started() && !starts);
    init(10,true); start_request(0); tick(9999); set_reset_system_signal();
    tick(1); poll(); outputs(false); assert(!get_fire_delay_started() && !starts);
    init(10,true); screen_operation_flag=0x68; save_event();
    assert(get_reset_system_signal()); set_emergency_start_signal();
    poll(); tick(10); poll(); outputs(true);
    init(10,true); start_request(0); fStopAll=1;
    assert(fire_extinguisher_delay_start() && !get_fire_delay_started());
    puts("PASS manual alarm in manual mode, reset, scheduler stop");
    return 0;
}
'''


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-Wno-unused-variable', '-finput-charset=UTF-8',
                    '-x', 'c', '-', '-o', 'fire-delay.exe'],
                   cwd=OUT, input=firmware().encode(), check=True)
    subprocess.run([str(OUT/'fire-delay.exe')], cwd=OUT, timeout=15, check=True)
