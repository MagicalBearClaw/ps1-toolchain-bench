# test.gpd as nugget's Makefile embeds it with objcopy -I binary: in .rodata,
# 4-byte aligned, between _binary_test_gpd_start and _end.
    .section .rodata
    .balign 4
    .globl _binary_test_gpd_start, _binary_test_gpd_end
_binary_test_gpd_start:
    .incbin "gpdplayer/test.gpd"
_binary_test_gpd_end:
