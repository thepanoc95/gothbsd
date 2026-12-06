#include <sys/param.h>
#include <sys/conf.h>

const struct bdevsw bdevsw[] = {
    { 0 }
};

const struct cdevsw cdevsw[] = {
    { 0 }
};

const int nblkdev = sizeof(bdevsw) / sizeof(bdevsw[0]) - 1;
const int nchrdev = sizeof(cdevsw) / sizeof(cdevsw[0]) - 1;

/* No block devices are configured yet. */
int
isdisk(dev_t dev, int type)
{
    (void) dev;
    (void) type;
    return 0;
}

/* /dev/mem and /dev/kmem use major 1, minors 0 and 1. */
int
iskmemdev(dev_t dev)
{
    return major(dev) == MEM_MAJOR && (minor(dev) == 0 || minor(dev) == 1);
}

/* No character/block device mapping yet. */
int
chrtoblk(dev_t dev)
{
    (void) dev;
    return NODEV;
}
