#ifndef _RP2_IO_H_
#define _RP2_IO_H_

/* RP2040 register access helpers */
#define REG32(addr) (*(volatile unsigned *)(addr))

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
