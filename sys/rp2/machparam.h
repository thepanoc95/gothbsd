/*
 * Machine dependent constants for ARM Cortex-M0+ (RP2040).
 *
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.
 */
#ifndef ENDIAN

#define LITTLE          1234
#define BIG             4321
#define PDP             3412
#define ENDIAN          LITTLE

#define MAXSLP          20

#ifndef HZ
#define HZ              100
#endif

#ifndef NBUF
#define NBUF            10
#endif
#ifndef MAXUSERS
#define MAXUSERS        1
#endif
#ifndef NPROC
#define NPROC           10
#endif
#ifndef NINODE
#define NINODE          24
#endif
#ifndef NFILE
#define NFILE           24
#endif
#define NNAMECACHE      (NINODE * 11/10)
#define NCALL           (16 + 2 * MAXUSERS)
#define NCLIST          32
#ifndef SMAPSIZ
#define SMAPSIZ         NPROC
#endif

#define DEV_BSIZE       1024
#define DEV_BSHIFT      10
#define DEV_BMASK       (DEV_BSIZE-1)

#define btod(x)         (((x) + DEV_BSIZE-1) >> DEV_BSHIFT)

/*
 * Machine name reported by the system.  Ports name themselves
 * <arch>/GothBSD: ARM/GothBSD here, PIC32/GothBSD on the MIPS boards,
 * and GothBSD86 for the x86 port.
 */
#define MACHINE_NAME            "ARM/GothBSD"

/*
 * RP2040 memory map: 2 MB flash (XIP), 264 KB SRAM.
 */
#define FLASH_SIZE              (2*1024*1024)
#define DATA_SIZE               (264*1024)

#define KERNEL_FLASH_SIZE       (1024*1024)

#define KERNEL_FLASH_START      0x10000000
#define USER_FLASH_START        (KERNEL_FLASH_START + KERNEL_FLASH_SIZE)
#define USER_FLASH_END          (KERNEL_FLASH_START + FLASH_SIZE)

#define KERNEL_DATA_START       0x20000000
#define KERNEL_DATA_SIZE        (32*1024)
#define KERNEL_DATA_END         (KERNEL_DATA_START + KERNEL_DATA_SIZE)

#define USER_DATA_START         (KERNEL_DATA_START + KERNEL_DATA_SIZE)
#define USER_DATA_END           (KERNEL_DATA_START + DATA_SIZE)

#define stacktop(siz)           (USER_DATA_END)
#define stackbas(siz)           (USER_DATA_END-(siz))

#define USIZE           3072
#define SSIZE           2048

#if !defined(UCB_METER) && !defined(NO_UCB_METER)
#define UCB_METER
#endif

#ifdef KERNEL
#include "machine/io.h"

#define USERMODE(ps)    (1)
#define BASEPRI(ps)     (1)

/* ARM Cortex-M0+ interrupt control via PRIMASK */
static inline int m0_intr_disable(void) { int x; __asm volatile("mrs %0, primask" : "=r"(x)); __asm volatile("cpsid i"); return x; }
static inline int m0_intr_enable(void) { __asm volatile("cpsie i"); return 0; }
static inline void m0_intr_restore(int x) { __asm volatile("msr primask, %0" :: "r"(x)); }

#define splbio()        m0_intr_disable()
#define spltty()        m0_intr_disable()
#define splclock()      m0_intr_disable()
#define splhigh()       m0_intr_disable()
#define splnet()        m0_intr_disable()
#define splsoftclock()  m0_intr_disable()
#define spl0()          m0_intr_enable()
#define splx(s)         m0_intr_restore(s)

#define noop()          __asm volatile("nop")

void idle(void);
void udelay(unsigned usec);
void clkstart(void);

#define LED_MISC4       0x80
#define LED_MISC3       0x40
#define LED_MISC2       0x20
#define LED_MISC1       0x10
#define LED_TTY         0x08
#define LED_SWAP        0x04
#define LED_DISK        0x02
#define LED_KERNEL      0x01

void led_control(int mask, int on);

extern int cpu_pins;

#endif /* KERNEL */

#endif /* ENDIAN */
