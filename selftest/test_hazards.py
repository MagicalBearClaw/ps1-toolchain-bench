import unittest

from ps1bench.hazards import allowed, check_function, function_sizes, parse, select


def check(*lines):
    """Check one function. Instructions are 4 bytes apart; "R sym" is a relocation."""
    listing, address = ["Disassembly of section .text:", "00000000 <f>:"], 0
    for line in lines:
        if line.startswith("R "):
            listing.append(f"\t\t\t{address - 4:x}: R_MIPS_26\t{line[2:]}")
            continue
        listing.append(f" {address:x}:\t" + line.replace(" ", "\t", 1))
        address += 4
    [code] = parse("\n".join(listing)).values()
    return [p.split(":")[0] for p in check_function(code)]


NOP = "sll $0,$0,0x0"
RETURN = ("jr $31", NOP)


class LoadDelayTest(unittest.TestCase):
    def test_next_instruction_reads_it(self):
        self.assertEqual(check("lw $2,0($4)", "addiu $2,$2,1", *RETURN), ["load delay"])
        self.assertEqual(check("lw $2,0($4)", "sw $2,0($5)", *RETURN), ["load delay"])
        self.assertEqual(check("mfc0 $2,$12", "addiu $3,$2,1", *RETURN), ["load delay"])

    def test_separated_or_unrelated(self):
        self.assertEqual(check("lw $2,0($4)", NOP, "addiu $2,$2,1", *RETURN), [])
        self.assertEqual(check("lw $2,0($4)", "addiu $3,$4,1", *RETURN), [])
        self.assertEqual(check("lw $2,0($4)", "lui $2,0x1", *RETURN), [])

    def test_coprocessor_register_is_not_read(self):
        self.assertEqual(check("lw $12,0($4)", "mfc0 $2,$12", *RETURN), [])

    def test_lwl_lwr_pair(self):
        self.assertEqual(check("lwl $2,3($4)", "lwr $2,0($4)", *RETURN), [])

    def test_delay_slot_of_a_branch(self):
        # 8 is the fall-through and c the target; only the target reads $2.
        code = ("beq $4,$0,c <f+0xc>", "lw $2,0($5)", NOP, "addiu $2,$2,1", *RETURN)
        self.assertEqual(check(*code), ["load delay"])

    def test_delay_slot_of_a_jump(self):
        self.assertEqual(check("jr $31", "lw $2,0($4)"), ["load delay into unknown code"])
        self.assertEqual(check("j 8 <f+0x8>", "R g", "lw $2,0($4)", *RETURN),
                         ["load delay into unknown code"])
        self.assertEqual(check("j 8 <f+0x8>", "R .text", "lw $2,0($4)", *RETURN), [])


class HiLoTest(unittest.TestCase):
    def test_writer_within_two_instructions(self):
        for writer in ("mult $4,$5", "multu $4,$5", "div $0,$4,$5", "divu $0,$4,$5", "mtlo $4"):
            with self.subTest(writer):
                self.assertEqual(check("mflo $2", writer, *RETURN), ["HI/LO"])
                self.assertEqual(check("mflo $2", NOP, writer, *RETURN), ["HI/LO"])
                self.assertEqual(check("mflo $2", NOP, NOP, writer, *RETURN), [])

    def test_the_other_register(self):
        self.assertEqual(check("mflo $2", "mthi $4", *RETURN), [])
        self.assertEqual(check("mfhi $2", "mtlo $4", *RETURN), [])
        self.assertEqual(check("mfhi $2", "mthi $4", *RETURN), ["HI/LO"])

    def test_branch_and_delay_slot(self):
        self.assertEqual(check("mflo $2", "bne $6,$0,c <f+0xc>", "div $0,$2,$6", *RETURN),
                         ["HI/LO"])


class IsaTest(unittest.TestCase):
    def test_later_instruction(self):
        self.assertEqual(check("teq $4,$0,0x7", *RETURN), ["not a MIPS I instruction"])

    def test_lld_padding_after_a_function(self):
        listing = "\n".join(["Disassembly of section .text:", "00000000 <f>:", " 0:\tjr\t$31",
                             " 4:\tsll\t$0,$0,0x0", " 8:\t.word\t0x4170001"])
        [(_, code)] = select(parse(listing), {("f", 0): 8})
        self.assertEqual(check_function(code), [])

    def test_lld_padding_after_a_function_without_a_size(self):
        # Hand-written _start often has no .size: drop the padding at its end.
        listing = "\n".join(["Disassembly of section .text:", "00000000 <_start>:",
                             " 0:\tjr\t$31", " 4:\tsll\t$0,$0,0x0", " 8:\t.word\t0x4170001",
                             " c:\t.word\t0x4170001"])
        [(_, code)] = select(parse(listing), {})
        self.assertEqual([ins.name for ins in code], ["jr", "sll"])
        self.assertEqual(check_function(code), [])


class SameNameTest(unittest.TestCase):
    """Two files can each have a static function of the same name."""
    listing = "\n".join(["Disassembly of section .text:",
                         "00000000 <eq>:", " 0:\tjr\t$31", " 4:\tsll\t$0,$0,0x0",
                         "00000008 <eq>:", " 8:\tlbu\t$2,0($4)", " c:\tsll\t$0,$0,0x0",
                         " 10:\tjr\t$31", " 14:\tsll\t$0,$0,0x0"])

    def test_sizes_by_name_and_address(self):
        symbols = ("00000000 l     F .text\t00000008 eq\n"
                   "00000008 l     F .text\t00000010 eq\n")
        self.assertEqual(function_sizes(symbols), {("eq", 0): 8, ("eq", 8): 16})

    def test_each_is_its_own_function(self):
        chosen = select(parse(self.listing), {("eq", 0): 8, ("eq", 8): 16})
        self.assertEqual([len(code) for _, code in chosen], [2, 4])
        self.assertEqual([check_function(code) for _, code in chosen], [[], []])
        self.assertEqual(allowed([f"{key}: x" for key, _ in chosen], ("eq",)), [])


class AllowedTest(unittest.TestCase):
    PROBLEMS = ["hz_old_lw (.text): load delay: 0: lw $2,0($4); 4: addu $3,$2,$0",
                "main (.text): load delay: 8: lw $2,0($4); c: addu $3,$2,$0",
                "_start (.text): not a MIPS I instruction: 10: teq $4,$0,0x7"]

    def test_nothing_allowed(self):
        self.assertEqual(allowed(self.PROBLEMS, ()), self.PROBLEMS)

    def test_drops_the_named_functions(self):
        self.assertEqual(allowed(self.PROBLEMS, ("hz_old_*", "_start")), self.PROBLEMS[1:2])

    def test_whole_names_only(self):
        self.assertEqual(allowed(self.PROBLEMS, ("mai", "hz_old")), self.PROBLEMS)


if __name__ == "__main__":
    unittest.main()
