# nugget's demo song and instrument bank, as its Makefile embeds them.
    .section .rodata
    .balign 4
    .globl test_vab, test_vab_end
test_vab:
    .incbin "psmplayer/test.vab"
test_vab_end:
    .balign 4
    .globl test_psm, test_psm_end
test_psm:
    .incbin "psmplayer/test.psm"
test_psm_end:
