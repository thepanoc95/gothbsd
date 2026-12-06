/*
 * Minimal <string.h> for the freestanding kernel build.
 *
 * TinyUSB expects the usual C library string routines; the kernel
 * provides them in sys/rp2/libkern.c and the machine-independent libkern
 * files.  Only declarations are needed here.
 */
#ifndef _COMPAT_STRING_H_
#define _COMPAT_STRING_H_

#include <stddef.h>

void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);

size_t strlen(const char *);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, size_t);
char *strcat(char *, const char *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
char *strchr(const char *, int);
char *strrchr(const char *, int);
char *strstr(const char *, const char *);

#endif /* _COMPAT_STRING_H_ */
