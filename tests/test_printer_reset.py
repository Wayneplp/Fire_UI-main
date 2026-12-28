"""Host-only reset tests. Exercise the production reset branches with RAM-backed flash and UART5."""
from test_printer import ROOT, section
import subprocess

OUT = ROOT / 'tempOut' / 'printer-reset-test'

DEVICES = r'''
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#define BOOLEAN int
#define swgPrt(...) ((void)0)
#define swgGetSysTime() 123u
#define getJsonData_emergency(...) ((void)0)
#define can2_web_upload(c,d,s,t) ((void)(d))
#define swgSetFlag(x) ((void)0)
#define swgClrFlag(x) ((void)0)
#define KEY_GetFlag(x) 1
#define KEY_ClearFlag(x) ((void)0)
#define LED_task_send(x) assert((x)==0xffff)
#define screen_reset_task() ((void)0)
#define Write_Config_To_Flash(...) ((void)0)
#define save_config() ((void)0)
#define can2_dequeue() 0
#define json_dequeue() 0
static int log_display, resets;
static struct { uint8_t print_flag[4]; uint32_t timestamp; } all_default_config;
static unsigned ticks, mask;
#define swg1ms ((uint16_t)ticks)
#define swgNow1ms(s) ((uint16_t)(ticks-(s)))
#define swgDelay1ms(n) (ticks+=(n))
#define swgDelay1s(n) (ticks+=1000u*(n))
#define __get_PRIMASK() mask
#define __disable_irq() (mask=1)
#define __set_PRIMASK(s) (mask=(s))
#define iap_interface_reset_mcu() (++resets)
static void swgTimestampToTime(uint32_t stamp, uint16_t *y, uint8_t *m, uint8_t *d,
                               uint8_t *h, uint8_t *min, uint8_t *sec) {
    *y=2026; *m=9; *d=8; *h=10; *min=14; *sec=stamp%60;
}

enum { DISABLE, ENABLE, RESET=0, DMA_FLAG_TCIF7=1, DMA_FLAG_HTIF7=2,
       DMA_FLAG_TEIF7=4, DMA_FLAG_DMEIF7=8, DMA_FLAG_FEIF7=16 };
static struct { uintptr_t M0AR; unsigned NDTR; } stream;
#define DMA1_Stream7 (&stream)
static unsigned busy, errors, tc, polls, fault, wire_len;
static uint8_t wire[32768];
static void emit(const void *p, unsigned n) {
    assert(!mask && n+wire_len <= sizeof wire);
    memcpy(wire+wire_len,p,n);
    wire_len+=n;
}
static int dma_status(void) {
    if (busy) {
        if (fault==1) { ++ticks; return 1; }
        if (fault==2) return 1;  // clock also stopped
        if (fault==3) { busy=0; errors=DMA_FLAG_TEIF7; return 0; }
        emit((const void*)stream.M0AR,stream.NDTR);
        stream.NDTR=busy=0;
        ++ticks;
    }
    return busy;
}
static int uart_tc(void) {
    assert(!busy);
    if (fault==4) { ++ticks; return 0; }
    if (fault==5) return 0;
    if (++polls>=3) tc=1;
    return tc;
}
#define USART_ClearFlag(port,flag) (tc=polls=0)
#define USART_GetFlagStatus(port,flag) uart_tc()
#define DMA_GetCmdStatus(ptr) dma_status()
#define DMA_GetCurrDataCounter(ptr) ((ptr)->NDTR)
#define DMA_Cmd(ptr,v) (busy=(v))
#define DMA_GetFlagStatus(ptr,flag) (errors&(flag))
#define DMA_ClearFlag(ptr,flags) (errors=0)

enum { FLASH_COMPLETE=1, ADDR_FLASH_SECTOR_10=0x080C0000u, ADDR_FLASH_SECTOR_11=0x080E0000u };
static uint32_t bank[(ADDR_FLASH_SECTOR_11-ADDR_FLASH_SECTOR_10)/4];
#define HISTORY_FLASH_ADDR ((uintptr_t)bank)
static unsigned unlocked, erases, writes, fail_at;
#define FLASH_GetStatus() FLASH_COMPLETE
#define FLASH_Unlock() do {assert(!unlocked); unlocked=1;} while(0)
#define FLASH_Lock() do {assert(unlocked); unlocked=0;} while(0)
#define FLASH_EraseSector(s,v) do {assert(unlocked);memset(bank,255,sizeof bank);++erases;} while(0)
static unsigned FLASH_ProgramWord(uintptr_t address, uint32_t value) {
    assert(unlocked && !(address%4) && address>=HISTORY_FLASH_ADDR);
    assert(address+4<=HISTORY_FLASH_ADDR+sizeof bank);
    if (++writes==fail_at) return 0;
    uint32_t *dest=(uint32_t*)address;
    assert(*dest==0xffffffffu);
    *dest=value;
    return FLASH_COMPLETE;
}
void swgEraseHistoryFlash(void);
void swgSaveHistoryToFlash(void);
'''

CASES = r'''
static void cold_ram(void) {
    assert(!unlocked && !mask);
    memset(&Log_history,0,sizeof(Log_history));
    memset(print_log_queue,0,sizeof(print_log_queue));
    log_count=log_read_index=log_write_index=0;
    printer_resync=printer_pending=printer_open_line=0;
    begin_ticket=1;
    printer_sequence=last_log_sequence=0;
    stream.NDTR=busy=tc=errors=polls=fault=0;
    ticks=65530;
}
static void start(unsigned count, unsigned disabled) {
    cold_ram();
    memset(bank,255,sizeof bank);
    all_default_config.print_flag[2]=disabled;
    erases=writes=wire_len=fail_at=resets=0;
    log_read_index=log_write_index=293; // wrap the ring
    for (unsigned i=0; i<count; ++i) {
        history_unit rec={i,out_type,i%200,{0,1}};
        enqueue_log(&rec);
    }
}
static void reboot(void) {
    cold_ram();
    swgInitLogHistory();
    assert(!memcmp(&Log_history,bank+1,sizeof(Log_history)));
}
static void drain(void) {
    while (dequeue_log()) {}
    assert(UART5_FinishPrint());
    assert(!log_count && !busy && !mask);
}
static void verify_text(unsigned n, unsigned notices) {
    unsigned pos=0;
    for (unsigned i=0; i<n+notices; ++i) {
        char expected[120];
        while (pos<wire_len && wire[pos]=='\n') ++pos;
#if PRINTER_USE_ESC_POS
        const uint8_t init[]={27,64,28,38,28,83,0,0};
        if (pos<wire_len && wire[pos]==27) {
            assert(pos+8<=wire_len && !memcmp(wire+pos,init,8));
            pos+=8;
        } else assert(i!=0);
#endif
        int len=i<n ? snprintf(expected,sizeof expected,"当前时间2026/9/8 10:14:%02u\n%u号输出开启\n",i%60,i%200)
                    : snprintf(expected,sizeof expected,"当前时间2026/9/8 10:14:03\n用户点击复位\n");
        assert(pos+len<=wire_len && !memcmp(wire+pos,expected,len));
        pos+=len;
    }
    while(pos<wire_len && wire[pos]=='\n') ++pos;
    assert(pos==wire_len);
}
int main(void) {
    unsigned cases=0;
    for (int panel=0; panel<=1; ++panel)
    for (int disabled=0; disabled<=1; ++disabled)
    for (int n=0; n<=300; ++n) {
        start(n,disabled);
        dispatch(panel);
        assert(resets==1 && erases==1 && !mask && !busy && !unlocked);
        assert(ticks-65530u==(panel?3000u:2000u));
        assert(!wire_len || tc);
        unsigned jobs=n+!disabled;
        unsigned left=jobs>20 ? jobs-20 : 0;
        assert(log_count==left);
        assert(!memcmp(&Log_history,bank+1,sizeof(Log_history)));
        reboot();
        assert(Log_history.control_len==1 && log_count==left);
        drain();
        verify_text(n,!disabled);
        reboot();
        assert(!log_count && erases==1);
        ++cases;
    }
    assert(cases==1204);
    for (int f=1; f<=5; ++f) {
        start(30,0);
        fault=f;
        uint32_t before=reset_print_errors;
        dispatch(f&1);
        assert(resets==1 && erases==1 && log_count==31 && reset_print_errors==before+1);
        assert(ticks-65530u<=3000u && !busy);
        if (f<=3) assert(!wire_len);
        wire_len=0; // TC timeout cannot prove what arrived at the printer
        reboot();
        assert(log_count==31);
        drain();
        verify_text(30,1);
    }
    // Ordinary log popped immediately before reset. A later self-check owns a different frame.
    for (int panel=0; panel<=1; ++panel)
    for (int f=0; f<=5; ++f) {
        start(5,0);
        assert(dequeue_log() && busy && log_count==4);
        fault=f;
        dispatch(panel);
        if (f) {
            assert(log_count==6);
            if (f>=4) wire_len=0; // final byte unknown on TC timeout
        }
        reboot(); drain(); verify_text(5,1);
        start(5,0);
        assert(dequeue_log());
        assert(UART5_PrintText("test\n",0)); // first log completed
        fault=1;
        dispatch(panel);
        assert(log_count==5);
        reboot(); drain(); verify_text(5,1);
    }
    start(300,0);
    for (unsigned i=0;i<12;++i) {
        dispatch(i%2);
        reboot();
        assert(log_count==300-19*(i+1));
    }
    drain();
    verify_text(300,12);
    assert(erases==12);
    start(0,1);
    assert(UART5_PrintText(" 50号",0));
    dispatch(0);
    assert(tc && wire_len==sizeof(" 50号\n")-1 && !memcmp(wire," 50号\n",wire_len));
    // Interrupt every word of a 301-record save, including checksum and final commit.
    for (unsigned i=1; i<=2*PRINT_SLOTS+3; ++i) {
        start(300,0);
        history_unit reset={123,control_type,0,{1,3}};
        enqueue_log(&reset);
        reset_save_history();
        fail_at=writes+i;
        assert(!save_print_queue() && !unlocked);
        reboot();
        assert(!log_count);
    }
    start(50,0);
    dispatch(0);
    uint32_t *resume=(uint32_t*)PRINT_RESUME_ADDR;
    resume[PRINT_HEADER_WORDS]^=1;
    reboot(); assert(!log_count);
    resume[PRINT_HEADER_WORDS]^=1;
    resume[2]=PRINT_SLOTS+1;
    reboot(); assert(!log_count);
    start(50,0);
    dispatch(1);
    fail_at=writes+1;
    reboot(); assert(!log_count && !unlocked);
    fail_at=0;
    reboot(); assert(log_count==31);
    drain(); verify_text(50,1);
    printf("PASS %u reset cases, 12 sequential resets, 5 UART faults, in-flight recovery, 605 interrupted saves, CRC/count/claim, partial line\n", cases);
    return 0;
}
'''

def firmware():
    uart = 'STM32/McuHal/swgMcu/swgUart.c'
    store = 'swgLIB/swgStore/swgStore'
    keys = 'STM32/Main/LED_KEY_BOARD/led_key.c'
    screen = 'STM32/McuHal/diwen_monitor/diwen.c'
    flash = section(store+'.c', 'void reset_save_history(', '/**')
    boot = section(store+'.c', 'void init_log_history(', 'BOOLEAN swgCheckAndSaveHistory(')
    # Map only Flash addresses to host pointers. Use the real target sector sizes.
    return '\n'.join([
        DEVICES,
        section(store+'.h', '#define HISTORY_MAX_COUNT', 'extern log_history'),
        section(store+'.h', '\n#define warning_type', '\n\n'),
        section(uart, 'static uint8_t printer_pending;', 'uint8_t UART5_DMA_TX_Completed(')
            .replace('(uint32_t)tx', '(uintptr_t)tx'),
        section(store+'.c', '#define LOG_QUEUE_SIZE', 'void init_log_history(')
            .replace('void store_history_record(', 'static void store_history_record('),
        boot.replace('ADDR_FLASH_SECTOR_10', 'HISTORY_FLASH_ADDR'),
        flash.replace('ADDR_FLASH_SECTOR_10', 'HISTORY_FLASH_ADDR')
             .replace('(uint32_t)(dest + i+1)', '(uintptr_t)(dest + i+1)'),
        'static void dispatch(int panel) { uint8_t data[2]={0}; if (panel) {',
        section(keys, 'if(KEY_GetFlag(KEY_RESET))', 'if(KEY_GetFlag(KEY_MUTE))'),
        '} else switch(0x67) {',
        # diwen.c contains a legacy byte outside this switch which is not valid GBK.
        'case 0x67:',
        (ROOT/'USER'/screen).read_bytes().decode('gbk', errors='replace')
            .split('case 0x67:  // 系统复位标志')[1].split('case 0x68:')[0],
        '}}',
        CASES,
    ]).encode()


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for mode in (0, 1):
        exe = f'reset-{mode}.exe'
        subprocess.run(['gcc','-std=c99','-O2','-Wall','-Werror','-fno-strict-aliasing',
                        '-fexec-charset=GBK',f'-DPRINTER_USE_ESC_POS={mode}',
                        '-x','c','-','-o',exe],cwd=OUT,input=firmware(),check=True)
        result = subprocess.check_output([str(OUT/exe)],timeout=15)
        print(f'ESC/POS={mode}', result.decode().strip())
