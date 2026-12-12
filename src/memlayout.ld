ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x40000000, LENGTH = 512M
}

SECTIONS
{
    . = ORIGIN(RAM);

    .text : {
        start.o (.text)
        *(.text)
        *(.rodata)
        *(.rodata.*)
    } > RAM

    .data : {
        *(.data)
        *(.data.*)
    } > RAM

    .bss : {
        . = ALIGN(8);
        __bss_start = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM

    __heap_start = ALIGN(., 8);
    __heap_end = __heap_start + 128M;

    _stack_top = ORIGIN(RAM) + LENGTH(RAM);

    ASSERT(__heap_end < _stack_top, "Heap overlaps stack")
}