# memcpy for suites/dhrystone, a copy of micro/small-copies/mem.s: a byte
# loop like nugget's memory-s.s. Struct assignment may call it. In assembly so
# that both compilers call the same code.
    .set noreorder
    .text

    .globl memcpy
    .type memcpy, @function
memcpy:                         # void *memcpy(void *a0, const void *a1, size_t a2)
    beqz    $a2, 2f
    move    $v0, $a0
1:  lbu     $t0, 0($a1)
    addiu   $a1, $a1, 1
    addiu   $a2, $a2, -1
    sb      $t0, 0($a0)         # two instructions after the load
    bnez    $a2, 1b
    addiu   $a0, $a0, 1
2:  jr      $ra
    nop
    .size memcpy, . - memcpy

