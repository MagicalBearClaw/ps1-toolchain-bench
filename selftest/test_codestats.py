import unittest

from ps1bench.codestats import CodeStats, count
from ps1bench.hazards import function_sizes, select
from ps1bench.hazards import parse


def stats(*lines):
    """Count one function. Instructions are 4 bytes apart."""
    listing = ["Disassembly of section .text:", "00000000 <f>:"]
    listing += [f" {4 * i:x}:\t" + line.replace(" ", "\t", 1) for i, line in enumerate(lines)]
    [code] = parse("\n".join(listing)).values()
    return count(code)


NOP = "sll $0,$0,0x0"


class CountTest(unittest.TestCase):
    def test_straight_line(self):
        s = stats("addiu $2,$4,1", "jr $31", NOP)
        self.assertEqual(s, CodeStats(instructions=3, nops=1, delay_slots=1, filled_slots=0,
                                       functions=1))

    def test_filled_delay_slot(self):
        s = stats("jr $31", "addiu $2,$4,1")
        self.assertEqual((s.delay_slots, s.filled_slots, s.nops), (1, 1, 0))

    def test_every_kind_of_jump_has_a_slot(self):
        for jump in ("beq $4,$0,8 <f+0x8>", "bgez $4,8 <f+0x8>", "j 8 <f+0x8>", "jal 0 <f>",
                     "jalr $31,$2", "bltzal $4,8 <f+0x8>"):
            with self.subTest(jump):
                s = stats(jump, NOP, "jr $31", NOP)
                self.assertEqual((s.delay_slots, s.filled_slots), (2, 0))

    def test_load_delay_nop(self):
        s = stats("lw $2,0($4)", NOP, "addiu $2,$2,1", "jr $31", NOP)
        self.assertEqual((s.nops, s.load_nops, s.delay_slots - s.filled_slots), (2, 1, 1))
        s = stats("mfc0 $2,$12", NOP, "jr $31", "addiu $2,$2,1")
        self.assertEqual(s.load_nops, 1)

    def test_a_delay_slot_nop_is_not_a_load_nop(self):
        # A load in a delay slot, padded on the fall-through path.
        s = stats("beq $4,$0,c <f+0xc>", "lw $2,0($5)", NOP, "jr $31", NOP)
        self.assertEqual((s.load_nops, s.delay_slots, s.filled_slots), (1, 2, 1))
        # A nop in a delay slot after a load counts as an empty slot.
        s = stats("lw $2,0($4)", "jr $31", NOP)
        self.assertEqual((s.load_nops, s.filled_slots), (0, 0))

    def test_hilo_nops(self):
        s = stats("mflo $2", NOP, NOP, "mult $4,$5", "jr $31", NOP)
        self.assertEqual((s.hilo_nops, s.nops), (2, 3))
        s = stats("mfhi $2", "addu $3,$2,$2", NOP, "div $0,$4,$5", "jr $31", NOP)
        self.assertEqual(s.hilo_nops, 1)

    def test_functions_with_a_frame(self):
        s = stats("addiu $29,$29,-24", "sw $31,20($29)", "jal 0 <f>", NOP,
                  "lw $31,20($29)", "jr $31", "addiu $29,$29,24")
        self.assertEqual((s.functions, s.frames), (1, 1))
        s = stats("jr $31", "addiu $2,$4,1")
        self.assertEqual((s.functions, s.frames), (1, 0))

    def test_add(self):
        a = CodeStats(instructions=3, nops=1, delay_slots=1, filled_slots=0, load_nops=1,
                      functions=1, frames=1)
        b = CodeStats(instructions=2, nops=0, delay_slots=1, filled_slots=1, hilo_nops=2,
                      functions=1)
        self.assertEqual(a + b, CodeStats(5, 1, 2, 1, 1, 2, 2, 1))

    def test_fill_rate(self):
        self.assertEqual(CodeStats(4, 1, 4, 3).fill_rate, 75.0)
        self.assertIsNone(CodeStats(4, 0, 0, 0).fill_rate)


SYMBOLS = """
build/x.o:     file format elf32-littlemips

SYMBOL TABLE:
00000000 l    df *ABS*\t00000000 main.c
00000000 l     F .text.helper\t0000001c helper
00000000 l     O .rodata\t00000004 table
00000000 g     F .text.main\t00000040 main
00000000         *UND*\t00000000 printf
00000000 l     F .text\t00000244 .hidden __truncdfsf2
00000000 g     F .text.__nugget_bios_syscall_write\t00000008 __nugget_bios_syscall_write
"""


class SelectTest(unittest.TestCase):
    def test_function_sizes(self):
        self.assertEqual(function_sizes(SYMBOLS),
                         {("helper", 0): 0x1c, ("main", 0): 0x40,
                          ("__nugget_bios_syscall_write", 0): 8, ("__truncdfsf2", 0): 0x244})

    def test_only_the_tests_functions(self):
        listing = "\n".join(["Disassembly of section .text:",
                             "00000000 <main>:", " 0:\tjr\t$31", " 4:\tsll\t$0,$0,0x0",
                             "00000008 <printf>:", " 8:\tjr\t$31", " c:\tsll\t$0,$0,0x0"])
        functions = parse(listing)
        self.assertEqual([n for n, _ in select(functions, {("main", 0): 8, ("printf", 8): 8}, {"main"})],
                         ["main (.text)"])

    def test_padding_after_a_function_is_not_counted(self):
        listing = "\n".join(["Disassembly of section .text:", "00000000 <main>:",
                             " 0:\tbeq\t$0,$0,0 <main>", " 4:\tsll\t$0,$0,0x0",
                             " 8:\tsll\t$0,$0,0x0", " c:\t.word\t0x4170001"])
        [(_, code)] = select(parse(listing), {("main", 0): 8}, {"main"})
        self.assertEqual(count(code), CodeStats(2, 1, 1, 0, functions=1))


if __name__ == "__main__":
    unittest.main()
