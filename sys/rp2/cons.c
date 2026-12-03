#include <sys/param.h>
#include <sys/conf.h>
#include <sys/user.h>
#include <sys/ioctl.h>
#include <sys/tty.h>
#include <sys/systm.h>
#include <machine/uart.h>

static int cons_inited = 0;

int cnopen(dev_t cn, int flag, int mode) { (void)cn; (void)flag; (void)mode; if (!cons_inited) { uartinit(0); cons_inited = 1; } return 0; }
int cnclose(dev_t cn, int flag, int mode) { (void)cn; (void)flag; (void)mode; return 0; }
int cnread(dev_t cn, struct uio *uio, int flag) { (void)cn; (void)uio; (void)flag; return 0; }
int cnwrite(dev_t cn, struct uio *uio, int flag) { (void)cn; (void)uio; (void)flag; return 0; }
int cnselect(dev_t cn, int rw) { (void)cn; (void)rw; return 0; }
int cnioctl(dev_t cn, u_int cmd, caddr_t addr, int flag) { (void)cn; (void)cmd; (void)addr; (void)flag; return 0; }

void cnputc(char c)
{
    if (!cons_inited) { uartinit(0); cons_inited = 1; }
    if (c == '\n')
        uartputc(0, '\r');
    uartputc(0, c);
}

int cngetc(void)
{
    if (!cons_inited) { uartinit(0); cons_inited = 1; }
    int ch;
    do {
        ch = uartgetc(0);
    } while (ch < 0);
    return ch;
}
