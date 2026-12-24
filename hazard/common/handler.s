# General exception handler for the hazard tests (see exc.h). Written in
# .set noreorder with every hazard padded by hand, so gas and LLVM's
# assembler emit the same bytes.
        .set    noreorder
        .set    noat

        .text
        .p2align 2
        .globl  hz_vector
# Never run here: hz_install() copies these four words to 0x80000080.
hz_vector:
        lui     $k0, %hi(hz_handler)
        addiu   $k0, $k0, %lo(hz_handler)
        jr      $k0
        nop

        .p2align 2
        .globl  hz_handler
        .type   hz_handler, @function
hz_handler:
        lui     $k1, %hi(hz_exc)
        addiu   $k1, $k1, %lo(hz_exc)
        lw      $k0, 0($k1)             # count++
        nop
        addiu   $k0, $k0, 1
        sw      $k0, 0($k1)
        mfc0    $k0, $13                # Cause
        nop
        sw      $k0, 4($k1)
        mfc0    $k0, $8                 # BadVaddr
        nop
        sw      $k0, 8($k1)
        mfc0    $k0, $14                # EPC
        nop
        sw      $k0, 12($k1)
        addiu   $k0, $k0, 4             # resume after the faulting instruction
        jr      $k0
        # rfe. LLVM's assembler does not know the mnemonic yet (MIC-18); these
        # are the bytes gas emits for it.
        .word   0x42000010
        .size   hz_handler, . - hz_handler
