/*
 * RP2040 PL011-style UART0 driver (GPIO0 TX / GPIO1 RX).
 */
#include <sys/param.h>
#include <sys/conf.h>
#include <sys/systm.h>
#include <machine/uart.h>

#define UART0_BASE  0x40034000

#define UARTDR      (*(volatile unsigned *)(UART0_BASE + 0x00))
#define UARTFR      (*(volatile unsigned *)(UART0_BASE + 0x18))
#define UARTIBRD    (*(volatile unsigned *)(UART0_BASE + 0x24))
#define UARTFBRD    (*(volatile unsigned *)(UART0_BASE + 0x28))
#define UARTLCR_H   (*(volatile unsigned *)(UART0_BASE + 0x2C))
#define UARTCR      (*(volatile unsigned *)(UART0_BASE + 0x30))
#define UARTICR     (*(volatile unsigned *)(UART0_BASE + 0x44))

#define IO_BANK0_GPIO0_CTRL (*(volatile unsigned *)(0x40014000 + 0x004))
#define IO_BANK0_GPIO1_CTRL (*(volatile unsigned *)(0x40014000 + 0x00C))

#define UARTFR_TXFF (1u << 3)
#define UARTFR_RXFE (1u << 4)

#ifndef UART_BAUD
#define UART_BAUD 115200
#endif

/* RP2040 default peripheral clock: 125 MHz. */
#define UART_CLK 125000000

void
uartinit(int unit)
{
    unsigned ibrd, fbrd;

    (void)unit;

    /* Route GPIO0 -> UART0 TX and GPIO1 -> UART0 RX (function 2). */
    IO_BANK0_GPIO0_CTRL = 2;
    IO_BANK0_GPIO1_CTRL = 2;

    UARTCR = 0;                 /* disable while configuring */
    UARTICR = 0x7FF;            /* clear pending interrupts */

    /* 16x oversampling baud divisors. */
    ibrd = UART_CLK / (16 * UART_BAUD);
    fbrd = ((UART_CLK % (16 * UART_BAUD)) * 64 + (16 * UART_BAUD) / 2)
           / (16 * UART_BAUD);
    UARTIBRD = ibrd;
    UARTFBRD = fbrd;

    UARTLCR_H = (3 << 5) | (1 << 4);    /* 8 bits, FIFOs enabled */

    /*
     * Enable UART, TX and RX.  Received bytes are deliberately left in
     * place: characters typed while the kernel was starting up are boot
     * arguments, not stale data to be discarded.
     */
    UARTCR = (1 << 0) | (1 << 8) | (1 << 9);
}

void
uartputc(int unit, char c)
{
    (void)unit;
    while (UARTFR & UARTFR_TXFF)
        ;
    UARTDR = (unsigned char) c;
}

int
uartgetc(int unit)
{
    (void)unit;
    if (UARTFR & UARTFR_RXFE)
        return -1;
    return (int)(UARTDR & 0xFF);
}

int
uartrcv(int unit)
{
    (void)unit;
    return !(UARTFR & UARTFR_RXFE);
}

void
uartflush(int unit)
{
    (void)unit;
}
