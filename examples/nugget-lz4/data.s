# The compressed blocks, made by make_lz4.py from two of nugget's assets.
    .section .rodata
    .balign 4
    .globl timewarped_lz4, timewarped_lz4_end
timewarped_lz4:
    .incbin "timewarped.lz4"
timewarped_lz4_end:
    .balign 4
    .globl gpd_lz4, gpd_lz4_end
gpd_lz4:
    .incbin "test-gpd.lz4"
gpd_lz4_end:
