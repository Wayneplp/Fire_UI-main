#include "swgGlobals.h"

/* Private typedef -----------------------------------------------------------*/
enum { r0, r1, r2, r3, r12, lr, pc, psr};

/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
extern __IO uint16_t ADC_InjectedConvertedValueTab[32];
uint32_t Index = 0;

/* Private function prototypes -----------------------------------------------*/
void Hard_Fault_Handler(uint32_t stack[]);

/* Private functions ---------------------------------------------------------*/

static void printUsageErrorMsg(uint32_t CFSRValue)
{
    ptn1("Usage fault: \r\n");
    CFSRValue >>= 16; // right shift to lsb

    if((CFSRValue & (1<<9)) != 0) {
        ptn1("Divide by zero \r\n");
    }
    if((CFSRValue & (1<<8)) != 0) {
        ptn1("Unaligned access \r\n");
    }
}

static void printBusFaultErrorMsg(uint32_t CFSRValue)
{
    ptn1("Bus fault: \r\n");
    CFSRValue = ((CFSRValue & 0x0000FF00) >> 8); // mask and right shift to lsb
}

static void printMemoryManagementErrorMsg(uint32_t CFSRValue)
{
    ptn1("Memory Management fault: \r\n");
    CFSRValue &= 0x000000FF; // mask just mem faults
}

static void stackDump(uint32_t stack[])
{
    static char msg[80];

	while(1)
	{
	    sprintf(msg, "R0 = 0x%08x\r\n", stack[r0]); ptn1(msg);
	    sprintf(msg, "R1 = 0x%08x\r\n", stack[r1]); ptn1(msg);
	    sprintf(msg, "R2 = 0x%08x\r\n", stack[r2]); ptn1(msg);
	    sprintf(msg, "R3 = 0x%08x\r\n", stack[r3]); ptn1(msg);
	    sprintf(msg, "R12 = 0x%08x\r\n", stack[r12]); ptn1(msg);
	    sprintf(msg, "LR = 0x%08x\r\n", stack[lr]); ptn1(msg);
	    sprintf(msg, "PC = 0x%08x\r\n", stack[pc]); ptn1(msg);
	    sprintf(msg, "PSR = 0x%08x\r\n", stack[psr]); ptn1(msg);
		LAMP_TOG;
		swgDelay1ms(50);
	}
}

void Hard_Fault_Handler(uint32_t stack[])
{
    static char msg[80];
    //if((CoreDebug->DHCSR & 0x01) != 0) {
        ptn1("\r\nIn Hard Fault Handler\r\n");
        sprintf(msg, "SCB->HFSR = 0x%08x\r\n", SCB->HFSR);
        ptn1(msg);
        if ((SCB->HFSR & (1 << 30)) != 0) {
             ptn1("Forced Hard Fault\r\n");
            sprintf(msg, "SCB->CFSR = 0x%08x\r\n", SCB->CFSR );
            ptn1(msg);
            if((SCB->CFSR & 0xFFFF0000) != 0) {
                printUsageErrorMsg(SCB->CFSR);
             }
            if((SCB->CFSR & 0xFF00) != 0) {
                printBusFaultErrorMsg(SCB->CFSR);
            }
            if((SCB->CFSR & 0xFF) != 0) {
                printMemoryManagementErrorMsg(SCB->CFSR);
            }
        }
        stackDump(stack);
         __ASM volatile("BKPT #01");
    //}
    while(1);
}


__ASM void HardFault_Handler_a(void)
{
    IMPORT Hard_Fault_Handler

    TST lr, #4
    ITE EQ
    MRSEQ r0, MSP
    MRSNE r0, PSP
    B Hard_Fault_Handler
}

/**
* @brief This function handles Hard Fault exception.
* @param None
* @retval None
*/
void HardFault_Handler(void)
{
    /* Go to infinite loop when Hard Fault exception occurs */
    HardFault_Handler_a();
}
