# nugget's synthetic GPUDUMP stream (gpdplayer/mktest.py), as its Makefile
# embeds it.
    .section .rodata
    .balign 4
    .globl test_gpd, test_gpd_end
test_gpd:
    .incbin "gpdplayer/test.gpd"
test_gpd_end:
