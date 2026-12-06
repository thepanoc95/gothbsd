/*
 * SysTick machine clock for ARM Cortex-M0+ (RP2040).
 *
 * SysTick is the 24-bit ARM core timer, clocked from the processor
 * clock.  At 125 MHz and HZ=100 the reload value is 1,250,000, which
 * fits comfortably in 24 bits.
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/resource.h>
#include <sys/proc.h>
#include <sys/systm.h>
#include <machine/io.h>
#include <machine/usb_uart.h>

#define SYST_CSR_ENABLE     (1u << 0)
#define SYST_CSR_TICKINT    (1u << 1)
#define SYST_CSR_CLKSOURCE  (1u << 2)

/*
 * Start the periodic clock interrupt.
 */
void
clkstart(void)
{
    SYST_CSR = 0;
    SYST_RVR = CPU_KHZ * 1000 / HZ - 1;
    SYST_CVR = 0;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
}

/*
 * SysTick exception.  Hardware has already stacked the caller-saved
 * registers, so a plain AAPCS function is sufficient here.
 */
unsigned systicks;

void
SysTick_Handler(void)
{
    systicks++;
    hardclock(0, 0);

#ifdef UARTUSB_ENABLED
    usb_uart_task();
#endif
}
