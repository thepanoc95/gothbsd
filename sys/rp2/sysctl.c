#include <sys/param.h>
#include <sys/systm.h>
#include <sys/sysctl.h>

/* Machine-dependent sysctl (cpu frequency etc.). */
int sysctl_machdep(int *name, int nlen, void *oldp, size_t *oldlenp,
                   void *newp, size_t newlen)
{
    (void)name; (void)nlen; (void)oldp; (void)oldlenp; (void)newp; (void)newlen;
    return EINVAL;
}
