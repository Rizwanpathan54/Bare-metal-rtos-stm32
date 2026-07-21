/*
 * os.h
 *
 *  Created on: 11-Jun-2026
 *      Author: RIZWAN PATHAN
 */

#ifndef OS_H_
#define OS_H_


#include<stdint.h>

typedef enum{
	TASK_STATE_READY=0,
	TASK_STATE_BLOCKED,
}os_state_t;


typedef struct os_tcb{
	uint32_t *sp;
	os_state_t  state;
	uint32_t priority;
	uint32_t timeout;
	struct os_tcb *next;

}os_tcb_t;



extern os_tcb_t *current_tcb; //current_tcb is pointer to a tcb structure


void os_task_stack_init(os_tcb_t *tcb,uint32_t *stack_base,uint32_t size,void(*task_entry)(void));  //initializes task stack

void os_select_next_task(void);

#endif
