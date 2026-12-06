/*
 * Machine dependent startup code for ARM Cortex-M0+ (RP2040).
 */
#include <sys/param.h>
#include <sys/dir.h>
#include <sys/inode.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/map.h>
#include <sys/buf.h>
#include <sys/file.h>
#include <sys/clist.h>
#include <sys/callout.h>
#include <sys/reboot.h>
#include <sys/msgbuf.h>
#include <sys/namei.h>
#include <sys/mount.h>
#include <sys/systm.h>
#include <sys/kconfig.h>
#include <sys/tty.h>
#include <machine/uart.h>
#include <machine/usb_uart.h>
#include <machine/bootargs.h>

int     hz = HZ;
int     usechz = (1000000L + HZ - 1) / HZ;
#ifdef TIMEZONE
struct  timezone tz = { TIMEZONE, DST };
#else
struct  timezone tz = { 8*60, 1 };
#endif
int     nproc = NPROC;

struct  namecache namecache [NNAMECACHE];
char    bufdata [NBUF * MAXBSIZE];
struct  inode inode [NINODE];
struct  callout callout [NCALL];
struct  mount mount [NMOUNT];
struct  buf buf [NBUF], bfreelist [BQUEUES];
struct  bufhd bufhash [BUFHSZ];
struct  cblock cfree [NCLIST];
struct  proc proc [NPROC];
struct  file file [NFILE];

#ifdef  PERMANENTLY_INSECURE
int securelevel = -1;
#else
int securelevel = 0;
#endif

struct mapent   swapent[SMAPSIZ];
struct map  swapmap[1] = {
    { swapent,
      &swapent[SMAPSIZ],
      "swapmap" },
};

int waittime = -1;

/* Bootstrap init program image; empty until the ARM userland exists. */
const char icode[] = { 0 };
const char icodeend[] = { 0 };
const char initflags[] = { 0 };

int cpu_pins;

static int
nodump(dev_t dev)
{
    printf("\ndumping to dev %o off %D: not implemented\n", dumpdev, dumplo);
    return 0;
}

int (*dump)(dev_t) = nodump;

dev_t   pipedev;
daddr_t dumplo = (daddr_t) 1024;

void
startup()
{
    /* Early console init (BSS/data already handled in startup.S). */
#if CONS_MAJOR == UART_MAJOR
    uartinit(CONS_MINOR);
#elif CONS_MAJOR == UARTUSB_MAJOR
    usb_uart_init();
#endif
    /*
     * Pick up a boot command line before anything else is printed:
     * holding a key on the console for a moment opens the prompt.
     */
    bootargs_init();

    printf("GothBSD/ARM (RP2040) booting...\n");
    if (bootargs[0] != '\0')
        printf("boot-args: %s\n", bootargs);

    /* RP2040 SRAM size in bytes. */
    physmem = DATA_SIZE;

    boothowto = bootargs_boothowto();
}

static void cpuidentify()
{
    printf("cpu: RP2040 (ARM Cortex-M0+) %u MHz\n", CPU_KHZ/1000);
}

void kconfig()
{
    cpuidentify();
    /* Device probing is board-specific; left as no-op for now. */
}

void
idle()
{
    noproc = 1;
    int x = spl0();
    __asm volatile ("wfi");
    splx(x);
}

void
boot(dev_t dev, int howto)
{
    if ((howto & RB_NOSYNC) == 0 && waittime < 0 && bfreelist[0].b_forw) {
        register struct fs *fp;
        register struct buf *bp;
        int iter, nbusy;

        fp = getfs(rootdev);
        if (fp)
            fp->fs_fmod = 1;
        waittime = 0;
        printf("syncing disks... ");
        (void) splnet();
        sync();
        for (iter = 0; iter < 20; iter++) {
            nbusy = 0;
            for (bp = &buf[NBUF]; --bp >= buf; )
                if (bp->b_flags & B_BUSY)
                    nbusy++;
            if (nbusy == 0)
                break;
            printf("%d ", nbusy);
            udelay(40000L * iter);
        }
        printf("done\n");
    }
    (void) splhigh();
    if (! (howto & RB_HALT)) {
        /* Reset via AIRCR SYSRESETREQ */
        *(volatile unsigned *)0xe000ed0c = 0x05fa0004;
    }
    printf("halted\n");
    for (;;) {
        __asm volatile ("wfi");
    }
}

void
udelay(u_int usec)
{
    /* Rough busy-wait; about four cycles per loop at 125 MHz. */
    volatile unsigned n = usec * (CPU_KHZ / 4000 + 1);
    while (n--)
        ;
}

void led_control(int mask, int on)
{
    (void)mask; (void)on;
}

int ffs(u_long i)
{
    if (i != 0)
        i = 32 - __builtin_clz(i & -i);
    return i;
}

int
copystr(caddr_t src, caddr_t dest, u_int maxlength, u_int *lencopied)
{
    caddr_t dest0 = dest;
    int error = ENOENT;
    if (maxlength != 0) {
        while ((*dest++ = *src++) != '\0') {
            if (--maxlength == 0) {
                goto done;
            }
        }
        error = 0;
    }
done:
    if (lencopied != 0)
        *lencopied = dest - dest0;
    return error;
}

size_t strlen(const char *s)
{
    const char *s0 = s;
    while (*s++ != '\0') ;
    return s - s0 - 1;
}

int baduaddr(caddr_t addr)
{
    if (addr >= (caddr_t) USER_FLASH_START && addr < (caddr_t) USER_FLASH_END)
        return 0;
    if (addr >= (caddr_t) USER_DATA_START && addr < (caddr_t) USER_DATA_END)
        return 0;
    return 1;
}

int badkaddr(caddr_t addr)
{
    if (addr >= (caddr_t) KERNEL_DATA_START && addr < (caddr_t) KERNEL_DATA_END)
        return 0;
    if (addr >= (caddr_t) KERNEL_FLASH_START && addr < (caddr_t) KERNEL_FLASH_START + FLASH_SIZE)
        return 0;
    return 1;
}

void insque(void *element, void *predecessor)
{
    struct que { struct que *q_next; struct que *q_prev; };
    register struct que *e = (struct que *) element;
    register struct que *prev = (struct que *) predecessor;
    e->q_prev = prev;
    e->q_next = prev->q_next;
    prev->q_next->q_prev = e;
    prev->q_next = e;
}

void remque(void *element)
{
    struct que { struct que *q_next; struct que *q_prev; };
    register struct que *e = (struct que *) element;
    e->q_prev->q_next = e->q_next;
    e->q_next->q_prev = e->q_prev;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    register int ret, tmp;
    if (n == 0) return 0;
    do {
        ret = *s1++ - (tmp = *s2++);
    } while ((ret == 0) && (tmp != 0) && --n);
    return ret;
}

void bcopy(const void *src0, void *dst0, size_t nbytes)
{
    unsigned char *dst = dst0;
    const unsigned char *src = src0;
    while (nbytes--) *dst++ = *src++;
}

void *memcpy(void *dst, const void *src, size_t nbytes)
{
    bcopy(src, dst, nbytes);
    return dst;
}

void bzero(void *dst0, size_t nbytes)
{
    unsigned char *dst = dst0;
    while (nbytes--) *dst++ = 0;
}

int bcmp(const void *m1, const void *m2, size_t nbytes)
{
    const unsigned char *s1 = m1, *s2 = m2;
    while (nbytes--) {
        if (*s1 != *s2) return *s1 - *s2;
        s1++; s2++;
    }
    return 0;
}

int copyout(caddr_t from, caddr_t to, u_int nbytes)
{
    if (baduaddr(to) || baduaddr(to + nbytes - 1)) return EFAULT;
    bcopy(from, to, nbytes);
    return 0;
}

int copyin(caddr_t from, caddr_t to, u_int nbytes)
{
    if (baduaddr(from) || baduaddr(from + nbytes - 1)) return EFAULT;
    bcopy(from, to, nbytes);
    return 0;
}

void gpio_set_input(int pin) { (void)pin; }
void gpio_set_output(int pin) { (void)pin; }
void gpio_set(int pin) { (void)pin; }
void gpio_clr(int pin) { (void)pin; }
int gpio_get(int pin) { (void)pin; return 0; }
char gpio_portname(int pin) { (void)pin; return '?'; }
int gpio_pinno(int pin) { return pin & 15; }

void addupc(caddr_t pc, struct uprof *pbuf, int ticks)
{
    unsigned indx;
    if (pc < (caddr_t) pbuf->pr_off) return;
    indx = pc - (caddr_t) pbuf->pr_off;
    indx = (indx * pbuf->pr_scale) >> 16;
    if (indx >= pbuf->pr_size) return;
    pbuf->pr_base[indx] += ticks;
}
