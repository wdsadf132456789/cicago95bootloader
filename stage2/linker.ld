/* Stage2 is loaded as a raw binary at 0x0600 by stage1.  Its loadable code
 * must stay there, but its very large .bss cannot: the default VMA crosses
 * the 0xF0000 BIOS ROM window on PC-compatible firmware, where writes are
 * silently discarded.  Put .bss in RAM above 16MB, clear of stage3, the
 * kernel, modules, E820 scratch, page tables and the protected-mode stack. */

ENTRY(stage2_entry)

SECTIONS
{
    . = 0x0600;

    .text : {
        *(.text .text.*)
    }

    .rodata : {
        *(.rodata .rodata.*)
    }

    .eh_frame : {
        *(.eh_frame)
    }

    .data : {
        *(.data .data.*)
    }

    . = 0x01000000;

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        _end = .;
    }

    /DISCARD/ : {
        *(.comment)
        *(.note .note.*)
    }
}
