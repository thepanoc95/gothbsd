#include <sys/param.h>
#include <sys/user.h>
#include <sys/conf.h>
#include <sys/systm.h>
#include <sys/uio.h>

void kmemdev()
{
    u.u_rval = makedev(MEM_MAJOR, 1);
}

int
mmrw (dev_t dev, struct uio *uio, int flag)
{
    register struct iovec *iov;
    int error = 0;
    register u_int c;
    caddr_t addr;
    while (uio->uio_resid && error == 0) {
        iov = uio->uio_iov;
        if (iov->iov_len == 0) {
            uio->uio_iov++;
            uio->uio_iovcnt--;
            if (uio->uio_iovcnt < 0)
                panic("mmrw");
            continue;
        }
        switch (minor(dev)) {
        case 0:
        case 1:
            addr = (caddr_t) uio->uio_offset;
            if ((badkaddr (addr) && baduaddr (addr)) ||
                (badkaddr (addr + iov->iov_len - 1) &&
                baduaddr (addr + iov->iov_len - 1))) {
                error = EFAULT;
                break;
            }
            error = uiomove(addr, iov->iov_len, uio);
            break;
        case 2:
            if (uio->uio_rw == UIO_READ)
                return(0);
            c = iov->iov_len;
            iov->iov_base += c;
            iov->iov_len -= c;
            uio->uio_offset += c;
            uio->uio_resid -= c;
            break;
        case 3:
            if (uio->uio_rw == UIO_WRITE)
                return(EIO);
            c = iov->iov_len;
            bzero (iov->iov_base, c);
            iov->iov_base += c;
            iov->iov_len -= c;
            uio->uio_offset += c;
            uio->uio_resid -= c;
            break;
        default:
            return(EINVAL);
        }
    }
    return(error);
}
