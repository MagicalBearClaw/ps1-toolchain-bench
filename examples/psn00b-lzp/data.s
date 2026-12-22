# Two of nugget's assets, as input for compression.
    .section .rodata
    .balign 4
    .globl timewarped_hit, timewarped_hit_end
timewarped_hit:
    .incbin "modplayer/timewarped.hit"
timewarped_hit_end:
    .balign 4
    .globl test_gpd, test_gpd_end
test_gpd:
    .incbin "gpdplayer/test.gpd"
test_gpd_end:
