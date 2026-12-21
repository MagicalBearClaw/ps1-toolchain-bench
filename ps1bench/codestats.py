"""Static metrics of compiled code: NOPs, delay slots, and what the NOPs pad.

These show the work of the M5 optimizations that cycles alone blur: how many
branch delay slots are filled, and how many NOPs pad a load delay or a HI/LO
hazard. They are counted from GNU objdump's listing of the linked ELF, so both
compilers are measured the same way and only code that was kept is counted.
Only the test's own C functions are counted, not the runtime libraries.
"""

import re
import subprocess
from dataclasses import astuple, dataclass, fields
from pathlib import Path

from .hazards import BRANCHES, CALLS, COP_READS, HILO_HAZARDS, JUMPS, LOADS, Instruction, parse

NOPS = {("sll", "$0,$0,0x0"), ("nop", "")}
HAS_DELAY_SLOT = BRANCHES | CALLS | JUMPS
OBJDUMP_FLAGS = ["-M", "no-aliases,reg-names=numeric", "--no-show-raw-insn"]
# objdump -t: address, seven flag characters, section, size, name.
SYMBOL = re.compile(r"^[0-9a-f]+ (.{7}) (\S+)\t[0-9a-f]+ (.+)$")


@dataclass(frozen=True)
class CodeStats:
    instructions: int = 0
    nops: int = 0
    delay_slots: int = 0
    filled_slots: int = 0  # delay slots holding something other than a NOP
    load_nops: int = 0  # NOPs right after a load, mfc0, mfc2 or cfc2
    hilo_nops: int = 0  # NOPs within two instructions after mfhi or mflo

    def __add__(self, other: "CodeStats") -> "CodeStats":
        return CodeStats(*(a + b for a, b in zip(astuple(self), astuple(other))))

    @property
    def fill_rate(self) -> float | None:
        """Filled delay slots, in percent."""
        return 100.0 * self.filled_slots / self.delay_slots if self.delay_slots else None

    def as_dict(self) -> dict[str, int]:
        return {f.name: getattr(self, f.name) for f in fields(self)}


def _is_nop(ins: Instruction) -> bool:
    return (ins.name, ins.operands) in NOPS


def count(code: list[Instruction]) -> CodeStats:
    """Count one function, in address order.

    A NOP is counted as delay-slot padding if it follows a branch or jump, else
    as load padding if it follows a load, else as HI/LO padding if one of the
    two instructions before it is mfhi or mflo.
    """
    nops = slots = filled = load_nops = hilo_nops = 0
    for i, ins in enumerate(code):
        prev = code[i - 1].name if i else ""
        in_slot = prev in HAS_DELAY_SLOT
        slots += in_slot
        if not _is_nop(ins):
            filled += in_slot
            continue
        nops += 1
        if in_slot:
            continue
        if prev in LOADS | COP_READS:
            load_nops += 1
        elif any(code[j].name in HILO_HAZARDS for j in (i - 1, i - 2) if j >= 0):
            hilo_nops += 1
    return CodeStats(len(code), nops, slots, filled, load_nops, hilo_nops)


def function_sizes(symbols: str) -> dict[str, int]:
    """The functions defined in an `objdump -t` listing, with their sizes in bytes."""
    sizes = {}
    for line in symbols.splitlines():
        if (m := SYMBOL.match(line)) and m[1][6] == "F" and m[2] != "*UND*":
            sizes[m[3]] = int(line.split("\t")[1].split()[0], 16)
    return sizes


def select(functions: dict[str, list[Instruction]], sizes: dict[str, int], names: set[str]):
    """The (key, code) pairs of parse() whose function is in names.

    Each function is cut to its symbol's size: the listing runs on to the next
    symbol, through alignment padding that is not part of the function.
    """
    chosen = []
    for key, code in functions.items():
        name = key.rsplit(" (", 1)[0]
        if name in names and code:
            end = code[0].address + sizes.get(name, 4 * len(code))
            chosen.append((key, [ins for ins in code if ins.address < end]))
    return chosen


def measure(objdump: str, elf: Path, objects: list[Path]) -> CodeStats:
    """Count the functions of objects as they were linked into elf."""
    def run(*args) -> str:
        return subprocess.run([objdump, *args], capture_output=True, text=True,
                              check=True).stdout

    names = set()
    for obj in objects:
        names |= function_sizes(run("-t", str(obj))).keys()
    sizes = function_sizes(run("-t", str(elf)))
    total = CodeStats()
    for _, code in select(parse(run("-d", "-z", *OBJDUMP_FLAGS, str(elf))), sizes, names):
        total += count(code)
    return total
