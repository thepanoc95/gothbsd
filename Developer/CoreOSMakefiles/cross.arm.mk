DESTDIR		= /usr/local/gothbsd
MACHINE		= arm

CC		= clang -target arm-none-eabi -mcpu=cortex-m0plus -mthumb
AS		= $(CC) -x assembler-with-cpp
LD		= ld.lld -m armelf
AR		= llvm-ar
RANLIB		= llvm-ranlib
YACC            = byacc
LEX             = flex
SIZE		= llvm-size
OBJDUMP		= llvm-objdump
INSTALL		= install -m 644
INSTALLDIR	= install -m 755 -d
TAGSFILE	= tags
MANROFF		= nroff -man -h
DOCROFF		= nroff -mdoc -h
ELF2AOUT	= cp

CFLAGS		= -O -DCROSS
LDFLAGS		=
LIBS		=

CFLAGS		+= -I$(TOPSRC)/include
