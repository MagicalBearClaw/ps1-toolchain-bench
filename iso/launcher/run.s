# Running a test and getting back from it (MIC-40).
#
# The disc's tests end by calling the function whose address is the word at
# 0x801C0000 (include/disc.h) with their exit code. That word is the first of
# the launcher's image, ahead of crt0's _start; this file is linked first.
# disc_setjmp saves what o32 says a callee keeps, and disc_return, called on
# the test's stack, puts it back and returns from disc_setjmp a second time.

    .section .start, "ax", @progbits
    .global disc_vector
    .type disc_vector, @object
disc_vector:
    .word 0, 0, 0, 0

    .text
    .set noreorder

# int disc_setjmp(struct disc_jmp *j): 0 now, 0x10000 | code when the test ends.
    .global disc_setjmp
    .type disc_setjmp, @function
disc_setjmp:
    sw    $s0, 0($a0)
    sw    $s1, 4($a0)
    sw    $s2, 8($a0)
    sw    $s3, 12($a0)
    sw    $s4, 16($a0)
    sw    $s5, 20($a0)
    sw    $s6, 24($a0)
    sw    $s7, 28($a0)
    sw    $fp, 32($a0)
    sw    $sp, 36($a0)
    sw    $gp, 40($a0)
    sw    $ra, 44($a0)
    la    $t0, disc_jmp_current
    sw    $a0, 0($t0)
    la    $t1, disc_return
    la    $t0, disc_vector      # by name, so that --gc-sections keeps it
    sw    $t1, 0($t0)
    jr    $ra
    move  $v0, $zero
    .size disc_setjmp, . - disc_setjmp

# void disc_return(int code): the test's exit.
    .global disc_return
    .type disc_return, @function
disc_return:
    la    $t0, disc_jmp_current
    lw    $t0, 0($t0)
    andi  $a0, $a0, 0xffff
    lui   $v0, 1
    or    $v0, $v0, $a0
    lw    $s0, 0($t0)
    lw    $s1, 4($t0)
    lw    $s2, 8($t0)
    lw    $s3, 12($t0)
    lw    $s4, 16($t0)
    lw    $s5, 20($t0)
    lw    $s6, 24($t0)
    lw    $s7, 28($t0)
    lw    $fp, 32($t0)
    lw    $sp, 36($t0)
    lw    $gp, 40($t0)
    lw    $ra, 44($t0)
    nop
    jr    $ra
    nop
    .size disc_return, . - disc_return

    .bss
    .align 2
disc_jmp_current:
    .space 4
