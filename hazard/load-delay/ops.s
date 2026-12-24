# H1, H2, H3 and H9 (docs/ps1/hazards.md) in hand-written code.
#
# .set noreorder: the instruction after a load still sees the register's old
# value, also when that instruction is the first one at a branch target, the
# first one of a called function, or the caller's next one after a return.
# .set reorder: the assembler pads the same pairs, so the new value is read.
# Every helper is called with a pointer to the word 0x44332211 (in
# memory order 11 22 33 44 ...) and returns what the reading instruction saw.
# The old value is always 7.
        .text

# --- noreorder: old value in the load delay slot (H1, H9) -----------------
        .set    noreorder

        .macro  old name, op
        .globl  \name
        .type   \name, @function
\name:
        addiu   $v0, $zero, 7
        \op     $v0, 0($a0)
        addu    $v1, $v0, $zero         # load delay slot: reads the old 7
        jr      $ra
        move    $v0, $v1
        .size   \name, . - \name
        .endm

        old     hz_old_lb, lb
        old     hz_old_lbu, lbu
        old     hz_old_lh, lh
        old     hz_old_lhu, lhu
        old     hz_old_lw, lw

# lwl and lwr in the delay slot of a load to the same register merge with the
# value in flight (H3). lw brings 0x44332211; lwr from p+1 then replaces its
# low three bytes with 22 33 44, keeping the in-flight top byte 0x44.
        .globl  hz_lw_lwr
        .type   hz_lw_lwr, @function
hz_lw_lwr:
        addiu   $v0, $zero, 7
        lw      $v0, 0($a0)
        lwr     $v0, 1($a0)
        nop
        jr      $ra
        nop
        .size   hz_lw_lwr, . - hz_lw_lwr

# The usual unaligned pair with no nop between: the halves merge (H3).
        .globl  hz_lwl_lwr
        .type   hz_lwl_lwr, @function
hz_lwl_lwr:
        addiu   $v0, $zero, 7
        lwl     $v0, 4($a0)
        lwr     $v0, 1($a0)
        nop
        jr      $ra
        nop
        .size   hz_lwl_lwr, . - hz_lwl_lwr

# A load in a branch delay slot is pending at the target's first
# instruction (H2).
        .globl  hz_old_branch
        .type   hz_old_branch, @function
hz_old_branch:
        addiu   $v0, $zero, 7
        beq     $zero, $zero, 1f
        lw      $v0, 0($a0)             # branch delay slot
        addiu   $v1, $zero, -1          # skipped
1:      addu    $v1, $v0, $zero         # reads the old 7
        jr      $ra
        move    $v0, $v1
        .size   hz_old_branch, . - hz_old_branch

# A load in the delay slot of jal is pending at the callee's first
# instruction (H2).
        .globl  hz_old_call
        .type   hz_old_call, @function
hz_old_call:
        move    $t9, $ra
        addiu   $v0, $zero, 7
        jal     hz_callee
        lw      $v0, 0($a0)             # jal delay slot
        jr      $t9
        move    $v0, $v1
        .size   hz_old_call, . - hz_old_call

hz_callee:
        addu    $v1, $v0, $zero         # reads the old 7
        jr      $ra
        nop

# A load in the delay slot of jr $ra is pending at the caller's next
# instruction (H2).
        .globl  hz_old_return
        .type   hz_old_return, @function
hz_old_return:
        move    $t9, $ra
        addiu   $v0, $zero, 7
        jal     hz_returns_load
        nop
        addu    $v1, $v0, $zero         # reads the old 7
        jr      $t9
        move    $v0, $v1
        .size   hz_old_return, . - hz_old_return

hz_returns_load:
        jr      $ra
        lw      $v0, 0($a0)             # jr delay slot

# --- reorder: the assembler pads the same pairs, so the new value is read -
        .set    reorder

        .macro  new name, op
        .globl  \name
        .type   \name, @function
\name:
        li      $v0, 7
        \op     $v0, 0($a0)
        addu    $v0, $v0, $zero         # padded: reads the loaded value
        jr      $ra
        .size   \name, . - \name
        .endm

        new     hz_new_lb, lb
        new     hz_new_lbu, lbu
        new     hz_new_lh, lh
        new     hz_new_lhu, lhu
        new     hz_new_lw, lw

# The pair again in reorder mode: the assembler adds no nop between lwl and
# lwr, and one before the use.
        .globl  hz_new_lwl_lwr
        .type   hz_new_lwl_lwr, @function
hz_new_lwl_lwr:
        li      $v0, 7
        lwl     $v0, 4($a0)
        lwr     $v0, 1($a0)
        addu    $v0, $v0, $zero
        jr      $ra
        .size   hz_new_lwl_lwr, . - hz_new_lwl_lwr
