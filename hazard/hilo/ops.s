# H4 (docs/ps1/hazards.md) in hand-written reorder code: an instruction that
# writes HI or LO within two instructions of mfhi/mflo corrupts the read, so
# the assembler pads each pair below with two nops. Each helper takes a and b
# and returns a checksum of what the reads saw. Unpadded (noreorder) pairs are
# not tested: the result is not defined (manual-only, see README).
        .set    reorder
        .text

# mflo, then mult: (a * b).lo, then (a * a).lo; returns the sum.
        .globl  hz_mflo_mult
        .type   hz_mflo_mult, @function
hz_mflo_mult:
        mult    $a0, $a1
        mflo    $v0
        mult    $a0, $a0
        mflo    $t0
        addu    $v0, $v0, $t0
        jr      $ra
        .size   hz_mflo_mult, . - hz_mflo_mult

# mfhi, then div: (a * b).hi, then a % b; returns hi ^ remainder.
        .globl  hz_mfhi_div
        .type   hz_mfhi_div, @function
hz_mfhi_div:
        multu   $a0, $a1
        mfhi    $v0
        divu    $zero, $a0, $a1
        mfhi    $t0
        xor     $v0, $v0, $t0
        jr      $ra
        .size   hz_mfhi_div, . - hz_mfhi_div

# mflo, then mtlo; mfhi, then mthi: the moves must not overwrite the reads.
# Returns (a * b).lo + (a * b).hi + LO + HI after the moves (= a + b).
        .globl  hz_mflo_mtlo
        .type   hz_mflo_mtlo, @function
hz_mflo_mtlo:
        multu   $a0, $a1
        mflo    $v0
        mtlo    $a0
        mfhi    $t0
        mthi    $a1
        addu    $v0, $v0, $t0
        mflo    $t0
        addu    $v0, $v0, $t0
        mfhi    $t0
        addu    $v0, $v0, $t0
        jr      $ra
        .size   hz_mflo_mtlo, . - hz_mflo_mtlo

# mflo at the end of a block, mult at the branch target (padded before the
# label, as gas does).
        .globl  hz_mflo_label
        .type   hz_mflo_label, @function
hz_mflo_label:
        mult    $a0, $a1
        mflo    $v0
1:      mult    $v0, $a1
        mflo    $t0
        addu    $v0, $v0, $t0
        jr      $ra
        .size   hz_mflo_label, . - hz_mflo_label
