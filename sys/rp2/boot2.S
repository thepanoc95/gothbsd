/*
 * RP2040 second-stage boot block.
 *
 * The boot ROM jumps to 0x10000000, where it expects a 256-byte boot2
 * block whose last word is a CRC (the ROM, and the QEMU raspi-pico
 * machine, compute it themselves).  All this block has to do here is
 * point the vector table at the kernel, which the linker places at
 * 0x10000100, and branch to its reset handler.
 *
 * This is a plain XIP boot stub: it does not reprogram the SSI/QSPI
 * interface the way the pico-sdk boot2_w25q080 does, since the boot ROM
 * leaves flash readable in the mode this kernel boots in.
 */
.syntax unified
.cpu cortex-m0plus
.thumb

.extern Reset_Handler

.section .boot2, "ax"
.align 2
.thumb_func
.globl boot2
boot2:
    ldr     r0, =0x10000100         /* kernel vector table            */
    ldr     r1, [r0]                /* initial stack pointer          */
    mov     sp, r1
    ldr     r2, =0xe000ed08         /* SCB->VTOR                      */
    str     r0, [r2]
    ldr     r3, =Reset_Handler
    bx      r3
.size boot2, . - boot2
