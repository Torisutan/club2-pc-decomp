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
TAG = re.compile(r"^// 0x([0-9A-Fa-f]{8})\s*\n[^\n(]*?((?:\w+::)*operator\s*[^\s\w(]+|(?:\w+::)*operator (?:new|delete)(?:\[\])?|[\w:~]+)\s*\(", re.M)
HIDDEN = re.compile(r"^// 0x([0-9A-Fa-f]{8})(?:[ \t]*$|\.)", re.M)  # an address line that TAG skips hides its function
CODE_END = 0x619170  # the C runtime begins here
OPERATORS = {"new": "?2", "delete": "?3", "=": "?4", "==": "?8", "!=": "?9", "[]": "?A", "*": "?D", "-": "?G", "+": "?H", "/": "?K", "*=": "?X",
             "+=": "?Y", "-=": "?Z", "/=": "?_0", "new[]": "?_U", "delete[]": "?_V"}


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
                at = raw + va - base - start
                return data[at:at + size]
        sys.exit(f"0x{va:08X}: not in the exe")
    return read


def fingerprint(src, files):
    """Hash of the options, the file and every header of ours that it includes: the object stays valid while this does.

    files: what has been read already, path -> (hash, names it includes)
    """
    own = os.path.dirname(os.path.abspath(src))
    todo, seen, total = [os.path.abspath(src)], set(), hashlib.md5(repr((FLAGS, CFG["vc7"])).encode())
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen.add(path)
        if path not in files:
            try:
                text = pathlib.Path(path).read_bytes()
                files[path] = hashlib.md5(text).digest(), re.findall(r'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', text.decode("latin-1"), re.M)
            except OSError:
                files[path] = None
        if files[path]:
            total.update(path.encode() + files[path][0])
            todo += [os.path.normpath(os.path.join(folder, name)) for name in files[path][1]
                     for folder in (os.path.dirname(path), own, ROOT / "src", ROOT / "src/age")]
    return total.hexdigest()


def compile_file(src, files=None):
    rel = src.resolve().relative_to(ROOT)
    obj = (ROOT / "build/obj" / "".join(FLAGS[5:]).replace("/", "_") / rel).with_suffix(".obj")
    obj.parent.mkdir(parents=True, exist_ok=True)
    stamp, now = obj.with_suffix(".md5"), fingerprint(src, {} if files is None else files)
    if obj.exists() and stamp.exists() and stamp.read_text() == f"{now} {hashlib.md5(obj.read_bytes()).hexdigest()}":
        return obj, ""
    stamp.unlink(missing_ok=True)
    vc = pathlib.Path(CFG["vc7"])
    flags = ["/TC" if f == "/TP" and rel.parts[1] == "zlib" else f for f in FLAGS]  # AGE's .c files hold C++, zlib is plain C
    env = dict(os.environ, INCLUDE=f"{vc / 'include'};{vc / 'PlatformSDK/Include'};{vc / 'PlatformSDK/Include/prerelease'}", PATH=f"{vc / 'bin'};{os.environ['PATH']}")
    run = subprocess.run([str(vc / "bin/cl.exe"), *flags, f"/I{ROOT / 'src'}", f"/I{ROOT / 'src/age'}", f"/Fo{obj}", src.name],
                         cwd=src.resolve().parent, env=env, capture_output=True, text=True, errors="replace", timeout=60)
    if run.returncode:
        return None, run.stdout + run.stderr
    if fingerprint(src, {}) == now:  # else: edited while it compiled
        stamp.write_text(f"{now} {hashlib.md5(obj.read_bytes()).hexdigest()}")
    return obj, ""


class Object:
    """Symbols and sections of a COFF object. functions: name -> (section, offset) of every function."""

    def __init__(self, path):
        self.data = data = path.read_bytes()
        _, self.count, _, symtab, nsym, opt, _ = struct.unpack_from("<HHIIIHH", data)
        strings, self.symbols, self.functions, self.static, i = symtab + 18 * nsym, {}, {}, set(), 0
        self.headers = [struct.unpack_from("<IIIIH", data, 20 + opt + 40 * n + 16) for n in range(self.count)]
        while i < nsym:
            raw, value, sec, kind, storage, aux = struct.unpack_from("<8sIhHBB", data, symtab + 18 * i)
            if raw[:4] == bytes(4):
                at = strings + struct.unpack_from("<I", raw, 4)[0]
                raw = data[at:data.index(b"\0", at)]
            name = raw.rstrip(b"\0").decode("latin-1")
            self.symbols[i] = (name, value, sec)
            if kind == 0x20 and sec > 0:
                self.functions[name] = (sec, value)
                if storage == 3:
                    self.static.add(name)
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

    def __init__(self, read, starts):
        self.starts = starts
        self.read, self.placed, self.local, self.bound = read, collections.defaultdict(set), {}, {}
        self.sure = set()  # symbols that a tag of this run places
        self.owners = collections.defaultdict(set)  # address -> names of the functions tagged with it, without their overload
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
        if (id(obj), name) in self.local:  # static functions of two files can share a name
            own = self.local[id(obj), name]
            return None if retail == own else f"{name}: retail uses 0x{retail:08X}"
        if sec > 0 and name.startswith(("??_C@", "__real@", "$SG")):
            ours = obj.section(sec, value)[0]
            if name.startswith("$SG"):  # unpooled strings share a section
                ours = ours[:ours.index(b"\0") + 1]
            return None if self.read(retail, len(ours)) == ours else f"{name}: another constant at 0x{retail:08X}"
        places = self.placed.get(name) or self.placed.get(plain(name))
        if places:
            if name not in self.sure and plain(name) in self.owners.get(retail, ()) and places <= self.owners.keys():
                return None  # the community list is wrong: our tags give this address the name, and all of its addresses another function
            if retail not in places and kind == 0x14 and self.read(retail, 2) == b"\xFF\x25":  # call of an import goes through a jump
                retail = struct.unpack("<I", self.read(retail + 2, 4))[0]
            return None if retail in places or plain(name) in self.owners.get(retail, ()) and name not in self.placed else f"{name}: retail uses 0x{retail:08X}"
        # LINK merges identical functions, so a very small one can rightly have another name
        size = next((s for s in self.starts[bisect.bisect_right(self.starts, retail):][:1]), retail) - retail
        if size > 32 and retail in self.owners and plain(name)[0] != "?" and plain(name) not in self.owners[retail]:
            return f"{name}: retail uses 0x{retail:08X}, {' or '.join(sorted(self.owners[retail]))}"
        if self.bound.setdefault(name, retail) != retail:
            return f"{name}: 0x{retail:08X} here, 0x{self.bound[name]:08X} elsewhere"


def find(funcs, name):
    """The symbols of the functions called `name` in the source, in the order of the object (its overloads as defined)."""
    parts = name.split("::")
    if len(parts) > 1 and parts[-1].lstrip("~") == parts[-2]:
        parts[-1] = "?1" if parts[-1][0] == "~" else "?0"
        pattern = re.compile(rf"\?{re.escape(parts[-1])}{'@'.join(map(re.escape, reversed(parts[:-1])))}@@.*")
    elif parts[-1].startswith("operator"):
        code = OPERATORS[parts[-1][8:].strip()]
        pattern = re.compile(rf"\?{re.escape(code)}{'@'.join(map(re.escape, reversed(parts[:-1])))}@{'@' if parts[1:] else ''}.*")
    else:
        pattern = re.compile(rf"_{re.escape(name)}(@\d+)?|\?{'@'.join(map(re.escape, reversed(parts)))}@@.*")
    return sorted((sym for sym in funcs if pattern.fullmatch(sym)), key=funcs.get)


def tagged(obj, text):
    """(address, name, symbol) of each tagged function. Overloads pair up in order; symbol is None unless all are tagged."""
    tags = TAG.findall(text)
    for i, (va, name) in enumerate(tags):
        symbols, same = find(obj.functions, name), [k for k, tag in enumerate(tags) if tag[1] == name]
        yield int(va, 16), name, symbols[same.index(i)] if len(symbols) == len(same) else None


def sources():
    """Every source file, without the var_* files and folders of variants.py, which come and go."""
    return sorted(pathlib.Path(folder, name) for folder, folders, names in os.walk(ROOT / "src")
                  if "var_" not in folder for name in names if name.endswith((".c", ".cpp")) and not name.startswith("var_"))


def main():
    args = sys.argv[1:]
    if args[:1] == ["--flags"]:
        FLAGS.extend(args[1].split())
        args = args[2:]
    files = [pathlib.Path(a) for a in args] or sources()
    read, exact, failed = load_exe(), 0, False
    starts = [int(line, 16) for line in (ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(compile_file, files, [{}] * len(files)))
    operands, todo = Operands(read, starts), []
    for path in sources():  # also the functions of files that are not compiled now
        for va, name in TAG.findall(path.read_text()):
            operands.owners[int(va, 16)].add(name)
    for src, (path, errors) in zip(files, results):
        if path is None:
            print(f"{src}: does not compile\n{errors}")
            failed = True
            continue
        obj = Object(path)
        text = src.read_text()
        checked = {m.start() for m in TAG.finditer(text)}
        for m in HIDDEN.finditer(text):
            if m.start() not in checked and int(m[1], 16) < CODE_END:
                print(f"0x{m[1]}: not checked, the function must stand right below its address ({src})")
                failed = True
        for va, name, symbol in tagged(obj, text):
            todo.append((va, name, obj, symbol))
            if symbol:
                operands.local[id(obj), symbol] = va
                if symbol not in obj.static:
                    operands.placed[symbol] = {va}
                    operands.sure.add(symbol)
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
