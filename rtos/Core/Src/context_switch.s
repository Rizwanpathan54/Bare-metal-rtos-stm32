.syntax unified
.cpu cortex-m4
.fpu fpv4-sp-d16
.thumb

.global PendSV_Handler
.global os_start_first_task
.extern current_tcb
.extern os_select_next_task

.section .text
.thumb_func

PendSV_Handler:
    CPSID   I

    MOVS    R2, #0
    MRS     R0, PSP
    CBNZ    R0, save_context

    MOVS    R2, #1
    B       save_skipped

save_context:
    TST     LR, #0x10
    IT      EQ
    VSTMDBEQ R0!, {S16-S31}

    STMDB   R0!, {R4-R11}

    LDR     R1, =current_tcb
    LDR     R1, [R1]
    STR     R0, [R1]

save_skipped:
    PUSH    {R2, LR}
    BL      os_select_next_task
    POP     {R2, LR}

    LDR     R1, =current_tcb
    LDR     R1, [R1]
    LDR     R0, [R1]

    LDMIA   R0!, {R4-R11}

    TST     LR, #0x10
    IT      EQ
    VLDMIAEQ R0!, {S16-S31}

    MSR     PSP, R0

    CMP     R2, #0
    BEQ     return_from_pendsv
    LDR     LR, =0xFFFFFFFD

return_from_pendsv:
    CPSIE   I
    BX      LR

@ -----------------------------------------------------------------
@ os_start_first_task
@ Called once from os_start() to launch the first task directly.
@ Loads current_tcb->sp, restores R4-R11, sets PSP,
@ switches Thread mode to PSP, then branches to the task entry.
@ -----------------------------------------------------------------
.thumb_func
os_start_first_task:
    CPSID   I

    @ Load first task SP from current_tcb->sp.
    LDR     R0, =current_tcb
    LDR     R0, [R0]
    LDR     R0, [R0]

    @ Restore software-saved frame R4-R11.
    LDMIA   R0!, {R4-R11}

    @ R0 now points to the fake hardware frame.
    @ Load task PC, consume the fake hardware frame, then branch normally.
    LDR     R1, [R0, #24]
    ADDS    R0, R0, #32
    MSR     PSP, R0

    @ Run task code in Thread mode using PSP.
    MRS     R2, CONTROL
    ORR     R2, R2, #2
    MSR     CONTROL, R2
    ISB

    CPSIE   I
    BX      R1
