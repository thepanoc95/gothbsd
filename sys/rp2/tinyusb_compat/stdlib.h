/*
 * Minimal <stdlib.h> for the freestanding kernel build.
 *
 * TinyUSB only reaches for these in host/OSAL code paths that are not
 * built here, but the header has to exist.
 */
#ifndef _COMPAT_STDLIB_H_
#define _COMPAT_STDLIB_H_

#include <stddef.h>

void *malloc(size_t);
void free(void *);
void abort(void);

#endif /* _COMPAT_STDLIB_H_ */
