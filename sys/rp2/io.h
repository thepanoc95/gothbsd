#ifndef _RP2_IO_H_
#define _RP2_IO_H_

/* RP2040 register access helpers */
#define REG32(addr) (*(volatile unsigned *)(addr))

/*
 * Offsets of register values in the saved user context.
 *
 * Placeholder layout: the generic kernel zeroes FRAME_R1..FRAME_R25 and
 * uses FRAME_PC/SP/STATUS when building a new process image.  A real ARM
 * exception entry will need to map the stacked r0-r3/r12/lr/pc/xPSR and
 * the callee-saved r4-r11 into this array.
 */
#define FRAME_R1        0
#define FRAME_R2        1
#define FRAME_R3        2
#define FRAME_R4        3
#define FRAME_R5        4
#define FRAME_R6        5
#define FRAME_R7        6
#define FRAME_R8        7
#define FRAME_R9        8
#define FRAME_R10       9
#define FRAME_R11       10
#define FRAME_R12       11
#define FRAME_R13       12
#define FRAME_R14       13
#define FRAME_R15       14
#define FRAME_R16       15
#define FRAME_R17       16
#define FRAME_R18       17
#define FRAME_R19       18
#define FRAME_R20       19
#define FRAME_R21       20
#define FRAME_R22       21
#define FRAME_R23       22
#define FRAME_R24       23
#define FRAME_R25       24
#define FRAME_GP        25
#define FRAME_SP        26
#define FRAME_FP        27
#define FRAME_RA        28
#define FRAME_LO        29
#define FRAME_HI        30
#define FRAME_STATUS    31
#define FRAME_PC        32
#define FRAME_WORDS     33

/*
 * Placeholder for the MIPS Status.RP bit used to flag a ptrace single-step.
 * Single stepping is not implemented on the ARM port yet.
 */
#define ST_RP           0x02000000u

/* System control */
#define SIO_BASE        0xd0000000
#define PADS_BANK0      0x4001c000
#define IO_BANK0        0x40014000

/* SysTick */
#define SYSTICK_BASE    0xe000e010
#define SYST_CSR        (*(volatile unsigned *)(SYSTICK_BASE + 0x00))
#define SYST_RVR        (*(volatile unsigned *)(SYSTICK_BASE + 0x04))
#define SYST_CVR        (*(volatile unsigned *)(SYSTICK_BASE + 0x08))

#endif
