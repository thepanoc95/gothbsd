#!/bin/sh
#
# Build the device-only TinyUSB library used by the USB CDC console.
#
#   PICO_SDK_PATH=~/pico-sdk ./mk-tinyusb.sh
#
# TinyUSB's RP2040 port is written against the pico-sdk register headers
# (pico.h, hardware/structs/usb.h, hardware/irq.h, ...), so a pico-sdk
# checkout is needed for the headers only; nothing from the SDK libraries
# is built or linked.  The kernel provides the few SDK routines the port
# calls (see sys/rp2/pico_compat.c).
#
# CC/AR default to clang/ar.  For the freestanding kernel toolchain use,
# for example:
#
#   CC="clang -target arm-none-eabi -mcpu=cortex-m0plus -mthumb" \
#   AR=llvm-ar PICO_SDK_PATH=~/pico-sdk ./mk-tinyusb.sh
#
# The archive is written to sys/rp2/tinyusb/libtinyusb.a, which is where
# sys/rp2/pico_w/Makefile looks for it.

set -e

here=$(cd "$(dirname "$0")" && pwd)
out=$here/tinyusb/libtinyusb.a
objdir=${OBJDIR:-$here/tinyusb/obj}

CC=${CC:-clang}
AR=${AR:-ar}
CFLAGS=${CFLAGS:--O2 -ffreestanding -fno-builtin -Wall -fno-unwind-tables \
                          -fno-asynchronous-unwind-tables}
: "${PICO_SDK_PATH:?set PICO_SDK_PATH to a pico-sdk checkout}"

tusb=$here/tinyusb
compat=$here/tinyusb_compat

# TinyUSB sources: core, FIFO, device stack, CDC class, RP2040 DCD.
srcs="$tusb/src/tusb.c \
      $tusb/src/common/tusb_fifo.c \
      $tusb/src/device/usbd.c \
      $tusb/src/device/usbd_control.c \
      $tusb/src/class/cdc/cdc_device.c \
      $tusb/src/portable/raspberrypi/rp2040/dcd_rp2040.c \
      $tusb/src/portable/raspberrypi/rp2040/rp2040_usb.c"

inc="-I$here
     -I$compat
     -I$tusb/src
     -I$PICO_SDK_PATH/src/common/pico_base_headers/include
     -I$PICO_SDK_PATH/src/rp2040/hardware_regs/include
     -I$PICO_SDK_PATH/src/rp2040/hardware_structs/include
     -I$PICO_SDK_PATH/src/rp2040/pico_platform/include
     -I$PICO_SDK_PATH/src/rp2_common/pico_fix/rp2040_usb_device_enumeration/include"

# Every hardware_/pico_platform_ include directory the SDK headers pull in.
for d in "$PICO_SDK_PATH"/src/rp2_common/hardware_*/include \
         "$PICO_SDK_PATH"/src/rp2_common/pico_platform_*/include; do
    [ -d "$d" ] && inc="$inc -I$d"
done

defs="-DCFG_TUSB_CONFIG_FILE=\"$here/tinyusb_config.h\"
      -DPICO_RP2040=1 -DPICO_ON_DEVICE=1 -DPICO_NO_HARDWARE=0"

rm -rf "$objdir"
mkdir -p "$objdir"

objs=
for s in $srcs; do
    o=$objdir/$(basename "$s" .c).o
    echo "CC $s"
    $CC -c $CFLAGS $inc $defs "$s" -o "$o"
    objs="$objs $o"
done

rm -f "$out"
$AR rcs "$out" $objs
echo "AR $out"
