/*
 * The handful of pico-sdk runtime routines TinyUSB's RP2040 device port
 * calls.  The kernel does not link against the SDK, so these replace the
 * SDK library for the USB console build.
 */
#include <sys/param.h>
#include <sys/systm.h>

/* Cortex-M0+ NVIC, at the architectural address. */
#define NVIC_ISER       (*(volatile unsigned *) 0xe000e100)
#define NVIC_ICER       (*(volatile unsigned *) 0xe000e180)

/* SYSINFO chip identification register. */
#define SYSINFO_CHIP_ID (*(volatile unsigned *) 0x40000000)
#define CHIP_ID_REVISION_MASK   0xf0000000u
#define CHIP_ID_REVISION_SHIFT  28

#define NIRQ            32
#define USBCTRL_IRQNO   5

static void (*irq_handlers[NIRQ])(void);

/*
 * Missing pieces of the toolchain runtime (compiler-rt supplies memcpy but
 * not these two for the Cortex-M0+ target).
 */
void *
memset(void *dst, int c, size_t n)
{
    unsigned char *d = dst;

    while (n--)
        *d++ = (unsigned char) c;
    return dst;
}

void
__aeabi_memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    while (n--)
        *d++ = *s++;
}

void
hard_assertion_failure(void)
{
    panic("usb assertion failed");
}

/*
 * Chip revision: 1 for the original RP2040 (B0/B1), 2 for later steppings.
 * TinyUSB uses this to decide how to work around the device enumeration
 * erratum of the first silicon.
 */
unsigned char
rp2040_chip_version(void)
{
    return (unsigned char)((SYSINFO_CHIP_ID & CHIP_ID_REVISION_MASK) >>
                           CHIP_ID_REVISION_SHIFT);
}

/*
 * Interrupt plumbing.  A shared handler is the only kind the USB port
 * installs, so a single slot per IRQ is enough.
 */
void
irq_add_shared_handler(unsigned num, void (*handler)(void), unsigned char order)
{
    (void) order;

    if (num < NIRQ)
        irq_handlers[num] = handler;
}

void
irq_remove_handler(unsigned num, void (*handler)(void))
{
    if (num < NIRQ && irq_handlers[num] == handler)
        irq_handlers[num] = NULL;
}

void
irq_set_enabled(unsigned num, int enabled)
{
    if (num >= NIRQ)
        return;
    if (enabled)
        NVIC_ISER = 1u << num;
    else
        NVIC_ICER = 1u << num;
}

/* Vector for external interrupt 5, entered from startup.S. */
void
USBCTRL_IRQ_Handler(void)
{
    if (irq_handlers[USBCTRL_IRQNO])
        irq_handlers[USBCTRL_IRQNO]();
}
