/*
 * Kernel setjmp/longjmp for ARM Cortex-M0+.
 *
 * label_t layout (see sys/include/types.h):
 *   val[0..7]  r4-r11
 *   val[8]     lr
 *   val[9]     sp
 *   val[10]    spare
 *
 * This is a functional minimal implementation.  The RetroBSD kernel
 * longjmp() also takes the address of the target user area (uaddr); that
 * argument is ignored here because stack switching and user-area mapping
 * are not implemented yet.
 *
 * Only Thumb-1 instructions are used: LDM/STM bases and register lists
 * are limited to r0-r7 on Cortex-M0+.
 */
.syntax unified
.cpu cortex-m0plus
.thumb

.text

/* int setjmp(label_t *env); */
.thumb_func
.globl setjmp
.type setjmp, %function
setjmp:
    stmia   r0!, {r4-r7}
    mov     r1, r8
    mov     r2, r9
    mov     r3, r10
    stmia   r0!, {r1-r3}
    mov     r1, r11
    stmia   r0!, {r1}
    mov     r1, lr
    mov     r2, sp
    stmia   r0!, {r1, r2}
    movs    r0, #0
    bx      lr
.size setjmp, .-setjmp

/* void longjmp(size_t uaddr, label_t *env); */
.thumb_func
.globl longjmp
.type longjmp, %function
longjmp:
    mov     r0, r1              /* r0 = env (low-register base) */
    ldmia   r0!, {r4-r7}        /* r4-r7 */
    ldmia   r0!, {r1-r3}        /* r8-r10 */
    mov     r8, r1
    mov     r9, r2
    mov     r10, r3
    ldmia   r0!, {r1}           /* r11 */
    mov     r11, r1
    ldmia   r0!, {r1, r2}       /* lr, sp */
    mov     lr, r1
    mov     sp, r2
    movs    r0, #1
    bx      lr
.size longjmp, .-longjmp
