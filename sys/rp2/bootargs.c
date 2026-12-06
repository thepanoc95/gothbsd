/*
 * Boot arguments for GothBSD/ARM.
 *
 * See machine/bootargs.h for the accepted syntax.  The command line is
 * received on the console just before the kernel banner: holding a key
 * during the first second of the boot opens a one line prompt.  A
 * command line can also be set from the fallback monitor with "args".
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/reboot.h>
#include <machine/bootargs.h>
#ifdef UARTUSB_ENABLED
#include <machine/usb_uart.h>
#endif

char bootargs[BOOTARG_MAX];

#ifndef BOOTARG_DEFAULT
#define BOOTARG_DEFAULT ""
#endif

static int
ba_space(char c)
{
    return c == ' ' || c == '\t';
}

/*
 * Locate a word.  "flag" and "flag=value" both match "flag"; the return
 * value points at the value (or at the terminator for a bare flag).
 */
static char *
ba_find(const char *name)
{
    char *p = bootargs;
    unsigned n = strlen(name);

    while (*p) {
        char *tok;

        while (ba_space(*p))
            p++;
        if (*p == '\0')
            break;
        tok = p;
        while (*p && !ba_space(*p))
            p++;
        if (strncmp(tok, name, n) == 0 &&
            (tok[n] == '\0' || (tok[n] == '=' && tok[n + 1] != '\0')))
            return tok[n] == '=' ? tok + n + 1 : p;
    }
    return NULL;
}

int
bootarg_present(const char *name)
{
    return ba_find(name) != NULL;
}

int
bootarg_copy(const char *name, char *buf, int buflen)
{
    char *v = ba_find(name);
    int n = 0;

    if (v == NULL || buflen <= 0)
        return 0;
    while (*v && !ba_space(*v) && n < buflen - 1)
        buf[n++] = *v++;
    buf[n] = '\0';
    return 1;
}

static int
ba_atoi(const char *s, int *value)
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
        v = v * base + d;
        s++;
    }
    *value = (int) v;
    return 1;
}

int
bootarg_int(const char *name, int def)
{
    char buf[16];
    int v;

    if (!bootarg_copy(name, buf, sizeof buf))
        return def;
    if (!ba_atoi(buf, &v))
        return def;
    return v;
}

/*
 * Translate the command line into the reboot flags the rest of the
 * kernel reads.  Both the BSD/XNU single letter forms and their Linux
 * spelled out equivalents are honoured.
 */
int
bootargs_boothowto(void)
{
    int howto = 0;

    if (bootarg_present("-s") || bootarg_present("single") ||
        bootarg_present("s"))
        howto |= RB_SINGLE;
    if (bootarg_present("-r") || bootarg_present("ro"))
        howto |= RB_RDONLY;
    if (bootarg_present("-a") || bootarg_present("askname"))
        howto |= RB_ASKNAME;
    if (bootarg_present("-d") || bootarg_present("debug"))
        howto |= RB_AUTODEBUG;
    if (bootarg_present("-x") || bootarg_present("safe"))
        howto |= RB_NOFSCK;
    return howto;
}

void
bootargs_set(const char *args)
{
    int n = 0;

    while (*args == ' ' || *args == '\t')
        args++;
    while (*args && n < BOOTARG_MAX - 1) {
        char c = *args++;

        if (c == '\n' || c == '\r' || c == '\t')
            c = ' ';
        bootargs[n++] = c;
    }
    while (n > 0 && bootargs[n - 1] == ' ')
        n--;
    bootargs[n] = '\0';
}

/*
 * Wait about a second for a keystroke, polling the selected console
 * without depending on the clock interrupt (it is not running yet).
 */
static int
ba_keywait(void)
{
    unsigned i;

    for (i = 0; i < 1000; i++) {
        if (cnischar())
            return 1;
        udelay(1000);
    }
    return 0;
}

static void
ba_readline(char *buf, int max)
{
    int n = 0;

    for (;;) {
        int c = cngetc();

        if (c == '\r' || c == '\n') {
            cnputc('\n');
            break;
        }
        if (c == 8 || c == 127) {
            if (n > 0) {
                n--;
                cnputc('\b');
                cnputc(' ');
                cnputc('\b');
            }
            continue;
        }
        if (c >= ' ' && c < 127 && n < max - 1) {
            buf[n++] = c;
            cnputc(c);
        }
    }
    buf[n] = '\0';
}

void
bootargs_init(void)
{
    char line[BOOTARG_MAX];

    bootargs_set(BOOTARG_DEFAULT);
    if (!ba_keywait())
        return;

    printf("\nboot-args (enter keeps \"%s\"): ", bootargs);
    ba_readline(line, sizeof line);
    if (line[0] != '\0')
        bootargs_set(line);
}
