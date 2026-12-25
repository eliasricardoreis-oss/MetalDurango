SECTIONS { . = 0; .text : { *(.text.start) *(.text*) *(.rodata*) } /DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) } }
