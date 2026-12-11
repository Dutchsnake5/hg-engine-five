/* Overlay 142 */
OUTPUT_ARCH(arm)
MEMORY {
        /* after the trainer AI overlay (155, 0x021FE000 + 0x4000), in RAM only overlays 0, 1, 15-17, 96 and 112 use
           (none is loaded in a battle but overlay 0 in Wi-Fi battles; ServerWazaBefore swaps that one out); it used to
           share the Pokédex overlay's place (0x021E5900), which had to be reloaded after every use */
        rom     : ORIGIN = 0x02202000, LENGTH = 0xC000
        ewram   : ORIGIN = 0x02202000, LENGTH = 0xC000
}

SECTIONS {
        .text : {

                FILL (0xABCD)

                __text_start = . ;
                *(.init)
                *(.text)
                *(.ctors)
                *(.dtors)
                *(.rodata)
                *(.fini)
                *(COMMON)
                *(.data)
                __text_end  = . ;

                __bss_start__ = . ;
                *(.bss)
                __bss_end__ = . ;
        _end = __bss_end__ ;
        __end__ = __bss_end__ ;
        } >rom = 0xff
}
