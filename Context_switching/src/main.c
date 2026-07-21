#include <stdint.h>
#include "os.h"

#define SCB_SHPR3     (*(volatile uint32_t *)0xE000ED20UL)  /* system handler priority register 3 */
#define ICSR          (*(volatile uint32_t *)0xE000ED04UL)  /* interrupt control and state register */
#define PENDSVSET     (1UL << 28)                            /* bit that requests PendSV exception */

#define STACK_SIZE    256U

static uint32_t task1_stack[STACK_SIZE];
static uint32_t task2_stack[STACK_SIZE];

os_tcb_t task1_tcb;
os_tcb_t task2_tcb;

os_tcb_t *current_tcb = 0;

/* Distinguishable per-task state, inspectable in GDB without any hardware. */
volatile uint32_t task1_run_count = 0;
volatile uint32_t task2_run_count = 0;

static void delay(volatile uint32_t count)
{
    while (count--) {
    }
}

static void os_yield(void)
{
    ICSR = PENDSVSET;
    __asm volatile ("dsb");
    __asm volatile ("isb");
}

void task1_handler(void)
{
    while (1) {
        task1_run_count++;
        delay(500000);
        os_yield();
    }
}

void task2_handler(void)
{
    while (1) {
        task2_run_count++;
        delay(200000);
        os_yield();
    }
}

void os_task_stack_init(os_tcb_t *tcb, uint32_t *stack_base, uint32_t size, void (*task_entry)(void))
{
    uint32_t *sp = &stack_base[size];

    /* Hardware-stacked frame: xPSR, PC, LR, R12, R3, R2, R1, R0. */
    *(--sp) = 0x01000000UL;          /* xPSR: Thumb bit set */
    *(--sp) = (uint32_t)task_entry;  /* PC */
    *(--sp) = 0xFFFFFFFDUL;          /* LR / EXC_RETURN */
    *(--sp) = 0x12121212UL;          /* R12 */
    *(--sp) = 0x03030303UL;          /* R3 */
    *(--sp) = 0x02020202UL;          /* R2 */
    *(--sp) = 0x01010101UL;          /* R1 */
    *(--sp) = 0x00000000UL;          /* R0 */

    /* Software-saved frame: R4-R11, restored by PendSV_Handler. */
    *(--sp) = 0x11111111UL;          /* R11 */
    *(--sp) = 0x10101010UL;          /* R10 */
    *(--sp) = 0x09090909UL;          /* R9 */
    *(--sp) = 0x08080808UL;          /* R8 */
    *(--sp) = 0x07070707UL;          /* R7 */
    *(--sp) = 0x06060606UL;          /* R6 */
    *(--sp) = 0x05050505UL;          /* R5 */
    *(--sp) = 0x04040404UL;          /* R4 */

    tcb->sp = sp;
    tcb->state = TASK_STATE_READY;
    tcb->priority = 0;
    tcb->timeout = 0;
    tcb->next = 0;
}

void os_select_next_task(void)
{
    if (current_tcb->next != 0) {
        current_tcb = current_tcb->next;
    }
}

void SystemInit(void)
{
}

int main(void)
{
    os_task_stack_init(&task1_tcb, task1_stack, STACK_SIZE, task1_handler);
    os_task_stack_init(&task2_tcb, task2_stack, STACK_SIZE, task2_handler);

    task1_tcb.next = &task2_tcb;
    task2_tcb.next = &task1_tcb;

    current_tcb = &task2_tcb;  /* First PendSV selection moves to task1. */

    /* PendSV = lowest exception priority (SHPR3 bits [23:16] = PRI_14). */
    SCB_SHPR3 = (SCB_SHPR3 & ~(0xFFUL << 16)) | (0xFFUL << 16);

    os_yield();

    while (1) {
    }
}
