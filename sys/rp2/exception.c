#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/signal.h>

/* Millisecond counter, advanced by SysTick in clock.c. */
extern unsigned systicks;

/* Exception dispatch entry point called from startup.S. */
void
exception(int *regs)
{
    (void) regs;
    /* Minimal: panic on any exception. */
    panic("exception");
}

/*
 * Nonexistent system call: signal the process, or fail it when the
 * signal is being ignored.
 */
void
nosys(void)
{
    if (u.u_signal[SIGSYS] == SIG_IGN)
        u.u_error = EINVAL;
    psignal(u.u_procp, SIGSYS);
}

/* msec() system call: milliseconds since boot. */
void
sc_msec(void)
{
    u.u_rval = systicks * (1000 / HZ);
}
