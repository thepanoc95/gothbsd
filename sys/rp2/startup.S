/*
 * Startup code for ARM Cortex-M0+ (RP2040 / Raspberry Pi Pico W).
 *
 * Vector table, reset handler (copy .data, zero .bss, call main) and
 * weak default exception handlers.
 */
.syntax unified
.cpu cortex-m0plus
.thumb

.extern _sidata
.extern _sdata
.extern _edata
.extern _sbss
.extern _ebss
.extern _estack
.extern main

/* ------------------------------------------------------------------ */
/* Vector table                                                        */
/* ------------------------------------------------------------------ */
.section .isr_vector, "a", %progbits
.align 2
.type g_pfnVectors, %object

g_pfnVectors:
    .word _estack                    /* Initial stack pointer          */
    .word Reset_Handler              /* Reset handler                 */
    .word NMI_Handler                /* NMI handler                   */
    .word HardFault_Handler          /* Hard fault handler            */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word SVC_Handler                /* SVCall handler                */
    .word 0                          /* Reserved                      */
    .word 0                          /* Reserved                      */
    .word PendSV_Handler             /* PendSV handler                */
    .word SysTick_Handler            /* SysTick handler               */
    /* External interrupts (RP2040 has 26 IRQs, pad to 32). */
    .rept 32
    .word Default_Handler
    .endr
.size g_pfnVectors, .-g_pfnVectors

/* ------------------------------------------------------------------ */
/* Reset handler                                                      */
/* ------------------------------------------------------------------ */
.section .text.Reset_Handler, "ax", %progbits
.weak Reset_Handler
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
    ldr r0, =_estack
    mov sp, r0

    /* Copy .data from flash to SRAM. */
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
    b 1f
0:
    ldr r3, [r2]
    str r3, [r0]
    adds r0, r0, #4
    adds r2, r2, #4
1:
    cmp r0, r1
    bcc 0b

    /* Zero .bss. */
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r3, #0
    b 1f
0:
    str r3, [r0]
    adds r0, r0, #4
1:
    cmp r0, r1
    bcc 0b

    bl main

hang:
    b hang

/* ------------------------------------------------------------------ */
/* Default exception handlers (weak, overridable)                      */
/* ------------------------------------------------------------------ */
.macro weak_handler name
.thumb_func
.weak \name
.type \name, %function
\name:
    b .
.endm

weak_handler NMI_Handler
weak_handler HardFault_Handler
weak_handler SVC_Handler
weak_handler PendSV_Handler
weak_handler SysTick_Handler
weak_handler Default_Handler
