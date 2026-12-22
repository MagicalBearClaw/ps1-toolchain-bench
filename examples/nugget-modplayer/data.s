# nugget's demo module, as its Makefile embeds it: aligned, in .rodata.
    .section .rodata
    .balign 4
    .globl timewarped_hit
timewarped_hit:
    .incbin "modplayer/timewarped.hit"
