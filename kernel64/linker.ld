ENTRY(kernel_entry)

SECTIONS
{
    . = 0x100000;

    .text : {
        *(.entry*)
        *(.text*)
    }

    .rdata : {
        *(.rdata*)
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        *(.bss*)
        *(COMMON)
    }
}
