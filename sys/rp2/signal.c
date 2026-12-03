#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/signal.h>

/* Machine-dependent signal delivery; stubbed for now. */
void sendsig(void (*catcher)(), int sig, int mask, int code)
{
    (void)catcher; (void)sig; (void)mask; (void)code;
}
