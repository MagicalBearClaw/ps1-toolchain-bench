import struct
import tempfile
import unittest
from pathlib import Path

from ps1bench.elfinfo import section_sizes, symbol_address

SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_NOBITS = 1, 2, 3, 8
STT_OBJECT, STT_FUNC = 1, 2
SHF_WRITE, SHF_ALLOC, SHF_EXECINSTR = 1, 2, 4


def make_elf(sections):
    """A minimal little-endian ELF32.

    sections: (name, type, flags, contents[, align[, link]]), where contents
    is bytes, or an int size for NOBITS sections. align defaults to 4, link
    (the section index sh_link names, counting the null section) to 0.
    """
    ehsize, shentsize = 52, 40
    names = b"\0.shstrtab\0"
    headers, data = [], bytearray()
    for name, sh_type, flags, contents, *extra in sections:
        name_off = len(names)
        names += name.encode() + b"\0"
        align = extra[0] if extra else 4
        link = extra[1] if len(extra) > 1 else 0
        if isinstance(contents, int):
            headers.append((name_off, sh_type, flags, 0, contents, align, link))
        else:
            headers.append((name_off, sh_type, flags, ehsize + len(data), len(contents), align,
                            link))
            data += contents
    strtab_off = ehsize + len(data)
    data += names
    shoff = ehsize + len(data)
    shnum = len(sections) + 2  # the null section and .shstrtab
    ident = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9)
    header = ident + struct.pack("<HHIIIIIHHHHHH", 2, 8, 1, 0, 0, shoff, 0,
                                 ehsize, 0, 0, shentsize, shnum, shnum - 1)
    shdrs = struct.pack("<10I", *([0] * 10))
    for name_off, sh_type, flags, off, size, align, link in headers:
        shdrs += struct.pack("<10I", name_off, sh_type, flags, 0, off, size, link, 0, align,
                             16 if sh_type == SHT_SYMTAB else 0)
    shdrs += struct.pack("<10I", 1, SHT_STRTAB, 0, 0, strtab_off, len(names), 0, 0, 1, 0)
    return header + bytes(data) + shdrs


def symbols_elf(symbols):
    """An ELF with a .symtab of (name, value, type) and its .strtab."""
    strtab, symtab = b"\0", bytes(16)  # the null symbol
    for name, value, kind in symbols:
        symtab += struct.pack("<IIIBBH", len(strtab), value, 4, 0x10 | kind, 0, 1)
        strtab += name.encode() + b"\0"
    return make_elf([(".strtab", SHT_STRTAB, 0, strtab, 1),
                     (".symtab", SHT_SYMTAB, 0, symtab, 4, 1)])


def address(elf, name):
    with tempfile.TemporaryDirectory() as d:
        p = Path(d) / "a.elf"
        p.write_bytes(elf)
        return symbol_address(p, name)


def sizes(elf):
    with tempfile.TemporaryDirectory() as d:
        p = Path(d) / "a.elf"
        p.write_bytes(elf)
        return section_sizes(p)


class SymbolAddressTest(unittest.TestCase):
    ELF = symbols_elf([("table", 0x80020000, STT_OBJECT), ("GPD_PlayFrame", 0x80010440, STT_FUNC),
                       ("main", 0x80010000, STT_FUNC)])

    def test_finds_a_function(self):
        self.assertEqual(address(self.ELF, "GPD_PlayFrame"), 0x80010440)
        self.assertEqual(address(self.ELF, "main"), 0x80010000)

    def test_only_functions(self):
        with self.assertRaises(KeyError):
            address(self.ELF, "table")

    def test_missing(self):
        with self.assertRaises(KeyError):
            address(self.ELF, "waitVSync")


class SectionSizesTest(unittest.TestCase):
    def test_text_data_bss_split(self):
        elf = make_elf([
            (".text", SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, bytes(16)),
            (".rodata", SHT_PROGBITS, SHF_ALLOC, bytes(8)),
            (".data", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, bytes(4)),
            (".bss", SHT_NOBITS, SHF_ALLOC | SHF_WRITE, 32),
            (".comment", SHT_PROGBITS, 0, bytes(10)),
        ])
        self.assertEqual(sizes(elf), {"text": 16, "data": 12, "bss": 32})

    def test_psx_exe_header_is_not_counted(self):
        elf = make_elf([
            (".PSX_EXE_Header", SHT_PROGBITS, SHF_ALLOC, bytes(2048)),
            (".text", SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, bytes(8)),
        ])
        self.assertEqual(sizes(elf), {"text": 8, "data": 0, "bss": 0})

    def test_nugget_padding_at_end_of_data_is_not_counted(self):
        # ps-exe.ld pads .data to a multiple of 2048 bytes with "PADD",
        # starting right after the last real byte.
        data = b"\x11\x22\x33" + (b"PADD" * 10)[:37]
        elf = make_elf([(".data", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, data)])
        self.assertEqual(sizes(elf)["data"], 3)

    def test_data_that_is_only_padding(self):
        elf = make_elf([(".data", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, b"PADD" * 8)])
        self.assertEqual(sizes(elf)["data"], 0)

    def test_rejects_non_elf(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "a.bin"
            p.write_bytes(b"PS-X EXE" + bytes(100))
            with self.assertRaises(ValueError):
                section_sizes(p)


if __name__ == "__main__":
    unittest.main()
