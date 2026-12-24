# One instruction per helper, in .set noreorder with the hazards padded by
# hand, so the instruction under test is exactly the one written and is never
# in a delay slot. A helper whose instruction faults returns the sentinel
# 0x5a5a in $v0: the handler skips the instruction.
        .set    noreorder
        .text

        .macro  load1 name, op
        .globl  \name
        .type   \name, @function
\name:
        addiu   $v0, $zero, 0x5a5a
        \op     $v0, 0($a0)
        nop
        jr      $ra
        nop
        .size   \name, . - \name
        .endm

        .macro  store1 name, op
        .globl  \name
        .type   \name, @function
\name:
        \op     $a1, 0($a0)
        jr      $ra
        nop
        .size   \name, . - \name
        .endm

        load1   hz_lw, lw
        load1   hz_lh, lh
        load1   hz_lhu, lhu
        load1   hz_lb, lb
        store1  hz_sw, sw
        store1  hz_sh, sh
        store1  hz_sb, sb

# uint32_t hz_lwlr(const void *p): unaligned word load, no exception.
        .globl  hz_lwlr
        .type   hz_lwlr, @function
hz_lwlr:
        lwl     $v0, 3($a0)
        lwr     $v0, 0($a0)
        nop
        jr      $ra
        nop
        .size   hz_lwlr, . - hz_lwlr

# int32_t hz_div(int32_t a, int32_t b, int32_t *hi): raw div, no zero check.
        .globl  hz_div
        .type   hz_div, @function
hz_div:
        div     $zero, $a0, $a1
        mflo    $v0
        mfhi    $t0
        sw      $t0, 0($a2)
        jr      $ra
        nop
        .size   hz_div, . - hz_div

# uint32_t hz_divu(uint32_t a, uint32_t b, uint32_t *hi)
        .globl  hz_divu
        .type   hz_divu, @function
hz_divu:
        divu    $zero, $a0, $a1
        mflo    $v0
        mfhi    $t0
        sw      $t0, 0($a2)
        jr      $ra
        nop
        .size   hz_divu, . - hz_divu

# int32_t hz_add(int32_t a, int32_t b): add, which traps on signed overflow.
        .globl  hz_add
        .type   hz_add, @function
hz_add:
        addiu   $v0, $zero, 0x5a5a
        add     $v0, $a0, $a1
        jr      $ra
        nop
        .size   hz_add, . - hz_add

# int32_t hz_addu(int32_t a, int32_t b): addu, which never traps.
        .globl  hz_addu
        .type   hz_addu, @function
hz_addu:
        addiu   $v0, $zero, 0x5a5a
        addu    $v0, $a0, $a1
        jr      $ra
        nop
        .size   hz_addu, . - hz_addu

# void hz_break(void): break 7, as the divide-by-zero check emits.
        .globl  hz_break
        .type   hz_break, @function
hz_break:
        break   7
        jr      $ra
        nop
        .size   hz_break, . - hz_break
