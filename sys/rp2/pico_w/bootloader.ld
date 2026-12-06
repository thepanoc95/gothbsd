/*
 * Linker script for the RP2040 (Cortex-M0+) kernel.
 *
 * SRAM is 264 KB.  The top two 3 KB slots hold the u0 and u areas, as on
 * the PIC32 port; the kernel stack sits at the top of the u area.
 */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH  (rx)  : ORIGIN = 0x10000000, LENGTH = 1024K
    RAM    (rwx) : ORIGIN = 0x20000000, LENGTH = 258K
    u0area (rwx) : ORIGIN = 0x20000000 + 258K, LENGTH = 3K
    uarea  (rwx) : ORIGIN = 0x20000000 + 258K + 3K, LENGTH = 3K
}

/* User areas referenced by the machine-independent kernel. */
u0    = ORIGIN(u0area);
u     = ORIGIN(uarea);
u_end = ORIGIN(uarea) + LENGTH(uarea);

SECTIONS
{
    /* 256-byte boot2 block the RP2040 boot ROM jumps to. */
    .boot2 :
    {
        KEEP(*(.boot2))
        . = ORIGIN(FLASH) + 256;
    } > FLASH

    .text :
    {
        KEEP(*(.isr_vector))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > FLASH

    .data : AT(LOADADDR(.ARM.exidx) + SIZEOF(.ARM.exidx))
    {
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM
    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    _estack = ORIGIN(uarea) + LENGTH(uarea);

    /DISCARD/ :
    {
        *(.ARM.attributes)
        *(.comment)
        *(.note*)
    }
}
