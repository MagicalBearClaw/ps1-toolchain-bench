"""Compress a file to a raw LZ4 block, for examples/nugget-lz4.

A small greedy compressor that follows the block format's rules
(https://github.com/lz4/lz4/blob/dev/doc/lz4_Block_format.md): the last 5
bytes are literals, and the last match starts at least 12 bytes before the
end. It prints the input's size and zlib CRC-32, which the test checks.

    python -I make_lz4.py <input> <output.lz4>
"""
import sys
import zlib
from pathlib import Path

MIN_MATCH = 4
LAST_LITERALS = 5
MF_LIMIT = 12
MAX_OFFSET = 0xFFFF


def length_bytes(n: int) -> bytes:
    """The extra bytes of a length that did not fit in its token nibble."""
    out = bytearray()
    while n >= 255:
        out.append(255)
        n -= 255
    out.append(n)
    return bytes(out)


def sequence(literals: bytes, match_len: int | None, offset: int = 0) -> bytes:
    lit = len(literals)
    ml = 0 if match_len is None else match_len - MIN_MATCH
    out = bytearray([(min(lit, 15) << 4) | min(ml, 15)])
    if lit >= 15:
        out += length_bytes(lit - 15)
    out += literals
    if match_len is not None:
        out += offset.to_bytes(2, "little")
        if ml >= 15:
            out += length_bytes(ml - 15)
    return bytes(out)


def compress(data: bytes) -> bytes:
    out, table, anchor, i = bytearray(), {}, 0, 0
    match_end = len(data) - MF_LIMIT
    while i < match_end:
        key = data[i:i + MIN_MATCH]
        cand = table.get(key)
        table[key] = i
        if cand is None or i - cand > MAX_OFFSET:
            i += 1
            continue
        n = MIN_MATCH
        while i + n < len(data) - LAST_LITERALS and data[cand + n] == data[i + n]:
            n += 1
        out += sequence(data[anchor:i], n, i - cand)
        i += n
        anchor = i
    out += sequence(data[anchor:], None)
    return bytes(out)


def main() -> None:
    src, dst = Path(sys.argv[1]), Path(sys.argv[2])
    data = src.read_bytes()
    packed = compress(data)
    dst.write_bytes(packed)
    print(f"{len(data)} bytes -> {len(packed)}, crc32 {zlib.crc32(data):08x}")


if __name__ == "__main__":
    main()
