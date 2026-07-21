@ context_switch.s - Lab 5: PendSV Context Switcher
@ STM32L432KC Bare-Metal RTOS
@
@ Saves the current task context, calls os_select_next_task(),
@ restores the selected task context, then returns to Thread mode.

.syntax unified
.cpu cortex-m4
.fpu fpv4-sp-d16
.thumb

.global PendSV_Handler
.extern current_tcb
.extern os_select_next_task

.section .text
.thumb_func

PendSV_Handler:
    CPSID   I                   @ Disable interrupts for atomicity

    MOVS    R2, #0       //r2 used as flag       @ R2 = 1 only during the first task launch
    MRS     R0, PSP       //copies PSP to R0     @ Read Process Stack Pointer
    CBNZ    R0, save_context   //compare and Branch if not zero ,First task launch.

    MOVS    R2, #1              @ PSP is 0, so no current task exists yet ,R2=1 ,first launch
    B       save_skipped        //skip saving context switching as there is  no current task

save_context:
    @ Check FPU active state. EXC_RETURN bit 4 = 0 means FP context exists.
    TST     LR, #0x10      //if bit 4 =0 then Floating point registers were used
    IT      EQ
    VSTMDBEQ R0!, {S16-S31}

    @ Save callee-saved integer registers R4-R11.
    STMDB   R0!, {R4-R11}

    @ current_tcb->sp = updated PSP.
    LDR     R1, =current_tcb
    LDR     R1, [R1]
    STR     R0, [R1]

save_skipped:
    @ Select the next task in C while preserving EXC_RETURN and first-launch flag.
    PUSH    {R2, LR}
    BL      os_select_next_task
    POP     {R2, LR}

    @ Load next task stack pointer from current_tcb->sp.
    LDR     R1, =current_tcb
    LDR     R1, [R1]
    LDR     R0, [R1]

    @ Restore callee-saved integer registers R4-R11.
    LDMIA   R0!, {R4-R11}

    @ Restore FPU registers if the interrupted task used them.
    TST     LR, #0x10
    IT      EQ
    VLDMIAEQ R0!, {S16-S31}

    MSR     PSP, R0             @ New task PSP after software frame restore

    CMP     R2, #0
    BEQ     return_from_pendsv
    LDR     LR, =0xFFFFFFFD     @ First launch: return to Thread mode using PSP

return_from_pendsv:
    CPSIE   I
    BX      LR
