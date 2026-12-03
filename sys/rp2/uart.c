#include <sys/param.h>
#include <sys/conf.h>
#include <sys/systm.h>
#include <machine/uart.h>

#define UART0_BASE  0x40034000

#define UARTDR      (*(volatile unsigned *)(UART0_BASE + 0x00))
#define UARTRSR     (*(volatile unsigned *)(UART0_BASE + 0x04))
#define UARTFR      (*(volatile unsigned *)(UART0_BASE + 0x18))
#define UARTIBRD    (*(volatile unsigned *)(UART0_BASE + 0x24))
#define UARTFBRD    (*(volatile unsigned *)(UART0_BASE + 0x28))
#define UARTLCR_H   (*(volatile unsigned *)(UART0_BASE + 0x2C))
#define UARTCR      (*(volatile unsigned *)(UART0_BASE + 0x30))
#define UARTIMSC    (*(volatile unsigned *)(UART0_BASE + 0x38))
#define UARTICR     (*(volatile unsigned *)(UART0_BASE + 0x44))

#define GPIO0_CTRL  (*(volatile unsigned *)(0x40014000 + 0x004))
#define GPIO1_CTRL  (*(volatile unsigned *)(0x40014000 + 0x00C))

#define IO_BANK0_BASE 0x40014000

#ifndef UART_BAUD
#define UART_BAUD 115200
#endif

/* RP2040 default peripheral clock: 125 MHz. */
#define UART_CLK 125000000

void uartinit(int unit)
{
    (void)unit;

    /* Route GPIO0 -> UART0 TX, GPIO1 -> UART0 RX (function select 2). */
    GPIO0_CTRL = 2;
    GPIO1_CTRL = 2;

    /* Disable UART while configuring. */
    UARTCR = 0;

    /* Clear interrupts. */
    UARTICR = 0x7FF;

    /* Baud rate: IBRD/FBRD for 16x oversampling. */
    unsigned div = (UART_CLK * 4) / UART_BAUD; /* 64 * (clk/(16*baud)) scaled */
    /* Actually compute IBRD = clk/(16*baud), FBRD = fractional*64 */
    unsigned ibrd = UART_CLK / (16 * UART_BAUD);
    unsigned rem = UART_CLK % (16 * UART_BAUD);
    unsigned fbrd = (rem * 64 + (16 * UART_BAUD) / 2) / (16 * UART_BAUD);
    (void)div;
    UARTIBRD = ibrd;
    UARTFBRD = fbrd;

    /* 8 bits, no parity, 1 stop, FIFOs enabled. */
    UARTLCR_H = (3 << 5) | (1 << 4);

    /* Enable UART, TX and RX. */
    UARTCR = (1 << 0) | (1 << 8) | (1 << 9);

    /* Drain any stale RX. */
    while (!(UARTFR & (1 << 4)))
        (void)UARTDR;
}

void uartputc(int unit, char c)
{
    (void)unit;
    while (UARTFR & (1 << 3))   /* TXFF: wait until not full */
        ;
    UARTDR = (unsigned char)c;
}

int uartgetc(int unit)
{
    (void)unit;
    if (UARTFR & (1 << 4))      /* RXFE: empty */
        return -1;
    return (int)(UARTDR & 0xFF);
}

int uartrcv(int unit)
{
    (void)unit;
    return !(UARTFR & (1 << 4));
}

void uartflush(int unit)
{
    (void)unit;
}
