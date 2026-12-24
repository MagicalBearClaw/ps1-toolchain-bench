# H5 (docs/ps1/hazards.md): GTE write latency in reorder code. psx-spx: a
# GTE register written by mtc2, ctc2 or lwc2 is not ready for two
# instructions, IR1 and IR2 for three after IRGB, and LZCR follows LZCS with
# no interlock. The assembler must pad each write before its read or command.
# GTE data registers: VXY0 $0, IR1-3 $9-$11, SXY0-2 $12-$14, MAC0 $24,
# IRGB $28, LZCS $30, LZCR $31.
        .set    reorder
        .text

# H5: mtc2 VXY0, then mfc2 VXY0 and a use. Returns a.
        .globl  hz_new_mtc2_mfc2
        .type   hz_new_mtc2_mfc2, @function
hz_new_mtc2_mfc2:
        mtc2    $a0, $0
        mfc2    $v0, $0
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_new_mtc2_mfc2, . - hz_new_mtc2_mfc2

# H5: IRGB to IR1-IR3 (two instructions before IR3, three before IR1 and
# IR2). Returns IR1 ^ IR2 << 10 ^ IR3 << 20.
        .globl  hz_irgb
        .type   hz_irgb, @function
hz_irgb:
        mtc2    $a0, $28
        mfc2    $v0, $11
        mfc2    $t0, $10
        mfc2    $t1, $9
        sll     $v0, $v0, 20
        sll     $t0, $t0, 10
        xor     $v0, $v0, $t0
        xor     $v0, $v0, $t1
        jr      $ra
        .size   hz_irgb, . - hz_irgb

# H5: LZCS to LZCR, the count of leading zeros (or ones, when negative).
        .globl  hz_lzc
        .type   hz_lzc, @function
hz_lzc:
        mtc2    $a0, $30
        mfc2    $v0, $31
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_lzc, . - hz_lzc

# H5: NCLIP (cop2 0x1400006) right after writing SXY0-2; MAC0 is read after
# the command, which the GTE interlocks. Returns MAC0.
        .globl  hz_nclip
        .type   hz_nclip, @function
hz_nclip:
        mtc2    $a0, $12
        mtc2    $a1, $13
        mtc2    $a2, $14
        cop2    0x1400006
        mfc2    $v0, $24
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_nclip, . - hz_nclip
