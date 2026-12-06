/*
 * GothBSD/ARM fallback monitor.
 *
 * When there is no root filesystem, or no userland on it, the kernel
 * cannot get as far as /sbin/init.  Instead of panicking it drops into
 * this primitive monitor, which lives entirely in the kernel:
 *
 *   help                 command list
 *   uname                system, architecture and revision
 *   args [words ...]     show or replace the boot arguments
 *   mem [addr [len]]     hex/ASCII dump of flash or SRAM
 *   regs                 CPU state and fault status registers
 *   load [size]          receive size bytes of a flat program
 *   run [args ...]       call the loaded program
 *   boot                 retry the root mount and continue booting
 *   reset                reset the board
 *
 * Programs are uploaded as raw flat images over the console serial port;
 * see sys/rp2/README.usb for the host side and the checksum.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/reboot.h>
#include <sys/fs.h>
#include <sys/inode.h>
#include <sys/mount.h>
#include <machine/bootargs.h>
#include <machine/monitor.h>

#define MON_LINE        128
#define MON_LOAD_SIZE   (32 * 1024)

static unsigned char loadbuf[MON_LOAD_SIZE] __attribute__((aligned(4)));
static unsigned loadlen;

#define SCB_CFSR        (*(volatile unsigned *) 0xe000ed28)
#define SCB_HFSR        (*(volatile unsigned *) 0xe000ed2c)
#define SCB_VTOR        (*(volatile unsigned *) 0xe000ed08)
#define AIRCR_RESET     (*(volatile unsigned *) 0xe000ed0c)

static void
mon_puts(const char *s)
{
    while (*s)
        cnputc(*s++);
}

static int
mon_same(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/*
 * Read one line from the console with the usual destructive editing.
 * Returns -1 if the line was cancelled with ^C.
 */
static int
mon_readline(char *buf, int max)
{
    int n = 0;

    for (;;) {
        int c = cngetc();

        if (c == '\r' || c == '\n') {
            cnputc('\n');
            break;
        }
        if (c == 3) {
            mon_puts("^C\n");
            return -1;
        }
        if (c == 8 || c == 127) {
            if (n > 0) {
                n--;
                mon_puts("\b \b");
            }
            continue;
        }
        if (c >= ' ' && c < 127 && n < max - 1) {
            buf[n++] = c;
            cnputc(c);
        }
    }
    buf[n] = '\0';
    return n;
}

static char *
mon_tok(char **pp)
{
    char *p = *pp;
    char *start;

    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '\0') {
        *pp = p;
        return NULL;
    }
    start = p;
    while (*p && *p != ' ' && *p != '\t')
        p++;
    if (*p)
        *p++ = '\0';
    *pp = p;
    return start;
}

static int
mon_number(const char *s, unsigned *value)
{
    unsigned v = 0;
    int base = 10;

    if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16;
        s += 2;
    }
    if (*s == '\0')
        return 0;
    while (*s) {
        unsigned d;

        if (*s >= '0' && *s <= '9')
            d = *s - '0';
        else if (base == 16 && *s >= 'a' && *s <= 'f')
            d = *s - 'a' + 10;
        else if (base == 16 && *s >= 'A' && *s <= 'F')
            d = *s - 'A' + 10;
        else
            return 0;
        if (d >= (unsigned) base)
            return 0;
        v = v * base + d;
        s++;
    }
    *value = v;
    return 1;
}

/*
 * Only the regions that are actually mapped are readable: ROM/flash and
 * SRAM.  Reading a hole would raise a bus fault, which is not useful from
 * a memory dumping command.
 */
static int
mon_mapped(unsigned addr, unsigned len)
{
    if (addr + len < addr)
        return 0;
    if (addr >= 0x10000000u && addr + len <= 0x10200000u)
        return 1;
    if (addr >= 0x20000000u && addr + len <= 0x20042000u)
        return 1;
    if (addr >= 0x40000000u && addr + len <= 0x50000000u)
        return 1;
    return 0;
}

static void
mon_help(void)
{
    mon_puts("help              this list\n");
    mon_puts("uname             system and architecture\n");
    mon_puts("args [words ...]  show or set boot-args\n");
    mon_puts("mem [addr [len]]  dump flash/SRAM\n");
    mon_puts("regs              CPU and fault status\n");
    mon_puts("load [size]       receive a flat program over the console\n");
    mon_puts("run [args ...]    call the loaded program\n");
    mon_puts("boot              retry the root mount and continue\n");
    mon_puts("reset             reset the board\n");
}

static void
mon_uname(void)
{
    printf("%s %s %s\n", "GothBSD", "ARM/GothBSD", "RP2040");
    printf("%s", version);
}

static void
mon_args(int argc, char **argv)
{
    int i;

    if (argc > 1) {
        char line[BOOTARG_MAX];
        int n = 0;

        for (i = 1; i < argc; i++) {
            const char *w = argv[i];

            if (i > 1 && n < BOOTARG_MAX - 1)
                line[n++] = ' ';
            while (*w && n < BOOTARG_MAX - 1)
                line[n++] = *w++;
        }
        line[n] = '\0';
        bootargs_set(line);
    }
    printf("boot-args: \"%s\"\n", bootargs);
    printf("boothowto: 0x%x\n", bootargs_boothowto());
}

static void
mon_mem(int argc, char **argv)
{
    unsigned addr = 0x20000000u;
    unsigned len = 64;
    unsigned i, j;

    if (argc > 1 && !mon_number(argv[1], &addr)) {
        mon_puts("bad address\n");
        return;
    }
    if (argc > 2 && !mon_number(argv[2], &len)) {
        mon_puts("bad length\n");
        return;
    }
    addr &= ~3u;
    len = (len + 15) & ~15u;
    if (len > 1024)
        len = 1024;
    if (!mon_mapped(addr, len)) {
        mon_puts("address not mapped\n");
        return;
    }

    printf("\n");
    for (i = 0; i < len; i += 16) {
        printf("%08x:", addr + i);
        for (j = 0; j < 16; j += 4)
            printf(" %08x", *(volatile unsigned *) (addr + i + j));
        mon_puts("  |");
        for (j = 0; j < 16; j++) {
            unsigned char c = *(volatile unsigned char *) (addr + i + j);

            cnputc((c >= ' ' && c < 127) ? c : '.');
        }
        mon_puts("|\n");
    }
}

static void
mon_regs(void)
{
    unsigned ipsr, msp, psp;

    __asm volatile ("mrs %0, ipsr" : "=r" (ipsr));
    __asm volatile ("mrs %0, msp" : "=r" (msp));
    __asm volatile ("mrs %0, psp" : "=r" (psp));

    printf("IPSR  = 0x%x   VTOR = 0x%x\n", ipsr, SCB_VTOR);
    printf("MSP   = 0x%x   PSP  = 0x%x\n", msp, psp);
    printf("CFSR  = 0x%x   HFSR = 0x%x\n", SCB_CFSR, SCB_HFSR);
    printf("stack = 0x%x..0x%x, load buffer 0x%x (%u bytes)\n",
           (unsigned) 0x20000000u, (unsigned) 0x20042000u,
           (unsigned) loadbuf, loadlen);
}

static void
mon_load(int argc, char **argv)
{
    unsigned size, i, sum = 0;

    if (argc > 1) {
        if (!mon_number(argv[1], &size)) {
            mon_puts("bad size\n");
            return;
        }
    } else {
        char line[MON_LINE];

        mon_puts("size (decimal or 0x hex, 0 cancels)> ");
        if (mon_readline(line, sizeof line) < 0)
            return;
        if (!mon_number(line, &size)) {
            mon_puts("bad size\n");
            return;
        }
    }

    if (size == 0) {
        mon_puts("cancelled\n");
        return;
    }
    if (size > MON_LOAD_SIZE) {
        printf("image too big (max %d bytes)\n", MON_LOAD_SIZE);
        return;
    }

    printf("receiving %u bytes, send the image now\n", size);
    for (i = 0; i < size; i++) {
        unsigned char c = (unsigned char) cngetc();

        loadbuf[i] = c;
        sum += c;
        if ((i & 511) == 0)
            cnputc('.');
    }
    loadlen = size;
    printf("\nloaded %u bytes at 0x%x, sum 0x%x\n", size,
           (unsigned) loadbuf, sum);
}

/*
 * Call a piece of uploaded code.  It runs with the kernel stack and the
 * kernel's access rights: this is a bring-up monitor, not a sandbox.
 */
static void
mon_run(int argc, char **argv)
{
    int (*entry)(int, char **);
    int r;

    if (loadlen == 0) {
        mon_puts("nothing loaded\n");
        return;
    }
    /*
     * Thumb function pointers carry bit 0 set.  Hardware ignores it for
     * the call, but making it explicit keeps emulators that take the
     * bit literally from entering Thumb code in ARM state.
     */
    entry = (int (*)(int, char **)) ((unsigned) loadbuf | 1);
    printf("running %u bytes at 0x%x\n", loadlen, (unsigned) loadbuf);
    r = (*entry)(argc - 1, argv + 1);
    printf("\nprogram returned %d\n", r);
}

static struct fs *
mon_boot(struct fs *current)
{
    struct fs *fs;

    if (current != NULL)
        return current;

    fs = mountfs(rootdev, (boothowto & RB_RDONLY) ? MNT_RDONLY : 0, 0);
    if (fs == NULL) {
        mon_puts("still no root filesystem (check the sd card)\n");
        return NULL;
    }
    mount[0].m_inodp = (struct inode *) 1;      /* XXX */
    mount_updname(fs, "/", "root", 1, 4);
    mon_puts("root filesystem mounted\n");
    return fs;
}

struct fs *
fallback_monitor(struct fs *fs)
{
    char line[MON_LINE];

    printf("\n*** GothBSD/ARM fallback monitor ***\n");
    printf("no bootable root: memory monitor and console only.\n");
    printf("boot-args: \"%s\"\n", bootargs);
    printf("type \"help\" for commands.\n");

    for (;;) {
        char *p, *cmd;
        char *argv[8];
        int argc;

        mon_puts("\ngothbsd> ");
        if (mon_readline(line, sizeof line) < 0)
            continue;

        p = line;
        argc = 0;
        while (argc < 7 && (argv[argc] = mon_tok(&p)) != NULL)
            argc++;
        if (argc == 0)
            continue;
        cmd = argv[0];

        if (mon_same(cmd, "help") || mon_same(cmd, "?"))
            mon_help();
        else if (mon_same(cmd, "uname"))
            mon_uname();
        else if (mon_same(cmd, "args"))
            mon_args(argc, argv);
        else if (mon_same(cmd, "mem") || mon_same(cmd, "m"))
            mon_mem(argc, argv);
        else if (mon_same(cmd, "regs") || mon_same(cmd, "r"))
            mon_regs();
        else if (mon_same(cmd, "load"))
            mon_load(argc, argv);
        else if (mon_same(cmd, "run") || mon_same(cmd, "exec"))
            mon_run(argc, argv);
        else if (mon_same(cmd, "boot")) {
            struct fs *mounted = mon_boot(fs);

            if (mounted != NULL)
                return mounted;
        } else if (mon_same(cmd, "reset") || mon_same(cmd, "reboot"))
            AIRCR_RESET = 0x05fa0004u;
        else if (cmd[0] != '\0')
            printf("%s: unknown command, try \"help\"\n", cmd);
    }
}
