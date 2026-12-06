#ifndef _RP2_MONITOR_H_
#define _RP2_MONITOR_H_

/*
 * Built-in fallback monitor.
 *
 * Entered by the generic boot code when no root filesystem can be mounted
 * or when the root filesystem has no /sbin/init.  It is the machine
 * dependent counterpart of the memory monitor a ROM based system drops
 * into: it can inspect and poke memory, hold a console, receive a program
 * over the serial console and run it.
 *
 * fallback_monitor() returns the (possibly newly mounted) root filesystem
 * when the operator types "boot", so that the normal boot sequence can
 * continue.  Otherwise it does not return.
 */
struct fs;

struct fs *fallback_monitor(struct fs *fs);

#endif /* _RP2_MONITOR_H_ */
