# Hardware probes for the disc (MIC-40): hazard rows whose answer only the
# console has (hazard/README.md, "Manual-only"). Everything is .set noreorder:
# it runs exactly as written, rule breaking included.

        .text
        .set    noreorder

# H4: mflo directly followed by mult. a0*a1 is computed first, then mflo
# reads it while a fresh mult (a1*a1) starts. Returns what mflo read.
        .globl  probe_mflo_mult
        .type   probe_mflo_mult, @function
probe_mflo_mult:
        mult    $a0, $a1
        mflo    $v0             # waits for a0*a1
        mult    $a1, $a1        # no gap: the hazard
        mflo    $t0             # drains the second multiply
        jr      $ra
        nop
        .size   probe_mflo_mult, . - probe_mflo_mult

# The same with the two instructions psx-spx asks for.
        .globl  probe_mflo_padded
        .type   probe_mflo_padded, @function
probe_mflo_padded:
        mult    $a0, $a1
        mflo    $v0
        nop
        nop
        mult    $a1, $a1
        mflo    $t0
        jr      $ra
        nop
        .size   probe_mflo_padded, . - probe_mflo_padded

# H14: an 8- or 16-bit store to a 32-bit I/O register. DMA6's MADR
# (0x1F8010E0, idle) keeps bits 0-23. Returns what it holds after the store.
        .globl  probe_sb_madr
        .type   probe_sb_madr, @function
probe_sb_madr:
        lui     $t0, 0x1f80
        sw      $zero, 0x10e0($t0)
        sb      $a0, 0x10e0($t0)
        lw      $v0, 0x10e0($t0)
        nop
        jr      $ra
        sw      $zero, 0x10e0($t0)
        .size   probe_sb_madr, . - probe_sb_madr

        .globl  probe_sh_madr
        .type   probe_sh_madr, @function
probe_sh_madr:
        lui     $t0, 0x1f80
        sw      $zero, 0x10e0($t0)
        sh      $a0, 0x10e0($t0)
        lw      $v0, 0x10e0($t0)
        nop
        jr      $ra
        sw      $zero, 0x10e0($t0)
        .size   probe_sh_madr, . - probe_sh_madr

# H7: mfc2 0, 1 and 2 instructions after the mtc0 that sets SR.CU2
# (a0 = SR without CU2, a1 = SR with it). An mfc2 that runs before COP2 is
# on raises Coprocessor Unusable, which the exception catcher counts.
        .macro  cu2_probe name, nops
        .globl  \name
        .type   \name, @function
\name:
        mtc0    $a0, $12
        nop
        nop
        mtc0    $a1, $12
        .rept   \nops
        nop
        .endr
        mfc2    $v0, $0
        nop
        jr      $ra
        nop
        .size   \name, . - \name
        .endm

        cu2_probe probe_cu2_0, 0
        cu2_probe probe_cu2_1, 1
        cu2_probe probe_cu2_2, 2
