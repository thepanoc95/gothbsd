/*
 * Console driver for ARM (RP2040).
 *
 * Routes the kernel console to UART0 or, when CONSOLE_USB is selected,
 * to the TinyUSB CDC-ACM port.
 */
#include <sys/param.h>
#include <sys/conf.h>
#include <sys/user.h>
#include <sys/ioctl.h>
#include <sys/tty.h>
#include <sys/systm.h>
#include <machine/uart.h>
#include <machine/usb_uart.h>

#if defined(UARTUSB_ENABLED) && CONS_MAJOR == UARTUSB_MAJOR
#define CONSOLE_USB 1
#endif

struct tty cnttys[1];

static int cons_inited;

static void
cons_init(void)
{
    if (cons_inited)
        return;
#ifdef CONSOLE_USB
    usb_uart_init();
#else
    uartinit(CONS_MINOR);
#endif
    cons_inited = 1;
}

int cnopen(dev_t cn, int flag, int mode) { (void)cn; (void)flag; (void)mode; cons_init(); return 0; }
int cnclose(dev_t cn, int flag, int mode) { (void)cn; (void)flag; (void)mode; return 0; }
int cnread(dev_t cn, struct uio *uio, int flag) { (void)cn; (void)uio; (void)flag; return 0; }
int cnwrite(dev_t cn, struct uio *uio, int flag) { (void)cn; (void)uio; (void)flag; return 0; }
int cnselect(dev_t cn, int rw) { (void)cn; (void)rw; return 0; }
int cnioctl(dev_t cn, u_int cmd, caddr_t addr, int flag) { (void)cn; (void)cmd; (void)addr; (void)flag; return 0; }

void
cnputc(char c)
{
    cons_init();
    if (c == '\n')
#ifdef CONSOLE_USB
        usb_uart_putc('\r');
#else
        uartputc(0, '\r');
#endif
#ifdef CONSOLE_USB
    usb_uart_putc(c);
#else
    uartputc(0, c);
#endif
}

/* Non-blocking: nonzero when a character is waiting on the console. */
int
cnischar(void)
{
    cons_init();
#ifdef CONSOLE_USB
    return usb_uart_rcv();
#else
    return uartrcv(0);
#endif
}

int
cngetc(void)
{
    cons_init();
#ifdef CONSOLE_USB
    return usb_uart_getc();
#else
    int ch;
    do {
        ch = uartgetc(0);
    } while (ch < 0);
    return ch;
#endif
}
