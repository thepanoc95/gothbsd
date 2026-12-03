#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>

/* Exception dispatch entry point called from startup.S. */
void exception(int *regs)
{
    (void)regs;
    /* Minimal: panic on any exception. */
    panic("exception");
}
