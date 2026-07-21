#include<stdint.h>
#include<assert.h>

typedef enum{
	TASK_STATE_READY=0,
	TASK_STATE_RUNNING,
	TASK_STATE_BLOCKED
}os_state_t;

typedef struct os_tcb{
	uint32_t *sp;
	os_state_t state;
	uint32_t priority;
	uint32_t timeout;
	struct os_tcb *next;
}os_tcb_t;

#define STACK_SIZE 256   // 256 words = 1 KB per task stack

// each task gets 1 KB; with a 64 KB SRAM budget this leaves room for
// dozens of tasks alongside kernel/ISR stack and .bss/.data usage —
// generous for simple while(1) task bodies with shallow call depth
uint32_t task1_stack[STACK_SIZE];
uint32_t task2_stack[STACK_SIZE];

os_tcb_t task1_tcb;
os_tcb_t task2_tcb;

void task1_handler(void){while(1){}}
void task2_handler(void){while(1){}}

void os_task_stack_init(os_tcb_t *tcb,uint32_t *stack_base,uint32_t size,void(*task_entry)(void)){
uint32_t *sp=&stack_base[size];
assert(((uint32_t)sp & 0x7)==0);
*(--sp)=0x00000000;
*(--sp)=(uint32_t)task_entry;
*(--sp)=0xFFFFFFFD;
*(--sp)=0x12121212;
*(--sp)=0x03030303;
*(--sp)=0x02020202;
*(--sp)=0x01010101;
*(--sp)=0x00000000;
*(--sp)=0x11111111;
*(--sp)=0x10101010;
*(--sp)=0x09090909;
*(--sp)=0x08080808;
*(--sp)=0x07070707;
*(--sp)=0x06060606;
*(--sp)=0x05050505;
*(--sp)=0x04040404;
tcb->sp=sp;
tcb->state=TASK_STATE_READY;
tcb->priority=0;
tcb->timeout=0;
tcb->next=0;
}

int main(){
os_task_stack_init(&task1_tcb,task1_stack,STACK_SIZE,task1_handler);
os_task_stack_init(&task2_tcb,task2_stack,STACK_SIZE,task2_handler);
while(1){}
}
