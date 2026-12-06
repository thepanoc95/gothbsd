/*
 * Minimal <inttypes.h> for the freestanding kernel build.
 *
 * TinyUSB includes <inttypes.h> for the PRI... format macros.  The
 * freestanding headers shipped with clang/zig only wrap the C library
 * header, which does not exist here, so provide just the pieces TinyUSB
 * can reference.
 */
#ifndef _COMPAT_INTTYPES_H_
#define _COMPAT_INTTYPES_H_

#include <stdint.h>

#define PRId8       "d"
#define PRIi8       "i"
#define PRIo8       "o"
#define PRIu8       "u"
#define PRIx8       "x"
#define PRIX8       "X"
#define PRId16      "d"
#define PRIi16      "i"
#define PRIo16      "o"
#define PRIu16      "u"
#define PRIx16      "x"
#define PRIX16      "X"
#define PRId32      "d"
#define PRIi32      "i"
#define PRIo32      "o"
#define PRIu32      "u"
#define PRIx32      "x"
#define PRIX32      "X"
#define PRId64      "lld"
#define PRIi64      "lli"
#define PRIo64      "llo"
#define PRIu64      "llu"
#define PRIx64      "llx"
#define PRIX64      "llX"
#define PRIdPTR     "d"
#define PRIuPTR     "u"
#define PRIxPTR     "x"

#endif /* _COMPAT_INTTYPES_H_ */
