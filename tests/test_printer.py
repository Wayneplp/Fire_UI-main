"""Host-only printer regression. Run with Python 3 and GCC, no device attached."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'tempOut' / 'printer-test'
SETUP = bytes.fromhex('1b 40 1c 26 1c 53 00 00')

# Compile the production print routines with a delayed UART5 DMA reader.
# One task delay yields control back to the harness, just as in swgOsal.
STUBS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

enum { DISABLE, ENABLE };
enum { DMA_FLAG_TCIF7=1, DMA_FLAG_HTIF7=2, DMA_FLAG_TEIF7=4,
       DMA_FLAG_DMEIF7=8, DMA_FLAG_FEIF7=16 };
static struct { uintptr_t M0AR; unsigned NDTR; } stream;
#define DMA1_Stream7 (&stream)
static unsigned busy, stuck, ticks, mask, errors;
#define swg1ms ((uint16_t)ticks)
#define swgNow1ms(start) ((uint16_t)(ticks - (start)))
#define __get_PRIMASK() mask
#define __disable_irq() (mask = 1)
#define __set_PRIMASK(value) (mask = (value))
#define RESET 0
#define USART_ClearFlag(port, flag) ((void)0)
#define USART_GetFlagStatus(port, flag) (!busy)
#define DMA_GetCurrDataCounter(ptr) ((ptr)->NDTR)
#define DMA_GetFlagStatus(ptr, flag) (errors & (flag))
#define DMA_ClearFlag(ptr, flags) do { assert(!busy && (flags) == 31); errors = 0; } while(0)
#define DMA_Cmd(ptr, value) (busy = (value))

static void finish(void) {
    if (busy) {
        assert(!mask && stream.NDTR > 0 && stream.NDTR <= 208);
        fwrite((void *)stream.M0AR, 1, stream.NDTR, stdout);
        stream.NDTR = 0;
        busy = 0;
    }
}
static int dma_status(void) {
    if (!stuck) finish();
    if (stuck == 1) ticks++;
    return busy;
}
#define DMA_GetCmdStatus(ptr) dma_status()

#define BOOLEAN int
#define swgBeginTask static int state; switch(state) { case 0:
#define swgDelayXms(ms) do { state = __LINE__; return 0; case __LINE__:; } while(0)
#define swgEndTask } return 0
#define swgPrt(...) ((void)0)
#define LED_task_send(...) ((void)0)
#define LED_Off(...) ((void)0)
#define set_manual_mode_signal() ((void)0)
#define store_history_record(t, i, data) ((void)(data))
static int checking, ID_Onlinelist[Extern_ID_num], zhuban_status[5];
static struct { int alive; } can_ziban_data[ziban_ID_num];
static struct { int detector_default_num, ziban_default_num, fire_delay_default_num; }
    all_default_config = {199, 40, 30};
#define KEY_GetFlag(key) checking
#define KEY_ClearFlag(key) (checking = 0)
static uint32_t systemTimestamp;
static void swgTimestampToTime(uint32_t stamp, uint16_t *y, uint8_t *m,
        uint8_t *d, uint8_t *h, uint8_t *min, uint8_t *sec) {
    (void)stamp;
    *y = 2026; *m = 9; *d = 8; *h = 10; *min = 14; *sec = 56;
}
'''

MAIN = r'''
int main(void) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    char tmp[210] = "A";
    assert(UART5_PrintText(tmp, 0));
    tmp[0] = 'B';
    finish();
    errors = DMA_FLAG_TEIF7;
    assert(UART5_PrintText("C", 0));
    finish();
    errors = DMA_FLAG_DMEIF7;
    assert(UART5_PrintText("D", 0));
    finish();
    stream.NDTR = 2;
    assert(UART5_PrintText("E", 0));
    finish();
    stuck = busy = 1;
    assert(!UART5_PrintText("lost", 0));
    stuck = 0;
    assert(UART5_PrintText("F", 0));
    finish();
    memset(tmp, 'x', sizeof(tmp)-1);
    assert(!UART5_PrintText(tmp, 1) && !UART5_PrintText(NULL, 0));
    assert(!UART5_PrintText("", 0));

    int counts[] = {50, 0, 1, 199, 199};
    for (unsigned test=0; test<sizeof(counts)/sizeof(*counts); ++test) {
        int n = counts[test];
        for (int i=1; i<Extern_ID_num; ++i) ID_Onlinelist[i] = (i<=n);
        for (int i=0; i<ziban_ID_num; ++i) can_ziban_data[i].alive = (i<n);
        checking = 1;
        for (int step=0; checking && step<500; ++step) {
            self_check_task();
            finish();
        }
        assert(!checking);
    }

    history_unit record = {0, out_type, 0, {0, 1}};
    for (int batch=0; batch<2; ++batch) {
        for (int i=0; i<301; ++i) {
            record.ID = i % 200;
            mask = i % 2;
            enqueue_log(&record);
            assert(mask == (unsigned)(i % 2));
        }
        mask = 0;
        assert(log_count == 300);
        // No progress on Stream7, first with a wrapping clock, then a stopped clock.
        ticks = 65530;
        stuck = batch + 1;
        busy = 1;
        assert(!dequeue_log() && !busy && log_count == 300);
        stuck = 0;
        for (int i=0; i<300; ++i) assert(dequeue_log());
        assert(!mask && log_count == 0);
        history_unit unmatched = {0, warning_type, 0, {0, 0}};
        enqueue_log(&unmatched);
        assert(dequeue_log());
        assert(!dequeue_log());
        finish();
    }
    return 0;
}
'''


def section(file, start, end):
    text = (ROOT / 'USER' / file).read_text(encoding='gbk')
    i = text.index(start)
    return text[i:text.index(end, i)]


def firmware():
    store = 'swgLIB/swgStore/swgStore'
    uart = 'STM32/McuHal/swgMcu/swgUart.c'
    source = [
        section('STM32/McuHal/swgEvtProc/swgEvtProc.h', '#define Extern_ID_num', '\n\n'),
        STUBS,
        section(store+'.h', '#define HISTORY_DATA_LEN', 'typedef struct {'),
        section(store+'.h', '\n#define warning_type', '\n\n'),
        section(uart, 'static uint8_t printer_pending;', 'uint8_t UART5_DMA_TX_Completed(')
            .replace('(uint32_t)tx', '(uintptr_t)tx'),
        section('swgLIB/swgTime/swgTime.c', 'void print_current_time(', 'void print_current_time_1('),
        section('STM32/Main/LED_KEY_BOARD/led_key.c', 'static void DMA_print_unit(', '#endif'),
        section(store+'.c', '#define LOG_QUEUE_SIZE', 'void print_history('),
        MAIN,
    ]
    return '\n'.join(source).encode()


def verify(data, setup):
    recovery = b'A' + b''.join(setup + bytes([c]) for c in b'CDEF')
    assert data.startswith(recovery)
    text = data[len(recovery):]
    for n in (50, 0, 1, 199, 199):
        assert text.startswith(setup)
        end = '=========设备自检结束===========\n'.encode('gbk')
        ticket, text = text[len(setup):].split(end, 1)
        lines = ticket.decode('gbk').splitlines()
        assert lines[1:3] == ['=========自检开始===========', '当前时间: 2026/9/8 10:14:56']
        ids = lines[lines.index('在线模块ID: ')+1:]
        ids = ids[:ids.index('-'*28)]
        assert all(len(row.encode('gbk')) <= 28 for row in ids)
        assert all(not row.startswith('号') and not row[-1:].isdigit() for row in ids)
        assert ''.join(ids) == (
            '探测器: ' + ''.join(f' {i}号' for i in range(1, n+1)) +
            '分区控制器: ' + ''.join(f' {i}号' for i in range(min(n, 40))))
        assert b'\0' not in ticket and b'\x1b' not in ticket
    logs = ''.join(f'当前时间2026/9/8 10:14:56\n{i%200}号输出开启\n' for i in range(300))
    assert text == (setup + logs.encode('gbk') + b'\n\n') * 2


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for mode in (0, 1):
        exe = f'printer-{mode}.exe'
        subprocess.run(['gcc', '-std=c99', '-O2', '-Wall', '-Werror', '-fexec-charset=GBK',
                        f'-DPRINTER_USE_ESC_POS={mode}', '-x', 'c', '-', '-o', exe],
                       input=firmware(), cwd=OUT, check=True)
        result = subprocess.check_output([str(OUT / exe)], timeout=10)
        verify(result, SETUP if mode else b'')
        print(f'PASS PRINTER_USE_ESC_POS={mode}, 5 self-checks, 600 records, {len(result)} bytes')
