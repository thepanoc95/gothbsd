/*
 * Minimal <stdio.h> for the freestanding kernel build.
 *
 * TinyUSB's debug helpers include <stdio.h>; with CFG_TUSB_DEBUG set to 0
 * they never call into it.  The kernel's own console routines are declared
 * in <sys/systm.h> and deliberately not repeated here, so this header is
 * intentionally empty.
 */
#ifndef _COMPAT_STDIO_H_
#define _COMPAT_STDIO_H_

#include <stddef.h>

#endif /* _COMPAT_STDIO_H_ */
