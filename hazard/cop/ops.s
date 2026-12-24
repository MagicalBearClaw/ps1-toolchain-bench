# H5-H8 (docs/ps1/hazards.md): COP0 and GTE read delays, the COP2 enable
# bit and rfe. The GTE write latency is in hazard/gte.
        .text

# --- noreorder: old value in the delay slot of mfc0 and mfc2 --------------
        .set    noreorder

# H6: mfc0 SR, read in the next instruction, sees the old 7.
        .globl  hz_old_mfc0
        .type   hz_old_mfc0, @function
hz_old_mfc0:
        addiu   $v0, $zero, 7
        mfc0    $v0, $12
        addu    $v1, $v0, $zero
        jr      $ra
        move    $v0, $v1
        .size   hz_old_mfc0, . - hz_old_mfc0

# H5: mfc2 VXY0, read in the next instruction, sees the old 7. The write to
# VXY0 gets two instructions before the read.
        .globl  hz_old_mfc2
        .type   hz_old_mfc2, @function
hz_old_mfc2:
        mtc2    $a0, $0
        nop
        nop
        addiu   $v0, $zero, 7
        mfc2    $v0, $0
        addu    $v1, $v0, $zero
        jr      $ra
        move    $v0, $v1
        .size   hz_old_mfc2, . - hz_old_mfc2

# H8: rfe pops the KU/IE stack: bits 5-2 move to 3-0, bits 5-4 stay.
# a0 is the new low six bits of SR, with KUp and IEp clear so that neither
# user mode nor interrupts are turned on. Returns SR & 0x3f after rfe.
        .globl  hz_rfe
        .type   hz_rfe, @function
hz_rfe:
        mfc0    $t0, $12
        nop
        addiu   $t1, $zero, -64
        and     $t1, $t0, $t1
        or      $t1, $t1, $a0
        mtc0    $t1, $12
        nop
        nop
        # rfe. LLVM's assembler does not know the mnemonic yet (MIC-18); these
        # are the bytes gas emits for it.
        .word   0x42000010
        nop
        mfc0    $v0, $12
        nop
        andi    $v0, $v0, 0x3f
        mtc0    $t0, $12
        nop
        jr      $ra
        nop
        .size   hz_rfe, . - hz_rfe

# --- reorder: the assembler pads, so every read sees the value written ----
        .set    reorder

# H6: mfc0 SR, used at once. Returns SR.
        .globl  hz_new_mfc0
        .type   hz_new_mfc0, @function
hz_new_mfc0:
        li      $v0, 7
        mfc0    $v0, $12
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_new_mfc0, . - hz_new_mfc0

# H7: turn COP2 on in SR (a0, with bit 30 set) and use it at once: mtc2 and
# mfc2 of VXY0. The assembler pads the COP0 write. Returns a1, or the
# sentinel 0x5a5a if the GTE instructions raised Coprocessor Unusable.
        .globl  hz_cu2_enable
        .type   hz_cu2_enable, @function
hz_cu2_enable:
        li      $v0, 0x5a5a
        mtc0    $a0, $12
        mtc2    $a1, $0
        # The GTE write latency (two instructions) is spaced by hand, so only
        # the assembler's padding after mtc0 is under test here (see gte/).
        .set    noreorder
        nop
        nop
        .set    reorder
        mfc2    $v0, $0
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_cu2_enable, . - hz_cu2_enable

# H7: with COP2 off, mfc2 raises Coprocessor Unusable and is skipped by the
# handler. Returns the sentinel.
        .globl  hz_cu2_off
        .type   hz_cu2_off, @function
hz_cu2_off:
        li      $v0, 0x5a5a
        mfc2    $v0, $0
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_cu2_off, . - hz_cu2_off
