"""How much is exact, and what is open. Third-party libraries (LIBRARIES) and the C runtime do not count.

  python -I tools/progress.py          runs match.py, prints the table for README.md
  python -I tools/progress.py --open   lists the source files named in the exe: where each starts, functions, bytes, how many functions have a tag in src/
"""
import bisect
import collections
import pathlib
import re
import struct
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import generated
import match

ROOT = pathlib.Path(__file__).resolve().parent.parent
CRT = 0x619170
# Linked third-party code: start, end. DirectX, Miles and Bink are DLLs. zcalloc and zcfree, between the zlib parts, are the engine's.
LIBRARIES = {"GameSpy": [(0x546EE0, 0x557D80)], "zlib": [(0x5FDE30, 0x5FF1D0), (0x5FF220, 0x600590)]}
STARTS = [int(line.split("\t")[0], 16) for line in (ROOT / "docs/evidence/functions.tsv").read_text().splitlines()[1:]]


def size(va):
    return STARTS[bisect.bisect_right(STARTS, va)] - va


def library(va):
    return next((name for name, parts in LIBRARIES.items() if any(start <= va < end for start, end in parts)), None)


def tags(path):
    return {int(m[1], 16) for m in match.TAG.finditer(path.read_text(encoding="utf-8"))}


def table():
    run = subprocess.run([sys.executable, "-I", str(ROOT / "tools/match.py")], capture_output=True, text=True, cwd=ROOT)
    exact = {int(va, 16) for va in re.findall(r"^0x([0-9A-F]{8}) .*?: EXACT", run.stdout, re.M)}
    folders, seen = collections.defaultdict(list), set()
    for path in match.sources():
        parts = path.relative_to(ROOT).parts
        new = {va for va in tags(path) & exact if va < CRT and not library(va)} - seen
        seen |= new
        if new:
            folders["/".join(parts[:3] if parts[1] == "age" else parts[:2])] += new
    print("| Folder | Functions | Bytes |\n|---|---:|---:|")
    for folder, found in sorted(folders.items()):
        print(f"| `{folder}` | {len(found)} | {sum(map(size, found)):,} |")
    made = {va for va in generated.generated()[0] if va < CRT and not library(va)} - seen
    print(f"| Made by the compiler from these (`tools/generated.py`) | {len(made):,} | {sum(map(size, made)):,} |")
    seen |= made
    code = STARTS[:bisect.bisect_left(STARTS, CRT)]
    own = [va for va in code if not library(va)]
    done, functions, total = sum(map(size, seen)), len(own), sum(map(size, own))
    print(f"| **Total** | **{len(seen):,}** | **{done:,}** |\n\n{100 * done / total:.1f} % of {total:,} bytes, {100 * len(seen) / functions:.1f} % of {functions:,} functions")
    for name in LIBRARIES:
        found = [va for va in code if library(va) == name]
        print(f"Not counted: {name}, {len(found)} functions, {sum(map(size, found)):,} bytes, {len(exact.intersection(found))} exact")
    print(run.stdout.splitlines()[-1])
    return run.returncode


def open_files():
    read = match.load_exe()
    data = pathlib.Path(match.CFG["exe"]).read_bytes()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    strings = {}
    for i in range(count):
        _, va, raw_size, raw = struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8)
        for m in re.finditer(rb"[\w./\\: -]+\.(?:cpp|c)\0", data[raw:raw + raw_size]):
            strings[0x400000 + va + m.start()] = m[0][:-1].decode()
    code, names = read(STARTS[0], CRT - STARTS[0]), {}
    for i in range(len(code) - 3):
        if name := strings.get(int.from_bytes(code[i:i + 4], "little")):
            names.setdefault(STARTS[bisect.bisect_right(STARTS, STARTS[0] + i) - 1], name)
    tagged = set().union(*map(tags, match.sources()))
    rows = []
    for va in STARTS[:bisect.bisect_left(STARTS, CRT)]:
        if library(va):
            continue
        if not rows or names.get(va, rows[-1][0]) != rows[-1][0]:
            rows.append([names.get(va, "?"), va, 0, 0, 0])
        rows[-1][2] += 1
        rows[-1][3] += size(va)
        rows[-1][4] += va in tagged
    print("A row starts at the first function that uses the file name, so the real start can be earlier.")
    for name, va, functions, total, done in rows:
        print(f"0x{va:08X} {functions:4} functions {total:6} bytes {done:4} done  {name}")


if __name__ == "__main__":
    sys.exit(open_files() if "--open" in sys.argv else table())
