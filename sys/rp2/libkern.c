/*
 * ARM EABI helpers used by compiler-generated code.
 *
 * Cortex-M0+ has no hardware divide, and the kernel links with
 * -nostdlib, so the small set of __aeabi_* routines below replaces the
 * compiler runtime for this port.
 */
#include <sys/param.h>

/* Count leading zeros. */
int
__clzsi2(unsigned x)
{
    return x ? __builtin_clz(x) : 32;
}

/* Quotient and remainder of an unsigned division (r0 = quot, r1 = rem). */
struct uidivmod_result {
    unsigned quot;
    unsigned rem;
};

struct uidivmod_result
__aeabi_uidivmod(unsigned num, unsigned den)
{
    struct uidivmod_result res = { 0, 0 };
    unsigned q = 0, r = 0;
    int i;

    if (den == 0)
        return res;             /* avoid a trap; callers must check */

    for (i = 31; i >= 0; i--) {
        r = (r << 1) | ((num >> i) & 1u);
        if (r >= den) {
            r -= den;
            q |= 1u << i;
        }
    }
    res.quot = q;
    res.rem = r;
    return res;
}

unsigned
__aeabi_uidiv(unsigned num, unsigned den)
{
    return __aeabi_uidivmod(num, den).quot;
}

int
__aeabi_idiv(int num, int den)
{
    unsigned un = num < 0 ? -(unsigned) num : (unsigned) num;
    unsigned ud = den < 0 ? -(unsigned) den : (unsigned) den;
    unsigned q = __aeabi_uidiv(un, ud);

    return ((num < 0) != (den < 0)) ? -(int) q : (int) q;
}

/* Word-aligning memcpy used for copies of known 4-byte-multiple length. */
void *
__aeabi_memcpy4(void *dest, const void *src, unsigned n)
{
    unsigned *d = dest;
    const unsigned *s = src;

    while (n >= 4) {
        *d++ = *s++;
        n -= 4;
    }
    while (n--)
        *(unsigned char *) d++ = *(const unsigned char *) s++;
    return dest;
}
