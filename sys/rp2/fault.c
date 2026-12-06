/*
 * Hard fault reporting for Cortex-M0+.
 *
 * The vector table points at HardFault_Handler in startup.S, which passes
 * the EXC_RETURN value and the stacked register frame here.  The report is
 * written with the console primitives directly rather than printf(), so
 * that a fault taken inside printf() or the clock handler still produces
 * output instead of a silent lockup.
 */
#include <sys/param.h>
#include <sys/systm.h>

#define SCB_CFSR        (*(volatile unsigned *) 0xe000ed28)
#define SCB_HFSR        (*(volatile unsigned *) 0xe000ed2c)
#define SCB_DFSR        (*(volatile unsigned *) 0xe000ed30)
#define SCB_MMFAR       (*(volatile unsigned *) 0xe000ed34)
#define SCB_BFAR        (*(volatile unsigned *) 0xe000ed38)

static int in_fault;

static void
hf_puts(const char *s)
{
    while (*s)
        cnputc(*s++);
}

static void
hf_hex(unsigned v)
{
    static const char digits[] = "0123456789abcdef";
    int i;

    hf_puts("0x");
    for (i = 28; i >= 0; i -= 4)
        cnputc(digits[(v >> i) & 0xf]);
}

static void
hf_line(void)
{
    hf_puts("\n");
}

static void
hf_label(const char *name)
{
    int n = strlen(name);

    hf_puts(name);
    while (n++ < 6)
        cnputc(' ');
    hf_puts(" = ");
}

static void
hf_reg(const char *name, unsigned v)
{
    hf_label(name);
    hf_hex(v);
    hf_line();
}

/*
 * Name the bits set in the Configurable Fault Status Register.
 */
static void
hf_cfsr_bits(unsigned cfsr)
{
    static const char *const names[] = {
        "IACCVIOL", "DACCVIOL", "", "MUNSTKERR", "MSTKERR", "", "", "MMARVALID",
        "IBUSERR", "PRECISERR", "IMPRECISERR", "UNSTKERR", "STKERR",
        "", "", "BFARVALID",
        "UNDEFINSTR", "INVSTATE", "INVPC", "NOCP", "", "", "", "",
        "UNALIGNED", "DIVBYZERO",
    };
    unsigned i;
    int first = 1;

    hf_puts("fault      =");
    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        if ((cfsr & (1u << i)) && names[i][0] != '\0') {
            hf_puts(first ? " " : " | ");
            hf_puts(names[i]);
            first = 0;
        }
    }
    if (first)
        hf_puts(" (none)");
    hf_line();
}

void
hardfault_report(unsigned exc_return, unsigned *frame)
{
    unsigned cfsr, hfsr, mmfar, bfar;

    if (in_fault) {
        /* A fault inside the reporter: nothing safe left to print. */
        for (;;)
            __asm volatile ("wfi");
    }
    in_fault = 1;

    cfsr = SCB_CFSR;
    hfsr = SCB_HFSR;
    mmfar = SCB_MMFAR;
    bfar = SCB_BFAR;

    hf_line();
    hf_puts("*** GothBSD/ARM: hard fault ***\n");

    hf_label("frame");
    hf_puts((exc_return & 4) ? "PSP" : "MSP");
    hf_puts(", EXC_RETURN ");
    hf_hex(exc_return);
    hf_line();

    hf_reg("R0", frame[0]);
    hf_reg("R1", frame[1]);
    hf_reg("R2", frame[2]);
    hf_reg("R3", frame[3]);
    hf_reg("R12", frame[4]);
    hf_reg("LR", frame[5]);
    hf_reg("PC", frame[6]);
    hf_reg("xPSR", frame[7]);

    /*
     * The faulting instruction is the stacked PC.  Report the offset
     * from the start of the image too, which is what a disassembly
     * listing shows.
     */
    hf_label("PC off");
    hf_hex(frame[6] - 0x10000100u);
    hf_puts(" (from the start of the kernel text)\n");

    hf_reg("CFSR", cfsr);
    hf_reg("HFSR", hfsr);
    hf_reg("MMFAR", mmfar);
    hf_reg("BFAR", bfar);
    hf_reg("DFSR", SCB_DFSR);
    hf_cfsr_bits(cfsr);

    if (cfsr & (1u << 7))
        hf_reg("MMARVALID", mmfar);
    if (cfsr & (1u << 15))
        hf_reg("BFARVALID", bfar);

    hf_puts("CPU parked; reset the board or use the debugger.\n");

    for (;;)
        __asm volatile ("wfi");
}
