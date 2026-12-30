"""Compile source files with VC7.0 and compare each function with the retail exe.

    python -I tools/match.py [--flags "/G6 /Op"] [FILE...]      (default: everything under src/)

--flags adds compiler options, to find out what a file was built with.

A function is checked when the line above it is `// 0xVA`. EXACT means the same bytes, and every address operand is right:
strings, float constants and jump tables have the same contents, a function or variable that docs/evidence/names.tsv or a
tag in src/ places is at that address, and one that nothing places has one address everywhere (these are counted as unplaced).
Exit code 1 if any function is not EXACT or a file does not compile.
"""
import bisect, collections, concurrent.futures, hashlib, json, os, pathlib, re, struct, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CFG = json.loads((ROOT / "local.json").read_text())
FLAGS = ["/nologo", "/c", "/TP", "/O2", "/Ob1", "/Gy"]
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
    obj = (ROOT / "build/obj" / "".join(FLAGS[5:]).replace("/", "_") / rel).with_suffix(".obj")
    obj.parent.mkdir(parents=True, exist_ok=True)
    vc = pathlib.Path(CFG["vc7"])
    env = dict(os.environ, INCLUDE=str(vc / "include"), PATH=f"{vc / 'bin'};{os.environ['PATH']}")
    run = subprocess.run([str(vc / "bin/cl.exe"), *FLAGS, f"/I{ROOT / 'src'}", f"/I{ROOT / 'src/age'}", f"/Fo{obj}", src.name],
                         cwd=src.resolve().parent, env=env, capture_output=True, text=True, errors="replace", timeout=60)
    return (obj, "") if run.returncode == 0 else (None, run.stdout + run.stderr)


class Object:
    """Symbols and sections of a COFF object. functions: name -> (section, offset) of every function."""

    def __init__(self, path):
        self.data = data = path.read_bytes()
        _, self.count, _, symtab, nsym, opt, _ = struct.unpack_from("<HHIIIHH", data)
        strings, self.symbols, self.functions, i = symtab + 18 * nsym, {}, {}, 0
        self.headers = [struct.unpack_from("<IIIIH", data, 20 + opt + 40 * n + 16) for n in range(self.count)]
        while i < nsym:
            raw, value, sec, kind, _, aux = struct.unpack_from("<8sIhHBB", data, symtab + 18 * i)
            if raw[:4] == bytes(4):
                at = strings + struct.unpack_from("<I", raw, 4)[0]
                raw = data[at:data.index(b"\0", at)]
            name = raw.rstrip(b"\0").decode("latin-1")
            self.symbols[i] = (name, value, sec)
            if kind == 0x20 and sec > 0:
                self.functions[name] = (sec, value)
            i += 1 + aux

    def section(self, sec, start=0):
        """(bytes from start, [(offset, symbol, relocation type)])"""
        size, ptr, rel, _, nrel = self.headers[sec - 1]
        relocs = [struct.unpack_from("<IIH", self.data, rel + 10 * k) for k in range(nrel)]
        return self.data[ptr + start:ptr + size], [(at - start, self.symbols[sym], kind) for at, sym, kind in relocs if at >= start]


def plain(symbol):
    """?Name@Class@@... -> Class::Name, _name@4 -> name"""
    if m := re.match(r"\?\?([01])(\w+)@@", symbol):
        return f"{m[2]}::{'~' * int(m[1])}{m[2]}"
    if m := re.match(r"\?(\w+)@((?:\w+@)*)@", symbol):
        return "::".join([*reversed(m[2].split("@")[:-1]), m[1]])
    return re.sub(r"^_|@\d+$", "", symbol)


class Operands:
    """Which retail address each of our symbols stands for."""

    def __init__(self, read):
        self.read, self.placed, self.bound = read, collections.defaultdict(set), {}
        for line in (ROOT / "docs/evidence/names.tsv").read_text().splitlines()[1:]:
            va, name, _ = line.split("\t")
            for key in {name, plain(name)}:  # community signatures come from an older game, so the plain name counts too
                self.placed[key].add(int(va, 16))

    def check(self, obj, home, va, at, target, kind):
        """None, or why the operand at `at` in the function at va (home: its section and offset) is wrong."""
        name, value, sec = target
        code, _ = obj.section(home[0], home[1])
        addend = struct.unpack_from("<i", code, at)[0]
        retail = struct.unpack("<i", self.read(va + at, 4))[0]
        if kind == 0x14:  # REL32
            retail += va + at + 4
        elif kind != 0x06:  # DIR32
            return f"relocation type {kind:#x}"
        retail = (retail - addend) & 0xFFFFFFFF
        if sec == home[0]:
            return None if retail - va == value - home[1] else f"{name}: another place in the function"
        if sec > 0 and name.startswith(("??_C@", "__real@", "$SG")):
            ours = obj.section(sec, value)[0]
            if name.startswith("$SG"):  # unpooled strings share a section
                ours = ours[:ours.index(b"\0") + 1]
            return None if self.read(retail, len(ours)) == ours else f"{name}: another constant at 0x{retail:08X}"
        places = self.placed.get(name) or self.placed.get(plain(name))
        if places:
            return None if retail in places else f"{name}: retail uses 0x{retail:08X}"
        if self.bound.setdefault(name, retail) != retail:
            return f"{name}: 0x{retail:08X} here, 0x{self.bound[name]:08X} elsewhere"


def find(funcs, name):
    """The symbols of the functions called `name` in the source, in the order of the object (its overloads as defined)."""
    parts = name.split("::")
    if len(parts) > 1 and parts[-1].lstrip("~") == parts[-2]:
        parts[-1] = "?1" if parts[-1][0] == "~" else "?0"
        pattern = re.compile(rf"\?{re.escape(parts[-1])}{'@'.join(map(re.escape, reversed(parts[:-1])))}@@.*")
    else:
        pattern = re.compile(rf"_{re.escape(name)}(@\d+)?|\?{'@'.join(map(re.escape, reversed(parts)))}@@.*")
    return sorted((sym for sym in funcs if pattern.fullmatch(sym)), key=funcs.get)


def tagged(obj, text):
    """(address, name, symbol) of each tagged function. Overloads pair up in order; symbol is None unless all are tagged."""
    tags = TAG.findall(text)
    for i, (va, name) in enumerate(tags):
        symbols, same = find(obj.functions, name), [k for k, tag in enumerate(tags) if tag[1] == name]
        yield int(va, 16), name, symbols[same.index(i)] if len(symbols) == len(same) else None


def main():
    args = sys.argv[1:]
    if args[:1] == ["--flags"]:
        FLAGS.extend(args[1].split())
        args = args[2:]
    files = [pathlib.Path(a) for a in args] or sorted(p for p in (ROOT / "src").rglob("*") if p.suffix in (".c", ".cpp"))
    read, exact, failed = load_exe(), 0, False
    starts = [int(line, 16) for line in (ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(compile_file, files))
    operands, todo = Operands(read), []
    for src, (path, errors) in zip(files, results):
        if path is None:
            print(f"{src}: does not compile\n{errors}")
            failed = True
            continue
        obj = Object(path)
        for va, name, symbol in tagged(obj, src.read_text()):
            todo.append((va, name, obj, symbol))
            if symbol:
                operands.placed[symbol] = {va}
    for va, name, obj, symbol in todo:
        if symbol is None:
            print(f"0x{va:08X} {name}: no single symbol in the object")
            continue
        home = obj.functions[symbol]
        code, relocs = obj.section(*home)
        ours, theirs = bytearray(code), bytearray(read(va, len(code)))
        for at, _, _ in relocs:
            ours[at:at + 4] = theirs[at:at + 4] = bytes(4)
        diff = next((i for i, (a, b) in enumerate(zip(ours, theirs)) if a != b), None)
        end, after = va + len(ours), bisect.bisect_right(starts, va)
        if diff is None and after < len(starts) and starts[after] > end and read(end, starts[after] - end).strip(b"\x90\xCC"):
            # retail goes on: only a prefix matched (or functions.tsv lacks a start)
            diff = len(ours)
        wrong = [f"differs at +0x{diff:X}"] if diff is not None else [
            why for at, target, kind in relocs if (why := operands.check(obj, home, va, at, target, kind))]
        exact += not wrong
        print(f"0x{va:08X} {name}: {'; '.join(wrong) or 'EXACT'} ({len(ours)} bytes)")
    if operands.bound:
        print("unplaced: " + ", ".join(f"{plain(n)}=0x{va:08X}" for n, va in sorted(operands.bound.items())))
    print(f"{exact}/{len(todo)} exact")
    sys.exit(failed or exact != len(todo))


if __name__ == "__main__":
    main()
