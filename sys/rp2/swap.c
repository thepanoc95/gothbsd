#include <sys/param.h>
#include <sys/systm.h>

/* Swap handling; RP2040 has no external swap device by default. */
int swapconf(void) { return 0; }
