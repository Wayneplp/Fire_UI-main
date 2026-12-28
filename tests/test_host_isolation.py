"""Exercise the real CAN2 ISR and command handlers with an in-memory FIFO. No hardware."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'tempOut' / 'host-isolation-test'


def part(text, first, after):
    start = text.index(first)
    return text[start:text.index(after, start + len(first))]


def firmware(root=ROOT):
    stm = root / 'USER/STM32'
    hal = stm / 'McuHal'

    def read(path):
        return path.read_bytes().decode('gbk', errors='replace').replace('\r\n', '\n')

    config = hal / 'swgConfig/init_config'
    irq = read(hal / 'swgMcu/stm32f2xx_it.c')
    can = read(stm / 'stLIB/stm32f2xx_can.h')
    signal = read(stm / 'Main/signal/signal.c')
    return '\n'.join([
        '#include <stdint.h>\n#include <assert.h>\n#include <stdio.h>\n#include <string.h>',
        part(can, '#define CAN_Id_Standard', '#define IS_CAN_IDTYPE'),
        part(can, '#define CAN_ID_STD ', '/**'),
        part(can, '#define CAN_RTR_Data ', '#define IS_CAN_RTR'),
        part(can, '#define CAN_RTR_DATA ', '/**'),
        part(read(config / 'init_config.h'), '#define MAX_BOARD_ID', '\n'),
        part(read(hal / 'RELAY_CONTROL/relay.h'), 'typedef struct{', 'extern OUT_Config'),
        STUBS,
        part(read(config / 'init_config.c'), 'uint8_t GetBoardId(void)', 'void Write_Config_To_Flash('),
        part(signal, 'void toggle_auto_mode_signal(', 'void set_manual_alarm_signal('),
        part(read(hal / 'RELAY_CONTROL/relay.c'), 'void web_control_lock(', 'void set_trig('),
        part(read(hal / 'swgBoard/WEB/web.c'), 'void can2_web_upload(', 'void sensor_data_send('),
        part(irq, 'static uint8_t can2_control_for_this_board(', 'void CAN2_TX_IRQHandler('),
    ])


STUBS = r'''
typedef struct {
    uint32_t ExtId;
    uint8_t IDE, RTR, DLC, Data[8];
} CanRxMsg;
static CanRxMsg fifo, report;
static unsigned pending, reads, clears, trace;
static struct { uint8_t boardId; } all_default_config;
static struct { uint8_t alive, relay[2], input[3]; } can_ziban_data[41];
static uint8_t zhuban_status[8], auto_mode_signal, web_signal_fire;
static OUT_Config out_configs[max_out];
static IN_Mapping trig_maps[web_IN_num];
static unsigned resets, history, led;
#define CAN_GetITStatus(...) pending
#define CAN_Receive(port,slot,p) do { assert(pending); ++reads; *(p)=fifo; } while(0)
#define CAN_ClearITPendingBit(...) do { ++clears; pending=0; } while(0)
#define LED_On(...) (++led)
#define LED_Off(...) (++led)
#define KEY_RESET 6
#define KEY_SetFlag(id) do { assert((id)==KEY_RESET); ++resets; } while(0)
#define HISTORY_DATA_LEN 2
#define store_history_record(type,id,data) do { assert((data)[0]==1); ++history; } while(0)
#define swgPrt(...) (++trace)
static void can2_Qtx(uint32_t id, uint8_t *buf, uint8_t len) {
    assert(len==8);
    report=(CanRxMsg){id,CAN_ID_EXT,CAN_RTR_DATA,8,{0}};
    memcpy(report.Data,buf,8);
}
'''


CASES = r'''
static CanRxMsg command(unsigned dst, uint8_t op) {
    return (CanRxMsg){0x0200f500u | (dst << 16),CAN_ID_EXT,CAN_RTR_DATA,8,{op}};
}
static CanRxMsg legacy(unsigned type, unsigned dst, uint8_t id, uint8_t value) {
    return (CanRxMsg){(type << 24) | (dst << 16) | 0xf5u,
                      CAN_ID_EXT,CAN_RTR_DATA,8,{id,value}};
}
static void init(unsigned board) {
    all_default_config.boardId=board;
    auto_mode_signal=web_signal_fire=0;
    resets=history=led=trace=pending=0;
    memset(out_configs,0,sizeof(out_configs));
    for (unsigned i=0;i<web_IN_num;++i) {
        trig_maps[i].cnt1=1; trig_maps[i].l1_relay[0]=i+1;
    }
}
static void deliver(CanRxMsg frame) {
    unsigned n=reads;
    assert(!pending);
    fifo=frame; pending=1;
    CAN2_RX0_IRQHandler();
    assert(!pending && reads==n+1 && clears==reads);
}
static void reject(CanRxMsg frame) {
    OUT_Config before[max_out];
    memcpy(before,out_configs,sizeof(before));
    unsigned mode=auto_mode_signal, request=web_signal_fire;
    unsigned r=resets,h=history,l=led,t=trace;
    deliver(frame);
    assert(auto_mode_signal==mode && web_signal_fire==request);
    assert(resets==r && history==h && led==l && trace==t);
    assert(memcmp(before,out_configs,sizeof(before))==0);
}

static const unsigned commands[]={0,1,2,3,6};
static void address_matrix(void) {
    unsigned accepted=0, rejected=0;
    for (unsigned board=0;board<=MAX_BOARD_ID;++board) {
        for (unsigned dst=0;dst<=255;++dst) {
            for (unsigned j=0;j<5;++j) {
                unsigned op=commands[j];
                init(board);
                auto_mode_signal=(op==0);
                web_signal_fire=(op==3);
                CanRxMsg f=command(dst,op);
                if (board!=dst) {reject(f); ++rejected; continue;}
                deliver(f); ++accepted;
                assert(auto_mode_signal==(op==1));
                assert(web_signal_fire==(op==2));
                assert(resets==(op==6) && history==0 && led==(op<=1));
                assert(!out_configs[1].web && !out_configs[1].Is_auto);
            }
            for (unsigned type=0;type<=1;++type) {
                init(board);
                CanRxMsg f=legacy(type,dst,0,type);
                if (board!=dst) {reject(f); ++rejected; continue;}
                deliver(f); ++accepted;
                assert(!auto_mode_signal && !web_signal_fire && !resets && !led);
                assert(out_configs[1].Is_auto==!type);
                assert(out_configs[1].web==type && history==type);
            }
        }
    }
    printf("PASS address matrix, %u addressed, %u foreign\n",accepted,rejected);
}

static void telemetry(void) {
    // Replay frames built by the firmware. Use status bytes that look like commands.
    for (unsigned sender=0;sender<=MAX_BOARD_ID;++sender) {
        init(sender);
        for (unsigned j=0;j<5;++j) {
            zhuban_status[0]=commands[j];
            sensor_status_upload();
            assert(report.ExtId==(0x0100f500u | (sender<<16)));
            reject(report);
            for (unsigned zone=1;zone<=40;++zone) {
                can_ziban_data[zone].alive=commands[j];
                sensor_2_send(zone);
                assert(report.ExtId==(0x0200f500u | (sender<<16) | zone));
                reject(report);
                all_default_config.boardId=(sender+1)%(MAX_BOARD_ID+1);
                reject(report);
                all_default_config.boardId=sender;
            }
        }
    }
    puts("PASS real board and zone status frames, 40 zones, own and peer traffic");
}

static void malformed(void) {
    init(5);
    CanRxMsg valid[]={command(5,2),legacy(0,5,0,0),legacy(1,5,1,1)};
    for (unsigned i=0;i<3;++i) {
        CanRxMsg x=valid[i]; x.IDE=CAN_ID_STD; reject(x);
        x=valid[i]; x.RTR=CAN_RTR_REMOTE; reject(x);
        x=valid[i]; x.ExtId|=0x20000000u; reject(x);
        for (unsigned len=0;len<16;++len) if (len!=8) {
            x=valid[i]; x.DLC=len; reject(x);
        }
        for (unsigned k=i ? 2:1;k<8;++k) {
            x=valid[i]; x.Data[k]=1; reject(x);
        }
    }
    for (unsigned i=0;i<=0xffff;++i) {
        CanRxMsg x=command(5,6); x.ExtId=0x02050000u|i;
        if (i!=0xf500u) reject(x);
        for (unsigned type=0;type<2;++type) {
            x=legacy(type,5,0,0); x.ExtId=(x.ExtId & 0xffff0000u)|i;
            if (i!=0xf5u) reject(x);
        }
    }
    for (unsigned i=0;i<=255;++i) {
        if (i>3 && i!=6) reject(command(5,i));
        if (i>=web_IN_num) reject(legacy(1,5,i,1));
        if (i>1) reject(legacy(0,5,0,i));
        if (i>MAX_BOARD_ID) {
            init(i); reject(command(i,6)); reject(legacy(1,i,0,1)); init(5);
        }
    }
    CanRxMsg x=command(5,2); x.ExtId=0x1005f500u; reject(x);
    x.ExtId=0x0305f500u; reject(x);
    init(16); x.ExtId=0x0010f500u; reject(x);
    puts("PASS suffix sweep, status/debug traffic, bad frame type/length, payload and address");
}

int main(void) {
    assert(MAX_BOARD_ID==20 && web_IN_base==0 && web_IN_num==32);
    CAN2_RX0_IRQHandler(); assert(!reads && !clears);
    address_matrix();
    telemetry();
    malformed();
    init(1);
    deliver(command(1,2)); assert(web_signal_fire);
    reject(command(2,3)); reject(command(2,6)); reject(command(2,1));
    assert(web_signal_fire && !auto_mode_signal && !resets);
    all_default_config.boardId=2;
    reject(command(1,3)); reject(legacy(1,1,0,1));
    deliver(command(2,3)); assert(!web_signal_fire);
    deliver(legacy(1,2,31,1)); assert(history==1 && out_configs[32].web);
    deliver(legacy(1,2,31,0)); assert(history==2 && !out_configs[32].web);
    deliver(legacy(0,2,7,0)); assert(out_configs[8].Is_auto);
    deliver(legacy(0,2,7,1)); assert(!out_configs[8].Is_auto);
    printf("PASS live address change, interleaving and legacy control; %u FIFO frames\n",reads);
    return 0;
}
'''


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-finput-charset=UTF-8',
                    '-x', 'c', '-', '-o', 'host-isolation.exe'],
                   cwd=OUT, input=(firmware()+CASES).encode(), check=True)
    subprocess.run([str(OUT/'host-isolation.exe')], cwd=OUT, timeout=15, check=True)
