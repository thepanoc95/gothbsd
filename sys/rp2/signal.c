#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/signal.h>

/*
 * Machine-dependent signal delivery.  There is no user-mode signal
 * trampoline on this port yet, so delivery is a no-op.
 */
void
sendsig(sig_t p, int sig, long mask)
{
    (void)p; (void)sig; (void)mask;
}

/*
 * Return from a signal handler.  There is no user-mode signal
 * trampoline on this port yet.
 */
void
sigreturn(void)
{
}
