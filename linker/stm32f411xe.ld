/*
 * Linker script for the STM32F411CEU6 (WeAct Blackpill).
 *
 * Memory map per RM0383 (STM32F411 reference manual) and the F411CE datasheet
 * (DS10314): 512 KiB Flash mapped at 0x08000000, 128 KiB SRAM at 0x20000000.
 * The Cortex-M4 fetches the initial SP from 0x00000000 and the reset vector
 * from 0x00000004; on this part the boot-from-flash aliases 0x00000000 to
 * 0x08000000, so placing .vectors at the start of FLASH is correct.
 *
 * Symbol names (_stack, _data_loadaddr, _data, _edata, _ebss, and the
 * preinit/init/fini arrays) match the contract used by both our startup.c and
 * libopencm3's reset_handler, so either reset path links against this script.
 */

ENTRY(reset_handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Full-descending stack starts at the top of SRAM. */
_stack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Vector table must be first so its base lands at 0x08000000 (= VTOR reset value). */
    .vectors : {
        . = ALIGN(4);
        KEEP(*(.vectors))       /* startup.c vector_table */
        KEEP(*(.isr_vector))    /* alt name some toolchains emit */
        *(.after_vectors*)
    } >FLASH

    .text : {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        *(.glue_7) *(.glue_7t)  /* ARM/Thumb interworking veneers */
        . = ALIGN(4);
    } >FLASH

    /* C++ / constructor arrays. Empty for our C-only firmware, but kept so the
     * standard reset contract (and any future libopencm3 reset path) is satisfied. */
    .preinit_array : {
        . = ALIGN(4);
        __preinit_array_start = .;
        KEEP(*(.preinit_array))
        __preinit_array_end = .;
    } >FLASH
    .init_array : {
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
    } >FLASH
    .fini_array : {
        . = ALIGN(4);
        __fini_array_start = .;
        KEEP(*(.fini_array))
        KEEP(*(SORT(.fini_array.*)))
        __fini_array_end = .;
    } >FLASH

    /* ARM stack-unwinding tables. -fno-exceptions still emits .ARM.exidx; keep
     * it consistent so the linker does not warn, even though we never unwind. */
    .ARM.extab : {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } >FLASH
    .ARM.exidx : {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } >FLASH

    . = ALIGN(4);
    _etext = .;

    /* .data: initialised globals. Lives in RAM at run time, image stored in
     * FLASH; reset_handler copies _data_loadaddr -> _data.._edata. */
    _data_loadaddr = LOADADDR(.data);
    .data : {
        . = ALIGN(4);
        _data = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } >RAM AT >FLASH

    /* .bss: zero-initialised globals, zeroed by reset_handler. */
    .bss (NOLOAD) : {
        . = ALIGN(4);
        _bss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } >RAM

    /* FreeRTOS heap_4 and the C library both expect a region between _ebss and
     * the stack; _end marks the start of free RAM for any sbrk-style allocator. */
    . = ALIGN(8);
    _end = .;
    end = _end;
    PROVIDE(__heap_start = _end);
    PROVIDE(__heap_end = _stack);

    /DISCARD/ : { *(.note.GNU-stack) *(.comment) }
}
