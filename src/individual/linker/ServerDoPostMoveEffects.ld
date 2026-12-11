/* Overlay 147 */
OUTPUT_ARCH(arm)
MEMORY {
        /* after BattleController_BeforeMove (142, 0x02202000 + 0xC000), ends before overlay 6 (0x0221BA00); see that
           overlay's linker file */
        rom     : ORIGIN = 0x0220E000, LENGTH = 0x6000
        ewram   : ORIGIN = 0x0220E000, LENGTH = 0x6000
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
