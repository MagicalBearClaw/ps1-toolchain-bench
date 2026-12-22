# timewarped.hit as nugget's Makefile embeds it with objcopy -I binary: in
# .rodata, 4-byte aligned, between _binary_timewarped_hit_start and _end.
    .section .rodata
    .balign 4
    .globl _binary_timewarped_hit_start, _binary_timewarped_hit_end
_binary_timewarped_hit_start:
    .incbin "modplayer/timewarped.hit"
_binary_timewarped_hit_end:
