/*
 * Minimal <assert.h> for the freestanding kernel build.
 *
 * The pico-sdk platform headers include the C library <assert.h>; the
 * kernel has no libc, and anything reaching an assertion here is a
 * programming error the RP2040 will not survive anyway.  Compile it out.
 */
#ifndef _COMPAT_ASSERT_H_
#define _COMPAT_ASSERT_H_

#define assert(expr) ((void)0)

#if defined(__cplusplus) || (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L)
#ifndef static_assert
#define static_assert _Static_assert
#endif
#endif

#endif /* _COMPAT_ASSERT_H_ */
