"""Find MIPS I pipeline hazards and non-MIPS I instructions in compiled code.

PCSX-Redux does not show every hazard, so this reads GNU objdump's listing. It
checks the rules of docs/ps1/hazards.md in the LLVM fork that apply to compiled
code without GTE instructions:

* the instruction after a load, mfc0, mfc2 or cfc2 must not read its result
  (H1, H5, H6), where "after" follows branches (H2);
* the two instructions after mflo must not write LO, nor those after mfhi HI (H4);
* only MIPS I instructions may appear.

A load in the delay slot of a call, a return or another jump with an unknown
target is reported, because the next instruction is not known.
"""

import fnmatch
import re
import subprocess
from dataclasses import dataclass
from pathlib import Path

LOADS = {"lb", "lbu", "lh", "lhu", "lw", "lwl", "lwr"}
COP_READS = {"mfc0", "mfc2", "cfc2"}
STORES = {"sb", "sh", "sw", "swl", "swr"}
MULT_DIV = {"mult", "multu", "div", "divu"}
# What must not follow within two instructions.
HILO_HAZARDS = {"mflo": MULT_DIV | {"mtlo"}, "mfhi": MULT_DIV | {"mthi"}}
BRANCHES = {"beq", "bne", "blez", "bgtz", "bltz", "bgez"}
CALLS = {"jal", "jalr", "bltzal", "bgezal"}
JUMPS = {"j", "jr"}
ALU = {"add", "addi", "addiu", "addu", "and", "andi", "lui", "negu", "nor", "or", "ori", "sll", "sllv",
       "slt", "slti", "sltiu", "sltu", "sra", "srav", "srl", "srlv", "sub", "subu", "xor", "xori"}
OTHER = {"nop", "break", "syscall", "mtc0", "mtc2", "ctc2", "lwc2", "swc2", "c2", "rfe", "tlbwi",
         "tlbwr", "tlbp", "tlbr"}
MIPS1 = (LOADS | COP_READS | STORES | set(HILO_HAZARDS) | MULT_DIV | {"mthi", "mtlo"} | BRANCHES | CALLS | JUMPS | ALU
         | OTHER)
# Instructions whose first operand is written rather than read.
WRITES_FIRST = LOADS | COP_READS | set(HILO_HAZARDS) | ALU

REGISTER = re.compile(r"\$(\d+)")
INSTRUCTION = re.compile(r"^\s*([0-9a-f]+):\t(\S+)(?:\s+(.*))?$")
FUNCTION = re.compile(r"^[0-9a-f]+ <(.+)>:$")
RELOCATION = re.compile(r"^\s*[0-9a-f]+: R_MIPS_\w+\s+(\S+)")
# objdump -t: address, seven flag characters, section, size, name.
SYMBOL = re.compile(r"^[0-9a-f]+ (.{7}) (\S+)\t[0-9a-f]+ (.+)$")
# What lld fills the gaps between input sections with: a trap, not code.
LLD_PADDING = ".word 0x4170001"


@dataclass
class Instruction:
    address: int
    name: str
    operands: str
    target: int | None = None  # a known branch or jump target

    def __str__(self) -> str:
        return f"{self.address:x}: {self.name} {self.operands}".rstrip()

    def _registers(self) -> list[int]:
        # $12 in "mfc0 $2,$12" is a coprocessor register.
        text = self.operands.split(",")[0] if "c0" in self.name or "c2" in self.name else self.operands
        return [int(n) for n in REGISTER.findall(text)]

    @property
    def writes(self) -> int | None:
        return self._registers()[0] if self.name in WRITES_FIRST else None

    @property
    def reads(self) -> set[int]:
        registers = self._registers()
        # jalr may be written "jalr $31,$2".
        skip = self.name in WRITES_FIRST or self.name == "jalr" and len(registers) > 1
        return set(registers[1:] if skip else registers)


def parse(listing: str) -> dict[str, list[Instruction]]:
    """Read `objdump -dr -M no-aliases,reg-names=numeric -z` by function."""
    functions: dict[str, list[Instruction]] = {}
    current: list[Instruction] = []
    section = ""
    for line in listing.splitlines():
        if line.startswith("Disassembly of section "):
            section = line.removeprefix("Disassembly of section ").rstrip(":")
        elif m := FUNCTION.match(line):
            # Static functions of two files can share a name: keep them apart.
            key = f"{m[1]} ({section})"
            if key in functions:
                key += f" at {line.split()[0]}"
            current = functions[key] = []
        elif m := RELOCATION.match(line):
            if m[1] != section:  # otherwise the listing has the right address
                current[-1].target = None
        elif m := INSTRUCTION.match(line):
            operands = (m[3] or "").strip()
            ins = Instruction(int(m[1], 16), m[2], re.sub(r"\s*<.*>$", "", operands))
            if ins.name in BRANCHES or ins.name == "j":
                ins.target = int(ins.operands.split(",")[-1], 16)
            current.append(ins)
    return functions


def function_sizes(symbols: str) -> dict[tuple[str, int], int]:
    """The functions defined in an `objdump -t` listing, with their sizes in
    bytes, by name and address: two files' static functions can share a name."""
    sizes = {}
    for line in symbols.splitlines():
        if (m := SYMBOL.match(line)) and m[1][6] == "F" and m[2] != "*UND*":
            # A hidden symbol is listed as ".hidden name".
            key = (m[3].split()[-1], int(line.split()[0], 16))
            sizes[key] = int(line.split("\t")[1].split()[0], 16)
    return sizes


def select(functions: dict[str, list[Instruction]], sizes: dict[tuple[str, int], int],
           names: set[str] | None = None):
    """The (key, code) pairs of parse() whose function is in names (default: all).

    Each function is cut to its symbol's size: the listing runs on to the next
    symbol, through alignment padding that is not part of the function. A
    function without a size, such as a hand-written _start, loses the lld
    padding at its end instead.
    """
    chosen = []
    for key, code in functions.items():
        name = key.rsplit(" (", 1)[0]
        if (names is None or name in names) and code:
            size = sizes.get((name, code[0].address))
            if size is not None:
                code = [ins for ins in code if ins.address < code[0].address + size]
            else:
                while code and f"{code[-1].name} {code[-1].operands}" == LLD_PADDING:
                    code = code[:-1]
            chosen.append((key, code))
    return chosen


def _next(code: list[Instruction], at: dict[int, int], i: int) -> list[int | None]:
    """Indexes of the instructions that can run right after i; None is unknown."""
    jump = code[i - 1] if i else None
    if jump is None or jump.name not in BRANCHES | CALLS | JUMPS:
        return [i + 1 if i + 1 < len(code) else None]
    following = [at.get(jump.target)] if jump.target is not None else [None]
    registers = REGISTER.findall(jump.operands)
    always = jump.name in JUMPS | CALLS or jump.name == "beq" and len(set(registers)) == 1
    if not always:
        following.append(i + 1 if i + 1 < len(code) else None)
    return following


def check_function(code: list[Instruction]) -> list[str]:
    at = {ins.address: i for i, ins in enumerate(code)}
    problems = []
    for i, ins in enumerate(code):
        if ins.name not in MIPS1:
            problems.append(f"not a MIPS I instruction: {ins}")
            continue
        if ins.name in LOADS | COP_READS and ins.writes != 0:
            for n in _next(code, at, i):
                if n is None:
                    problems.append(f"load delay into unknown code: {ins}")
                elif ins.writes in code[n].reads:
                    problems.append(f"load delay: {ins}; {code[n]}")
        elif ins.name in HILO_HAZARDS:
            for n in _next(code, at, i):
                window = [n] + (_next(code, at, n) if n is not None else [])
                problems += [f"HI/LO: {ins}; {code[k]}" for k in window
                             if k is not None and code[k].name in HILO_HAZARDS[ins.name]]
    return problems


def check_file(objdump: str, path: Path) -> tuple[int, list[str]]:
    """Return the number of instructions and what is wrong with them."""
    def run(*args) -> str:
        return subprocess.run([objdump, *args, str(path)], capture_output=True, text=True,
                              check=True).stdout

    # Cut to symbol sizes: lld fills gaps between functions with a trap word
    # (0x04170001) that is padding, not an instruction.
    functions = select(parse(run("-dr", "-z", "-M", "no-aliases,reg-names=numeric",
                                 "--no-show-raw-insn")), function_sizes(run("-t")))
    return (sum(len(code) for _, code in functions),
            [f"{name}: {p}" for name, code in functions for p in check_function(code)])


def allowed(problems: list[str], patterns: tuple[str, ...]) -> list[str]:
    """The problems of check_file outside the functions that patterns name.

    A pattern is a whole function name, with fnmatch wildcards: a test whose
    hand-written code has a hazard on purpose names its functions.
    """
    return [p for p in problems
            if not any(fnmatch.fnmatchcase(p.split(" (", 1)[0], pat) for pat in patterns)]
