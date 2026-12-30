"""Compile source files with VC7.0 and compare each function with the retail exe.

    python -I tools/match.py [FILE...]      (default: everything under src/)

A function is checked when the line above it is `// 0xVA`. Relocated operands are masked,
so EXACT does not yet prove that a call or global is the right one.
Exit code 1 if any function differs or a file does not compile.
"""
import bisect, concurrent.futures, hashlib, json, os, pathlib, re, struct, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CFG = json.loads((ROOT / "local.json").read_text())
FLAGS = ["/nologo", "/c", "/O2", "/Gy"]
EXE_MD5 = "3b1816ce5e468abc138dcfbd88a32fae"
TAG = re.compile(r"^// 0x([0-9A-Fa-f]{8})\s*\n[^\n(]*?([\w:~]+)\s*\(", re.M)


def load_exe():
    data = pathlib.Path(CFG["exe"]).read_bytes()
    if hashlib.md5(data).hexdigest() != EXE_MD5:
        sys.exit(f"{CFG['exe']}: not the expected exe (MD5 {EXE_MD5})")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, optsize = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    base = struct.unpack_from("<I", data, pe + 24 + 28)[0]
    sections = [struct.unpack_from("<4I", data, pe + 24 + optsize + 40 * i + 8) for i in range(count)]

    def read(va, size):
        for _, start, rawsize, raw in sections:
            if start <= va - base and va - base + size <= start + rawsize:
                return data[raw + va - base - start:][:size]
        sys.exit(f"0x{va:08X}: not in the exe")
    return read


def compile_file(src):
    rel = src.resolve().relative_to(ROOT)
    obj = (ROOT / "build/obj" / rel).with_suffix(".obj")
    obj.parent.mkdir(parents=True, exist_ok=True)
    vc = pathlib.Path(CFG["vc7"])
    env = dict(os.environ, INCLUDE=str(vc / "include"), PATH=f"{vc / 'bin'};{os.environ['PATH']}")
    run = subprocess.run([str(vc / "bin/cl.exe"), *FLAGS, f"/I{ROOT / 'src'}", f"/Fo{obj}", str(src)],
                         env=env, capture_output=True, text=True, errors="replace", timeout=60)
    return (obj, "") if run.returncode == 0 else (None, run.stdout + run.stderr)


def functions(obj):
    """name -> (code, relocation offsets) for every function of a /Gy object."""
    data = obj.read_bytes()
    _, nsec, _, symtab, nsym, opt, _ = struct.unpack_from("<HHIIIHH", data)
    strings, out, i = symtab + 18 * nsym, {}, 0
    while i < nsym:
        raw, value, sec, kind, _, aux = struct.unpack_from("<8sIhHBB", data, symtab + 18 * i)
        i += 1 + aux
        if kind != 0x20 or sec <= 0:
            continue
        if raw[:4] == b"\0\0\0\0":
            at = strings + struct.unpack_from("<I", raw, 4)[0]
            raw = data[at:data.index(b"\0", at)]
        size, ptr, rel, _, nrel = struct.unpack_from("<IIIIH", data, 20 + opt + 40 * (sec - 1) + 16)
        relocs = [struct.unpack_from("<I", data, rel + 10 * k)[0] - value for k in range(nrel)]
        out[raw.rstrip(b"\0").decode()] = (data[ptr + value:ptr + size], relocs)
    return out


def find(funcs, name):
    parts = name.split("::")
    pattern = re.compile(rf"_{re.escape(name)}(@\d+)?|\?{'@'.join(map(re.escape, reversed(parts)))}@@.*")
    hits = [f for sym, f in funcs.items() if pattern.fullmatch(sym)]
    return hits[0] if len(hits) == 1 else None


def main():
    files = [pathlib.Path(a) for a in sys.argv[1:]] or sorted(p for p in (ROOT / "src").rglob("*") if p.suffix in (".c", ".cpp"))
    read, exact, total, failed = load_exe(), 0, 0, False
    starts = [int(line, 16) for line in (ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(compile_file, files))
    for src, (obj, errors) in zip(files, results):
        if obj is None:
            print(f"{src}: does not compile\n{errors}")
            failed = True
            continue
        funcs = functions(obj)
        for va, name in TAG.findall(src.read_text()):
            total += 1
            hit = find(funcs, name)
            if hit is None:
                print(f"0x{va} {name}: no single symbol in the object")
                continue
            ours, theirs = bytearray(hit[0]), bytearray(read(int(va, 16), len(hit[0])))
            for at in hit[1]:
                ours[at:at + 4] = theirs[at:at + 4] = bytes(4)
            diff = next((i for i, (a, b) in enumerate(zip(ours, theirs)) if a != b), None)
            end = int(va, 16) + len(ours)
            after = bisect.bisect_right(starts, int(va, 16))
            if diff is None and after < len(starts) and starts[after] > end and read(end, starts[after] - end).strip(b"\x90\xCC"):
                # retail goes on: only a prefix matched (or functions.tsv lacks a start)
                diff = len(ours)
            exact += diff is None
            print(f"0x{va} {name}: " + ("EXACT" if diff is None else f"differs at +0x{diff:X}") + f" ({len(ours)} bytes)")
    print(f"{exact}/{total} exact")
    sys.exit(failed or exact != total)


if __name__ == "__main__":
    main()
