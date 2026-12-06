#ifndef _RP2_BOOTARGS_H_
#define _RP2_BOOTARGS_H_

/*
 * Boot arguments for GothBSD/ARM.
 *
 * The command line is a single string of space separated words.  Both
 * conventions the port accepts are stored verbatim and interpreted on
 * demand:
 *
 *   BSD / XNU flags     -v  -s  -d  -r  -a  -x  -q
 *   Linux style pairs   root=/dev/sd0a  init=/sbin/init  console=usb
 *   XNU style pairs     debug=0x144  kext-dev-mode=1  csr-active-config=0
 *
 * Unknown words are kept, so a command line copied from either world is
 * never rejected; only the arguments the port understands change
 * behaviour.
 */
#define BOOTARG_MAX     192

extern char bootargs[BOOTARG_MAX];

/* Read the command line, prompting briefly on the console. */
void bootargs_init(void);

/* Interpreted state. */
int  bootargs_boothowto(void);      /* RB_* bits from the command line */
int  bootarg_present(const char *name);
int  bootarg_copy(const char *name, char *buf, int buflen);
int  bootarg_int(const char *name, int def);

/* Replace the whole command line (used by the fallback monitor). */
void bootargs_set(const char *args);

#endif /* _RP2_BOOTARGS_H_ */
