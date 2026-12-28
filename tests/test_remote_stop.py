"""Offline replay against the original board's CAN2, key, delay and relay code."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'tempOut' / 'remote-stop-test'
HAL = ROOT / 'USER/STM32/McuHal'


def part(text, start, end):
    first = text.index(start)
    return text[first:text.index(end, first)]


STUBS = r'''
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
typedef int BOOLEAN;
typedef struct { unsigned IDR; } Port;
static Port pa={0xffff}, pb={0xffff}, pc={0xffff};
#define GPIOA (&pa)
#define GPIOB (&pb)
#define GPIOC (&pc)
#define swgPrt(...) ((void)0)
#define LED_On(...) ((void)0)
#define LED_Off(...) ((void)0)
#define CAN_Id_Extended 4
#define CAN_RTR_DATA 0
typedef struct { unsigned ExtId, IDE, RTR, DLC; uint8_t Data[8]; } CanRxMsg;
static uint16_t ticks;
static uint32_t seconds;
#define swgGetSysTime() seconds
#define swgNow1ms(x) ((uint16_t)(ticks-(x)))
static struct { uint8_t fire_delay_default_num, ziban_default_num, detector_default_num; } all_default_config;
static uint8_t zhuban_status[8];
enum { control_type=2 };
static struct {
    unsigned control_len;
    struct { uint8_t data[2]; } control[64];
} Log_history;
static void store_history_record(unsigned kind, unsigned id, uint8_t *data) {
    assert(kind==control_type && Log_history.control_len<64);
    unsigned i=Log_history.control_len++;
    Log_history.control[i].data[0]=data[0];
    Log_history.control[i].data[1]=data[1];
}
void relay_control(uint16_t);
uint8_t emergency_stop_pressed(void);
uint8_t get_emergency_start_signal(void);
uint8_t get_reset_system_signal(void);
void clear_fire_delay_started(void);
void clear_fire_extinguisher_start(void);
void set_fire_delay_started(void);
uint8_t get_fire_extinguisher_start(void);
extern volatile uint8_t web_signal_fire;
'''
# Check actual output pin levels as well as the active-low shadow and CAN2 feedback.
PORTS = r'''
static unsigned pin_a=0xffff, pin_b=0xffff, pin_c=0xffff;
#define PIN_REGISTER(p) (*((p)==GPIOA ? &pin_a : (p)==GPIOB ? &pin_b : &pin_c))
#define GPIO_SetBits(p,b) (PIN_REGISTER(p) |= (b))
#define GPIO_ResetBits(p,b) (PIN_REGISTER(p) &= ~(b))
#define LAMP_TOG ((void)0)
#define web_control_lock(...) ((void)0)
#define web_trig(...) ((void)0)
#define KEY_SetFlag(...) ((void)0)
'''

# Resume the delay task at its wait point, including a stop while waiting.
WAIT = r'''
#define swgBeginTask static uint16_t since; static int state; switch(state) { case 0:
#define swgDelayXms(ms) do { since=ticks; state=__LINE__; case __LINE__: \
    if(swgNow1ms(since)<(ms)) return 0; } while (0)
#define swgEndTask } return 1
'''


def build_source():
    def read(path):
        return path.read_text(encoding='gbk', errors='replace')

    relay = read(HAL/'RELAY_CONTROL/relay.c')
    irq = read(HAL/'swgMcu/stm32f2xx_it.c')
    unit = read(HAL/'swgEvtProc/swgUnit1.c')
    signal = read(ROOT/'USER/STM32/Main/signal/signal.c')
    return '\n'.join([
        STUBS, PORTS, WAIT,
        '\n'.join(f'#define BIT{i} (1u<<{i})\n#define GPIO_Pin_{i} BIT{i}' for i in range(16)),
        part(relay, '\nuint16_t relay_state=', 'uint8_t relay_can_data'),
        part(signal, 'uint8_t can_err=', 'detector_alarm_t detector_alarms'),
        part(signal, 'uint8_t sensor_fire_signal', 'uint8_t server_cmd_signal'),
        signal[signal.index('void set_fire_delay_started('):],
        part(relay, '#define KEY_STATE_IDLE', 'const uint16_t output_select'),
        part(relay, 'void relay_control(', 'OUT_Config out_configs['),
        part(irq, 'void ProcessCAN2_FIFO0(', 'void CAN2_RX0_IRQHandler('),
        part(unit, 'BOOLEAN fire_extinguisher_delay_start(', 'BOOLEAN query_extern_sensor('),
        part(unit, 'void process_key1_key3_longpress(', 'void binding_task('),
        CASES,
    ])


CASES = r'''
#define stop emergency_stop_signal
#define emergency emergency_start_signal
#define started fire_extinguisher_start
#define delay fire_delay_started
static void keys(unsigned n) { while(n--) readkey(); }
static void poll(void) { update_global_signals(); update_relay_state(); }
#define BOTH (BIT3|BIT4)
static void command(unsigned op) {
    CanRxMsg m={0x0201f500u,CAN_Id_Extended,CAN_RTR_DATA,8,{op}};
    ProcessCAN2_FIFO0(&m);
}
static void outputs(unsigned on) {
    assert((relay_state & BOTH) == (on ? 0u : BOTH));
    assert((zhuban_status[5] & BOTH) == (on ? BOTH : 0u));
    assert((!(pin_c & BIT4)) == on && (!(pin_a & BIT7)) == on);
}
static void advance(unsigned ms) {
    for (unsigned i=0; i<ms; ++i) {
        ++ticks;
        readkey();
        if ((i+1)%10==0) fire_extinguisher_delay_start();
        if ((i+1)%50==0) poll();
    }
}
static void press(unsigned key) {
    if (key==2) pb.IDR &= ~BIT15;
    else pc.IDR &= ~BIT9;
}
static void release(void) {
    pb.IDR |= BIT15;
    pc.IDR |= BIT9;
    keys(25);
}
int main(int argc, char **argv) {
    assert(argc==3);
    unsigned key=atoi(argv[1]), scenario=atoi(argv[2]);
    all_default_config.ziban_default_num=1;
    all_default_config.fire_delay_default_num=0;
    poll();
    outputs(0);
    if (scenario==1) {
        // The nonzero delay task is already asleep when the stop arrives.
        all_default_config.fire_delay_default_num=5;
        command(2); advance(100);
        outputs(0); assert(delay && !started);
        press(key); keys(20);
        assert(stop && !web_signal_fire && !started && !delay);
        release(); command(2); advance(1500);
        outputs(0); assert(stop && !started && !delay && !web_signal_fire);
        puts("PASS pending delay cancelled, wake-up cannot rearm");
        return 0;
    }
    if (scenario==2) {
        command(2); advance(100); outputs(1);
        command(1); press(key); keys(20); poll(); outputs(0);
        command(2); release(); command(2); command(0); advance(100);
        outputs(0); assert(!web_signal_fire && stop);
        pc.IDR &= ~BIT11; keys(25); advance(100); outputs(0);
        assert(!web_signal_fire && !stop);
        command(2); advance(100); outputs(1);
        command(3); advance(100); outputs(0);
        puts("PASS stop across mode changes, no replay after hand unlock");
        return 0;
    }
    if (scenario==3) {
        press(key); command(2);
        assert(!web_signal_fire && !stop);
        keys(20); release(); command(2); advance(100);
        outputs(0); assert(stop && !web_signal_fire);
        puts("PASS stop pin inhibits remote request even before debounce");
        return 0;
    }
    if (scenario==4) {
        // Ready to turn on, but the physical key goes low before the next relay tick.
        command(2); advance(50); ticks+=10; fire_extinguisher_delay_start();
        assert(started); press(key); poll(); outputs(0);
        keys(20); release(); advance(100);
        assert(stop && !delay && !started && !web_signal_fire);
        outputs(0);
        puts("PASS stop between delay completion and relay update");
        return 0;
    }
    if (scenario==5) {
        CanRxMsg bad={0x0201f500u,CAN_Id_Extended,2,8,{2}};
        ProcessCAN2_FIFO0(&bad);
        bad.RTR=CAN_RTR_DATA; bad.DLC=0; ProcessCAN2_FIFO0(&bad);
        advance(100); outputs(0); assert(!web_signal_fire);
        puts("PASS CAN remote frame and empty frame cannot arm");
        return 0;
    }
    if (scenario==10) {
        command(2); set_emergency_start_signal(); advance(50);
        ticks+=10; fire_extinguisher_delay_start(); assert(started);
        press(key); poll(); outputs(0);
        keys(20); release(); advance(100); outputs(0);
        assert(stop && !emergency && !web_signal_fire);
        puts("PASS stop before simultaneous local and remote activation");
        return 0;
    }
    if (scenario==11) {
        command(2); advance(100); outputs(1);
        press(key); keys(20); poll(); outputs(0);
        pb.IDR |= BIT15; pc.IDR |= BIT9; keys(5);
        pc.IDR &= ~BIT11; keys(1); assert(stop && manual_alarm_signal);
        press(key); keys(25); release(); advance(100);
        assert(stop && !web_signal_fire); outputs(0);
        puts("PASS stop contact bounce cannot unlock via hand alarm");
        return 0;
    }
    if (scenario==12) {
        press(key); pc.IDR &= ~BIT11; keys(25); assert(stop);
        release(); command(1); advance(200); outputs(0);
        assert(stop && manual_alarm_signal && global_fire_signal);
        pc.IDR |= BIT11; keys(25); pc.IDR &= ~BIT11; advance(100);
        assert(!stop && !web_signal_fire); outputs(1);
        press(key); keys(20); poll(); outputs(0);
        puts("PASS held alarm across power-up, only new hand alarm restores auto linkage");
        return 0;
    }
    command(2); advance(100); outputs(1);
    assert(web_signal_fire && started && !delay);
    if (scenario==16) {
        // Stop, release and a genuine new hand alarm can all fit between two relay ticks.
        press(key); keys(20); release();
        pc.IDR &= ~BIT11; keys(1); assert(!stop && manual_alarm_signal);
        command(1); poll();
        if ((relay_state & BOTH) != BOTH) {
            fprintf(stderr, "FAIL shutdown skipped after fast hand unlock, D5=0x%02x\n", zhuban_status[5]);
            return 1;
        }
        outputs(0); assert(!web_signal_fire);
        advance(150); outputs(1);
        puts("PASS confirmed stop is applied once before rearmed auto linkage");
        return 0;
    }
    if (scenario==13) {
        // The 1 ms task sees a complete stop between two 200 ms start polls.
        pb.IDR &= ~BIT14; process_key1_key3_longpress();
        seconds+=2; press(key); keys(20); poll(); outputs(0);
        release(); seconds+=2; process_key1_key3_longpress(); advance(100);
        assert(stop && !emergency && !web_signal_fire); outputs(0);
        pb.IDR |= BIT14; keys(25); process_key1_key3_longpress();
        pb.IDR &= ~BIT14; keys(25); process_key1_key3_longpress();
        seconds+=3; process_key1_key3_longpress(); advance(100);
        assert(emergency && !stop && !web_signal_fire); outputs(1);
        puts("PASS partial local long press cannot survive stop between polls");
        return 0;
    }
    if (scenario==14) {
        press(key); keys(20); poll(); outputs(0);
        pc.IDR &= ~BIT8; process_key1_key3_longpress();
        seconds+=4; process_key1_key3_longpress(); advance(100);
        assert(stop && !emergency); outputs(0);
        release(); process_key1_key3_longpress();
        seconds+=4; process_key1_key3_longpress(); advance(100);
        assert(stop && !emergency); outputs(0);
        puts("PASS held local start cannot clear a held or just released stop");
        return 0;
    }
    if (scenario==15) {
        // Stop must not be hidden by another input already held by the key scanner.
        pa.IDR &= ~BIT15; keys(30);
        press(key); keys(19); poll(); assert(!stop); outputs(1);
        keys(1); poll(); assert(stop && !web_signal_fire); outputs(0);
        keys(100); release(); pa.IDR |= BIT15; keys(30); poll();
        assert(stop && Log_history.control_len==3); outputs(0);
        puts("PASS independent debounce with another input held, no release duplicate");
        return 0;
    }
    if (scenario==6) {
        // Both contacts asserted, one released. The hand alarm still reports.
        press(2); press(4); keys(20);
        if(key==2) pc.IDR |= BIT9; else pb.IDR |= BIT15;
        pc.IDR &= ~BIT11; keys(25); poll(); outputs(0);
        assert(stop && manual_alarm_signal && global_fire_signal && !web_signal_fire);
        command(2); release(); advance(100); outputs(0);
        assert(stop && !web_signal_fire);
        pc.IDR |= BIT11; keys(5); pc.IDR &= ~BIT11; keys(1);
        assert(stop);
        pc.IDR |= BIT11; keys(25); pc.IDR &= ~BIT11; keys(1);
        assert(!stop && !web_signal_fire && manual_alarm_signal);
        advance(100); outputs(0);
        puts("PASS held stop beats hand alarm, only fresh hand press unlocks");
        return 0;
    }
    if (scenario==7) {
        // The original alarm qualification window ends on the very same tick.
        keys(1); press(key); keys(19); pc.IDR &= ~BIT11;
        keys(1); poll(); outputs(0);
        assert(stop && manual_alarm_signal && global_fire_signal && !web_signal_fire);
        release(); command(1); advance(100); outputs(0);
        assert(stop && !web_signal_fire);
        puts("PASS simultaneous physical stop and hand alarm, including auto mode");
        return 0;
    }
    press(key); keys(20); poll();
    printf("key=%u stop=%u remote=%u PC4=%d PA7=%d D5=0x%02x\n",
           key,stop,web_signal_fire,!!(pin_c&BIT4),!!(pin_a&BIT7),zhuban_status[5]);
    outputs(0); assert(stop && !emergency && !web_signal_fire && !started && !delay);
    assert(Log_history.control_len==3);
    assert(Log_history.control[1].data[0]==2 && Log_history.control[1].data[1]==key+1);
    assert(Log_history.control[2].data[0]==3 && Log_history.control[2].data[1]==0);
    for (int i=0;i<15;++i) { command(2); keys(2); poll(); }
    assert(!web_signal_fire && stop && Log_history.control_len==3);
    release();
    command(2); command(1); command(2); command(0); command(2);
    advance(100); outputs(0);
    assert(!web_signal_fire && stop);
    if (scenario==8) {
        pc.IDR &= ~BIT11; keys(25); poll();
        assert(!stop && manual_alarm_signal && global_fire_signal);
        advance(100); outputs(0); assert(!web_signal_fire);
        command(2); advance(100); outputs(1);
        command(3); advance(100); outputs(0);
        puts("PASS fresh hand alarm after release unlocks, only new remote request starts");
        return 0;
    }
    if (scenario==9) {
        pc.IDR &= ~BIT8; keys(25); process_key1_key3_longpress();
        seconds+=3; process_key1_key3_longpress();
        assert(!stop && emergency && !web_signal_fire);
        advance(100); outputs(1);
        command(3); advance(100); outputs(1);
        press(key); keys(20); poll(); outputs(0);
        puts("PASS fresh local long press still works, remote close cannot cancel local start");
        return 0;
    }
    command(3); advance(100); assert(stop); outputs(0);
    puts("PASS running stop, single shutdown record, held/repeated sends and release");
    return 0;
}
'''

if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-Wno-unused-variable',
                    '-finput-charset=UTF-8', '-x', 'c', '-', '-o', 'remote-stop.exe'],
                   cwd=OUT, input=build_source().encode(), check=True)
    for key in (2, 4):
        for case in range(17):
            subprocess.run([str(OUT/'remote-stop.exe'), str(key), str(case)],
                           cwd=OUT, timeout=10, check=True)
