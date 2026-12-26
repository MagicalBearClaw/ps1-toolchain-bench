import unittest

import struct
import zlib

from ps1bench.emulator import describe_frame, frame_png, parse_output

SAMPLE = (
    "Loading memory card C:\\x\\memcard1.mcd\r\n"
    "PCSX-Redux Lua Console \r\n"
    "BIOS Trace1: 0x07\r\n"
    "Hijacked shell, loading hello.elf...\r\n"
    "Successful: new PC = 80010000...\r\n"
    "BENCH_SHELL=18175196 \r\n"
    "hello from the PS1\r\n"
    "  indented line  \r\n"
    "BENCH_CYCLES=18273719 \r\n"
)


class ParseOutputTest(unittest.TestCase):
    def test_program_output_follows_the_loader_line(self):
        # BENCH_SHELL is printed after the loader line; it is not output.
        out = parse_output(SAMPLE)
        self.assertEqual(out.stdout, "hello from the PS1\n  indented line\n")

    def test_cycles_are_counted_from_the_shell(self):
        out = parse_output(SAMPLE)
        self.assertEqual(out.cycles, 18273719 - 18175196)

    def test_output_ends_at_the_quit_marker(self):
        out = parse_output(SAMPLE + "emulator shutdown noise\r\n")
        self.assertEqual(out.stdout, "hello from the PS1\n  indented line\n")

    def test_missing_markers_give_no_cycles(self):
        out = parse_output("Successful: new PC = 80010000...\nhi\n")
        self.assertIsNone(out.cycles)
        self.assertEqual(out.stdout, "hi\n")

    def test_program_that_never_loaded_has_no_output(self):
        out = parse_output("BIOS Trace1: 0x07\nBENCH_CYCLES=5\n")
        self.assertEqual(out.stdout, "")
        self.assertFalse(out.loaded)


class FrameOutputTest(unittest.TestCase):
    def test_frame_size_from_the_probe(self):
        raw = SAMPLE.replace("BENCH_CYCLES=18273719 \r\n",
                             "BENCH_FRAME_W=320 \r\nBENCH_FRAME_H=240 \r\nBENCH_FRAME_BPP=0 \r\n")
        out = parse_output(raw)
        self.assertEqual(out.frame, (320, 240, 16))
        self.assertEqual(out.stdout, "hello from the PS1\n  indented line\n")

    def test_breakpoint_log_is_not_output(self):
        # frame_call's breakpoint makes the emulator log its PC, which
        # differs from build to build.
        raw = SAMPLE.replace("BENCH_CYCLES=", "Breakpoint triggered: PC=0x80010238 - Cause: "
                             "80010238::Exec::4 (Lua Breakpoint) \r\nBENCH_CYCLES=")
        self.assertEqual(parse_output(raw).stdout, "hello from the PS1\n  indented line\n")

    def test_callstack_tracker_log_is_not_output(self):
        # The debugger's call stack tracker logs a store it cannot place,
        # such as a large frame's register saves, in the middle of the
        # program's output.
        raw = SAMPLE.replace("  indented line", "8003aa64: [CS] Got 0x00000000 written to "
                             "0x801ffc1c, but we don't have a callstack for it.\r\n  indented line")
        self.assertEqual(parse_output(raw).stdout, "hello from the PS1\n  indented line\n")

    def test_keeps_program_output_that_looks_similar(self):
        raw = SAMPLE.replace("  indented line", "[CS] not a log line")
        self.assertIn("[CS] not a log line", parse_output(raw).stdout)

    def test_24bpp_frame(self):
        raw = "BENCH_FRAME_W=640 \nBENCH_FRAME_H=480 \nBENCH_FRAME_BPP=1 \n"
        self.assertEqual(parse_output(raw).frame, (640, 480, 24))

    def test_no_frame(self):
        self.assertIsNone(parse_output(SAMPLE).frame)

    def test_describe_frame(self):
        pixels = bytes(range(8))
        self.assertEqual(describe_frame(pixels, (2, 2, 16)),
                         f"2x2 16bpp crc32 {zlib.crc32(pixels):08x}")


def png_rows(png):
    """The unfiltered scanlines of an 8-bit RGB PNG written by frame_png."""
    assert png[:8] == b"\x89PNG\r\n\x1a\n"
    pos, idat, ihdr = 8, b"", None
    while pos < len(png):
        n, kind = struct.unpack(">I4s", png[pos:pos + 8])
        body = png[pos + 8:pos + 8 + n]
        assert struct.unpack(">I", png[pos + 8 + n:pos + 12 + n])[0] == zlib.crc32(kind + body)
        if kind == b"IHDR":
            ihdr = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    w, h = ihdr[:2]
    data = zlib.decompress(idat)
    rows = [data[y * (1 + 3 * w):(y + 1) * (1 + 3 * w)] for y in range(h)]
    assert all(r[0] == 0 for r in rows)
    return ihdr, [r[1:] for r in rows]


class FramePngTest(unittest.TestCase):
    def test_16bpp_is_bgr555(self):
        # Red 31, green 0, blue 0; then blue 31; then green 16.
        pixels = struct.pack("<3H", 0x001F, 0x7C00, 16 << 5)
        ihdr, rows = png_rows(frame_png(pixels, (3, 1, 16)))
        self.assertEqual(ihdr, (3, 1, 8, 2, 0, 0, 0))
        self.assertEqual(rows, [bytes([255, 0, 0, 0, 0, 255, 0, 132, 0])])

    def test_24bpp_is_rgb(self):
        pixels = bytes([1, 2, 3, 4, 5, 6])
        _, rows = png_rows(frame_png(pixels, (1, 2, 24)))
        self.assertEqual(rows, [bytes([1, 2, 3]), bytes([4, 5, 6])])


if __name__ == "__main__":
    unittest.main()
