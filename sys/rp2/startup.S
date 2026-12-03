/*
 * Startup code for ARM Cortex-M0+ (RP2040 / Raspberry Pi Pico W).
 *
 * Provides the initial vector table, reset handler (copy .data, zero .bss,
 * call main), and default exception handlers.
 */
.syntax unified
.cpu cortex-m0plus
.thumb

/* Provided by linker script */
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
.type g_pfnVectors, %object
.size g_pfnVectors, .-g_pfnVectors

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
    /* External interrupts (RP2040 has 32 IRQs) */
    .rept 32
    .word Default_Handler
    .endr

/* ------------------------------------------------------------------ */
/* Reset handler                                                      */
/* ------------------------------------------------------------------ */
.section .text.Reset_Handler
.weak Reset_Handler
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
    /* Set up stack pointer (already loaded by hardware, but be safe) */
    ldr r0, =_estack
    mov sp, r0

    /* Copy .data from flash to SRAM */
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
    movs r3, #0
    b loop_copy_data_test

loop_copy_data:
    ldr r4, [r2, r3]
    str r4, [r0, r3]
    adds r3, r3, #4

loop_copy_data_test:
    adds r4, r0, r3
    cmp r4, r1
    bcc loop_copy_data

    /* Zero .bss */
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
    b loop_zero_bss_test

loop_zero_bss:
    str r2, [r0]
    adds r0, r0, #4

loop_zero_bss_test:
    cmp r0, r1
    bcc loop_zero_bss

    /* Call main() */
    bl main

    /* If main returns, loop forever */
hang:
    b hang

/* ------------------------------------------------------------------ */
/* Default exception handlers (weak, overridable)                      */
/* ------------------------------------------------------------------ */
.thumb_func
.weak NMI_Handler
.type NMI_Handler, %function
NMI_Handler:
    b .

.thumb_func
.weak HardFault_Handler
.type HardFault_Handler, %function
HardFault_Handler:
    b .

.thumb_func
.weak SVC_Handler
.type SVC_Handler, %function
SVC_Handler:
    b .

.thumb_func
.weak PendSV_Handler
.type PendSV_Handler, %function
PendSV_Handler:
    b .

.thumb_func
.weak SysTick_Handler
.type SysTick_Handler, %function
SysTick_Handler:
    b .

.thumb_func
.weak Default_Handler
.type Default_Handler, %function
Default_Handler:
    b .
