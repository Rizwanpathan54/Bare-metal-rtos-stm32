/*
 * main.c — single entry point of the merged bare-metal RTOS
 *
 * Boot path:
 *   Reset_Handler (Startup/startup_stm32l432kcux.s)
 *     -> SystemInit()          (below, deliberately empty: MSI 4 MHz default)
 *     -> main()
 *          trace_init()        Lab 6 trace buffer + Lab 3 UART via BSP
 *          os_task_stack_init  Lab 4 TCB + fake exception frame, x3
 *          os_ready_queue_add  Lab 6 priority bitmap / ready queues
 *          os_start()          Lab 6 kernel launch, Lab 8 bsp_* hardware init
 *               -> os_select_next_task()   scheduler picks highest ready
 *               -> os_start_first_task()   Lab 5 assembly, first launch on PSP
 *
 * From then on SysTick_Handler (os.c) drives time and PendSV_Handler
 * (context_switch.s) performs every switch.
 */

#include <stdint.h>
#include "os.h"
#include "osal.h"
#include "task.h"
#include "trace.h"
#include "sem.h"
#include "producer_consumer.h"

#define STACK_SIZE  256u

static uint32_t  stack_high  [STACK_SIZE];
static uint32_t  stack_medium[STACK_SIZE];
static uint32_t  stack_low   [STACK_SIZE];
static uint32_t  stack_producer[STACK_SIZE];
static uint32_t  stack_consumer[STACK_SIZE];

static os_tcb_t  tcb_producer;
static os_tcb_t  tcb_consumer;
static os_tcb_t  tcb_high;   //creates task control block for high task,stores info about task
static os_tcb_t  tcb_medium;
static os_tcb_t  tcb_low;

void SystemInit(void){ }

int main(void)
{
    trace_init();    //initializes trace buffer,trace index,dropped event counter, and the UART

    os_task_stack_init(&tcb_high,   stack_high,   STACK_SIZE, task_high); //prepares stack
    os_task_stack_init(&tcb_medium, stack_medium, STACK_SIZE, task_medium);
    os_task_stack_init(&tcb_low,    stack_low,    STACK_SIZE, task_low);
    os_task_stack_init(&tcb_producer, stack_producer, STACK_SIZE, producer_task);
    os_task_stack_init(&tcb_consumer, stack_consumer, STACK_SIZE, consumer_task);
    /* Fixed-priority/RMS assignment: higher number = higher priority. */
    tcb_high.priority   = 2u;   /* T = 4 s  */     //highest priority
    tcb_medium.priority = 1u;   /* T = 9 s  */
    tcb_low.priority    = 0u;   /* T = 15 s */
    tcb_producer.priority = 4u;
    tcb_consumer.priority = 3u;

    os_ready_queue_add(&tcb_low); //add low to ready queue
    os_ready_queue_add(&tcb_medium);
    os_ready_queue_add(&tcb_high);
    os_ready_queue_add(&tcb_consumer);
    os_ready_queue_add(&tcb_producer);

    os_start(); //core of rtos

    while (1) { }
}
