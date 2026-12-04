/*
 * Machine-dependent system calls and sysctl for ARM (RP2040).
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/file.h>
#include <sys/inode.h>
#include <sys/systm.h>
#include <sys/sysctl.h>
#include <machine/cpu.h>

/*
 * ucall lets privileged user code invoke a kernel routine, used by
 * autoconfiguration.
 */
void
ucall(void)
{
    register struct a {
        int priority;
        int (*routine)(int, int);
        int arg1;
        int arg2;
    } *uap = (struct a *) u.u_arg;
    int s;

    if (! suser())
        return;

    s = uap->priority ? splhigh() : spl0();
    u.u_rval = (*uap->routine)(uap->arg1, uap->arg2);
    splx(s);
}

/*
 * Read a word from physical memory.  The ARM address space is flat, so
 * no address translation is required.
 */
void
ufetch(void)
{
    unsigned addr = *(unsigned *) u.u_arg;

    if (! suser())
        return;
    u.u_rval = *(unsigned *) (addr & ~3u);
}

/*
 * Write a word to a peripheral register.
 */
void
ustore(void)
{
    register struct a {
        unsigned addr;
        unsigned value;
    } *uap = (struct a *) u.u_arg;
    unsigned addr = uap->addr & ~3u;

    if (! suser())
        return;

    /* Only allow writes to the peripheral / SIO regions. */
    if (! ((addr >= 0x40000000 && addr < 0x60000000) ||
           (addr >= 0xd0000000 && addr < 0xe0000000))) {
        u.u_error = EFAULT;
        return;
    }
    *(unsigned *) addr = uap->value;
}

int
cpu_sysctl(int *name, u_int namelen, void *oldp, size_t *oldlenp,
           void *newp, size_t newlen)
{
    dev_t dev;
    int khz;

    switch (name[0]) {
    case CPU_CONSDEV:
        if (namelen != 1)
            return ENOTDIR;
        dev = makedev(CONS_MAJOR, CONS_MINOR);
        return sysctl_rdstruct(oldp, oldlenp, newp, &dev, sizeof dev);

    case CPU_FREQ_KHZ:
        if (namelen != 1)
            return ENOTDIR;
        khz = CPU_KHZ;
        return sysctl_rdint(oldp, oldlenp, newp, khz);

    case CPU_BUS_KHZ:
        if (namelen != 1)
            return ENOTDIR;
        khz = BUS_KHZ;
        return sysctl_rdint(oldp, oldlenp, newp, khz);

    default:
        return EOPNOTSUPP;
    }
}
