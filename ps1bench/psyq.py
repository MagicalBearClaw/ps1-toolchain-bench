"""Sony's Psy-Q libraries, converted for GCC and clang (MIC-33).

The SDK's libraries are .LIB files of Psy-Q LNK objects. convert() splits
each .LIB into its objects, converts every object to ELF with pcsx-redux's
psyq-obj-parser and archives them again with ar, as nugget's
psyq/README.md describes. It also copies the SDK's headers with lowercase
names, which nugget's code and case-sensitive file systems need.

The SDK is Sony's and stays out of this repository: tools.toml points to it.
"""

import json
import shutil
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

LIB_MAGIC = b"LIB\x01"
OBJ_MAGIC = b"LNK\x02"
# name (8 bytes, space padded), date, header size, entry size; then the
# exported names, each with a length byte, and a zero byte.
ENTRY = struct.Struct("<8sIII")
# Bump when the conversion changes, so converted libraries are rebuilt.
VERSION = 1


class PsyqError(Exception):
    pass


@dataclass
class Module:
    name: str
    exports: tuple[str, ...]
    obj: bytes


def split_lib(data: bytes) -> list[Module]:
    """The objects of a .LIB, in order."""
    if not data.startswith(LIB_MAGIC):
        raise PsyqError("not a Psy-Q library")
    modules, pos = [], len(LIB_MAGIC)
    while pos < len(data):
        if pos + ENTRY.size > len(data):
            raise PsyqError(f"truncated entry at offset {pos:#x}")
        raw, _date, header, size = ENTRY.unpack_from(data, pos)
        name = raw.decode("latin-1").rstrip()
        if size < header or pos + size > len(data):
            raise PsyqError(f"{name}: entry runs past the end of the library")
        exports, at = [], pos + ENTRY.size
        while at < pos + header and data[at]:
            exports.append(data[at + 1:at + 1 + data[at]].decode("latin-1"))
            at += 1 + data[at]
        if at + 1 != pos + header:
            raise PsyqError(f"{name}: export list does not end at the object")
        obj = data[pos + header:pos + size]
        if not obj.startswith(OBJ_MAGIC):
            raise PsyqError(f"{name}: not a Psy-Q object")
        modules.append(Module(name, tuple(exports), obj))
        pos += size
    return modules


def member_names(names: list[str]) -> list[str]:
    """A file name for each module. Names are cut to 8 characters, so one
    library can repeat a name, and every module still needs its own file."""
    seen: dict[str, int] = {}
    out = []
    for name in names:
        base = name.lower()
        seen[base] = seen.get(base, 0) + 1
        out.append(f"{base}.o" if seen[base] == 1 else f"{base}-{seen[base]}.o")
    return out


def _stamp(sdk: Path, parser: Path) -> str:
    st = parser.stat()
    return json.dumps({"version": VERSION, "sdk": str(sdk.resolve()),
                       "parser": [str(parser.resolve()), st.st_size, st.st_mtime_ns]})


def _convert_one(parser: Path, obj: Path, out: Path) -> str | None:
    """Convert one object; the parser's last message if it cannot."""
    proc = subprocess.run([str(parser), str(obj), "-n", "-o", str(out)], capture_output=True,
                          text=True, errors="replace", stdin=subprocess.DEVNULL)
    if proc.returncode == 0 and out.is_file():
        return None
    out.unlink(missing_ok=True)
    lines = (proc.stdout + proc.stderr).strip().splitlines()
    return lines[-1] if lines else f"exited with {proc.returncode}"


def convert(sdk: Path, parser: Path, ar: str, out: Path) -> Path:
    """Convert the SDK into out/lib/lib<name>.a and out/include, once.

    An object psyq-obj-parser cannot convert is left out of its archive and
    listed in out/skipped.txt. Those are crt0-like objects, which need their
    own linker script (see psyq-obj-parser's README): a program that calls
    into one fails to link.
    """
    stamp = out / "stamp.json"
    if stamp.is_file() and stamp.read_text(encoding="utf-8") == _stamp(sdk, parser):
        return out
    libs = sorted((sdk / "lib").glob("*.LIB"))
    if not libs:
        raise PsyqError(f"no .LIB files in {sdk / 'lib'}")
    if out.exists():
        shutil.rmtree(out)
    skipped = []
    with ThreadPoolExecutor() as pool:
        for lib in libs:
            name = lib.stem.lower()
            try:
                modules = split_lib(lib.read_bytes())
            except PsyqError as e:
                raise PsyqError(f"{lib}: {e}") from None
            work = out / "obj" / name
            work.mkdir(parents=True)
            members = member_names([m.name for m in modules])
            jobs = []
            for m, member in zip(modules, members):
                src = work / (Path(member).stem + ".obj")
                src.write_bytes(m.obj)
                jobs.append(pool.submit(_convert_one, parser, src, work / member))
            converted = []
            for m, member, job in zip(modules, members, jobs):
                error = job.result()
                if error is None:
                    converted.append(member)
                else:
                    skipped.append(f"{lib.name} {m.name}: {error}")
            archive = out / "lib" / f"{name}.a"
            archive.parent.mkdir(parents=True, exist_ok=True)
            # Relative names keep the command line short: LIBHMD has 585 objects.
            proc = subprocess.run([ar, "rcs", str(archive.resolve()), *converted], cwd=work,
                                  capture_output=True, text=True, errors="replace",
                                  stdin=subprocess.DEVNULL)
            if proc.returncode != 0:
                raise PsyqError(f"{ar} failed for {lib.name}: {proc.stdout}{proc.stderr}")
    for header in (sdk / "include").rglob("*"):
        if header.is_file():
            dest = out / "include" / header.relative_to(sdk / "include").as_posix().lower()
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(header, dest)
    (out / "skipped.txt").write_text("".join(s + "\n" for s in skipped), encoding="utf-8")
    stamp.write_text(_stamp(sdk, parser), encoding="utf-8")
    return out
