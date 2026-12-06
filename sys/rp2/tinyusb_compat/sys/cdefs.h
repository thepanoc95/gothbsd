/*
 * Minimal <sys/cdefs.h> for the freestanding kernel build.
 *
 * The pico-sdk platform headers use a handful of the BSD declaration
 * macros.  The kernel tree keeps its headers self-contained, so supply
 * just what the pico-sdk headers reference.
 */
#ifndef _COMPAT_SYS_CDEFS_H_
#define _COMPAT_SYS_CDEFS_H_

#define __BEGIN_DECLS
#define __END_DECLS

#define __CONCAT1(x, y) x##y
#define __CONCAT(x, y) __CONCAT1(x, y)
#define __STRING(x) #x
#define __XSTRING(x) __STRING(x)

#define __always_inline __attribute__((always_inline))
#define __noinline  __attribute__((noinline))

#define __unused    __attribute__((unused))
#define __used      __attribute__((used))
#define __packed    __attribute__((packed))
#define __aligned(x) __attribute__((aligned(x)))
#define __dead      __attribute__((noreturn))
#define __pure      __attribute__((pure))
#define __section(x) __attribute__((section(x)))

#endif /* _COMPAT_SYS_CDEFS_H_ */
