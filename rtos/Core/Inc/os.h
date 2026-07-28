#ifndef OS_H_
#define OS_H_  //include guard -says if os.h has already been defined,dont include this file again

#include <stdint.h>

typedef enum {         //task states
    TASK_STATE_READY   = 0,
    TASK_STATE_RUNNING = 1,
    TASK_STATE_BLOCKED = 2,
} os_state_t;

typedef struct os_tcb {
    uint32_t           *sp; //stack pointer
    os_state_t          state;
    uint32_t            priority;
    uint32_t            timeout;
    struct os_tcb      *next;
} os_tcb_t;

#define OS_MAX_PRIORITY  32u      //max priorities as bitmap is 32bit
#define OS_MAX_TASKS      8u      //max tasks

extern volatile uint32_t  ready_bitmap;
extern volatile uint32_t  os_tick_count;  //global tick counter ,every 1ms os_tick_count++
extern volatile uint32_t  os_idle_count;   //idle counter
extern os_tcb_t          *ready_queues[OS_MAX_PRIORITY]; //creates 32 ready queues
extern os_tcb_t          *current_tcb; //points to current running task

void     os_task_stack_init(os_tcb_t *tcb, uint32_t *stack_base,
                             uint32_t size, void (*task_entry)(void));
void     os_ready_queue_add(os_tcb_t *tcb);
void     os_select_next_task(void);
void     os_delay(uint32_t ticks);
void     os_delay_until(uint32_t wake_tick);
uint32_t os_time_ms(void);
uint32_t os_cpu_load(void);
void     os_start(void);
void os_ready_queue_remove(os_tcb_t *tcb);
#endif /* OS_H_ */


