"""Write docs/evidence/ from the exes, the function list of the open Ghidra project and the reference names.

    python -I tools/evidence.py

functions.tsv  function starts of the match target
names.tsv      address, name, source. `crt`: identical code in VC7.0's libc.lib. `exe`: the function returns this class name.
               `message`: only this function uses messages that start with this name (an inlined callee can still mislead).
               The others are guesses by people:
               `fireboyd78` (pastebin.com/uRHhBxjH, saved as docs/reference/web/mc2_symbols.idc) and `mc2hook`
"""
import bisect, collections, json, pathlib, re, struct, sys, urllib.parse, urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
CFG = json.loads((ROOT / "local.json").read_text())
BASE, TEXT, TEXT_END, DATA = 0x400000, 0x401000, 0x62D000, 0x662000
CRT = 0x619170  # the C runtime starts here
CHANGED, CHANGED_END, SHIFT = 0x404A90, 0x404BB0, 0x30  # EnterState in mc2.exe, and how much longer it is in the target


class Image:
    def __init__(self, path):
        data = pathlib.Path(path).read_bytes()
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        count, opt = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
        self.mem = bytearray(struct.unpack_from("<I", data, pe + 24 + 56)[0])
        for i in range(count):
            _, va, size, raw = struct.unpack_from("<4I", data, pe + 24 + opt + 40 * i + 8)
            self.mem[va:va + size] = data[raw:raw + size]
        self.relocs = set()
        at, size = struct.unpack_from("<II", data, pe + 24 + 96 + 40)
        end = at + size
        while at + 8 <= end:
            page, length = struct.unpack_from("<II", self.mem, at)
            if length < 8:
                break
            for (word,) in struct.iter_unpack("<H", self.mem[at + 8:at + length]):
                if word >> 12 == 3:
                    self.relocs.add(BASE + page + (word & 0xFFF))
            at += length

    def dword(self, va):
        return struct.unpack_from("<I", self.mem, va - BASE)[0]

    def text(self, va, size):
        return bytes(self.mem[va - BASE:va - BASE + size])


def ghidra_starts(program):
    query = urllib.parse.urlencode({"program": "/" + program, "limit": 20000})
    with urllib.request.urlopen(f"http://127.0.0.1:8089/find_functions?{query}", timeout=50) as reply:
        found = {int(f["address"], 16) for f in json.load(reply)["functions"] if not f["is_external"]}
    return {a for a in found if TEXT <= a < TEXT_END}


# a loop in crBoneData::Load_v101, the jump tables of InputWindowProc, the catch handler of vector<Rule>::_Insert_n
NOT_STARTS = {0x005DF210, 0x00605EA0, 0x00540340}


def jump_table(image, before, va):
    """Whether four pointers into the function before it stand at va: its jump table, which Ghidra can take for code."""
    return all(before <= word < va for word in struct.unpack_from("<4I", image.mem, va - BASE))


def starts(image, known):
    """Ghidra misses functions that are only reached through a pointer (virtual functions, callbacks).

    Add every aligned address after padding or a return that a pointer, a call or a jump (a call at the end of a function) leads to.
    Pointers next to each other in the code are jump tables, not functions.
    """
    def begins(va):
        before = image.mem[va - 3 - BASE:va - BASE]
        return TEXT < va < TEXT_END and va % 16 == 0 and (
            before[2] in (0x90, 0xCC, 0xC3) or before[0] == 0xC2 or image.mem[va - 5 - BASE] == 0xE9  # jmp: a call at the end
            and TEXT <= va + struct.unpack_from("<i", image.mem, va - 4 - BASE)[0] < TEXT_END)

    def stored(at):  # mov dword ptr [address], function
        return image.mem[at - 6 - BASE:at - 4 - BASE] == b"\xC7\x05"

    def pushed(at):  # push function, where a jump table ends (of the function before it, without padding)
        va = image.dword(at)
        return (image.mem[at - 1 - BASE] == 0x68 and TEXT < va < CRT and va % 16 == 0 and va not in image.relocs
                and va - 4 in image.relocs and TEXT <= image.dword(va - 4) < TEXT_END)

    pointers = {image.dword(at) for at in image.relocs
                if not TEXT <= at < TEXT_END or stored(at) or not {at - 4, at + 4} & image.relocs}
    calls = {at + 5 + struct.unpack_from("<i", image.mem, at + 1 - BASE)[0]
             for at in range(TEXT, TEXT_END - 5) if image.mem[at - BASE] in (0xE8, 0xE9)}
    # A pointer in the data (a vtable) proves a start by itself: jump tables are in the code, and before it there can be one, or a jump
    data = {image.dword(at) for at in image.relocs if not TEXT <= at < TEXT_END}
    known = {va for va in known if va % 16 == 0 or va >= CRT or va in pointers | calls}  # Ghidra has a few in the middle of a function
    known |= {image.dword(at) for at in image.relocs if TEXT <= at < TEXT_END and pushed(at)}
    return sorted(known | {va for va in pointers | calls if begins(va)} | {va for va in data if TEXT < va < CRT and va % 16 == 0})


def to_target(new, old):
    """Address in mc2.exe -> address in the target.

    The code is the same except mcGameState::EnterState (0x404A90), 0x30 bytes longer in the target.
    .data did not move. .rdata did, so its addresses come from the operands that point there.
    """
    moved = lambda va: va + SHIFT if va > CHANGED else va
    rdata = {}
    for at in old.relocs:
        if TEXT <= at < TEXT_END and not CHANGED <= at < CHANGED_END:
            if moved(at) not in new.relocs:
                sys.exit(f"0x{at:08X}: the builds do not line up")
            rdata[old.dword(at)] = new.dword(moved(at))

    def convert(va):
        if va >= DATA:
            return va
        return moved(va) if va < TEXT_END else rdata.get(va)
    return convert


# Names of the community list that are wrong.
CORRECTED = {
    # The wrong way round: __setargv (0x00619305) stores the count at 0x0086D7E8.
    "___argc": "___argv", "___argv": "___argc",
    # These belong to the type of the light: the light itself is the class with SetAssociatedBanger (named in its message), vtable 0x00647E5C.
    "??_7aiTrafficLight@@6B@": "??_7aiTrafficLightType@@6B@",
    "??0aiTrafficLight@@QAE@XZ": "??0aiTrafficLightType@@QAE@XZ",
    "??1aiTrafficLight@@QAE@XZ": "??1aiTrafficLightType@@QAE@XZ",
}


def community():
    """(address in mc2.exe, name, source)"""
    ref = ROOT / "docs/reference"
    for va, name in re.findall(r'MakeName\(0x([0-9A-Fa-f]+), "([^"]+)"\)', (ref / "web/mc2_symbols.idc").read_text()):
        yield int(va, 16), CORRECTED.get(name, name), "fireboyd78"
    for path in sorted((ref / "mc2hook/mc2hook/mc2hook").rglob("*")):
        if path.suffix not in (".h", ".cpp") or not {"age", "mcgame"} & set(path.parts):
            continue
        owner = func = ""
        for line in path.read_text(errors="replace").splitlines():
            for pattern in (r"declfield\(([\w:]+)\)\s*(?:=\s*|\()0x(\w+)", r"_(?:Type|Func)<.*>\s*\$?(\w+)\(0x(\w+)\)",
                            r"hook::Type<.*>\s*(\w+)\s*=\s*0x(\w+)"):
                for name, va in re.findall(pattern, line):
                    yield int(va, 16), name, "mc2hook"
            if m := re.match(r"\s*(?:class|struct)\s+(\w+)[^;]*$", line):
                owner = m[1]
            if (m := re.match(r"[^=;.]*?(~?\w+)\s*\([^;]*$|[^=;.]*?(~?\w+)\s*\([^;]*\)[^;]*\{", line)) and "hook::" not in line.split("(")[0]:
                func = m[1] or m[2]
            if m := re.search(r"hook::(Static)?Thunk<0x(\w+)>", line):
                yield int(m[2], 16), f"{owner}::{func}" if owner else func, "mc2hook"


def class_names(image, funcs):
    """Functions that only return a class name: the engine's virtual `char *GetClassName()`."""
    for va in funcs:
        if image.mem[va - BASE] == 0xB8 and image.mem[va + 5 - BASE] == 0xC3 and va + 1 in image.relocs:
            text = image.text(image.dword(va + 1), 64).split(b"\0")[0]
            if re.fullmatch(rb"[a-z]+[A-Z]\w+", text):
                yield va, text.decode() + "::GetClassName"


def message_names(image, funcs):
    """Functions named by their own messages ("sndVoice::Play - ..."): the only user of that name, and it uses no other."""
    users, uses = collections.defaultdict(set), collections.defaultdict(set)
    for at in image.relocs:
        if TEXT <= at < TEXT_END and TEXT_END <= image.dword(at) < BASE + len(image.mem):
            text = image.text(image.dword(at), 96).split(b"\0")[0]
            if m := re.match(rb"\W*([a-z]+[A-Z]\w+(?:::\w+)*::~?\w+)", text):
                va, name = funcs[bisect.bisect_right(funcs, at) - 1], m[1].decode()
                users[name].add(va)
                uses[va].add(name)
    for name, places in users.items():
        if len(places) == 1 and len(uses[min(places)]) == 1:
            yield min(places), name


def crt(image):
    text = bytes(image.mem[TEXT - BASE:TEXT_END - BASE])
    lib = (pathlib.Path(CFG["vc7"]) / "lib/libc.lib").read_bytes()
    at, found = 8, collections.defaultdict(set)  # fprintf and fwprintf differ only in what they call: both names count
    while at + 60 <= len(lib):
        size = int(lib[at + 48:at + 58])
        obj = lib[at + 60:at + 60 + size]
        at += 60 + size + (size & 1)
        if obj[:2] != b"\x4C\x01":
            continue
        _, _, _, symtab, nsym, opt, _ = struct.unpack_from("<HHIIIHH", obj)
        i = 0
        while i < nsym:
            raw, value, sec, kind, storage, aux = struct.unpack_from("<8sIhHBB", obj, symtab + 18 * i)
            i += 1 + aux
            if kind != 0x20 or sec <= 0 or value or storage != 2:
                continue
            if raw[:4] == bytes(4):
                pos = symtab + 18 * nsym + struct.unpack_from("<I", raw, 4)[0]
                raw = obj[pos:obj.index(b"\0", pos)]
            length, ptr, rel, _, nrel = struct.unpack_from("<IIIIH", obj, 20 + opt + 40 * (sec - 1) + 16)
            code, last, parts = obj[ptr:ptr + length], 0, []
            for off in sorted(struct.unpack_from("<I", obj, rel + 10 * k)[0] for k in range(nrel)):
                parts.append(code[last:off])
                last = off + 4
            parts.append(code[last:])
            if len(max(parts, key=len)) < 12:  # too little fixed code to be proof
                continue
            anchor = max(parts, key=len)
            before = sum(len(p) + 4 for p in parts[:parts.index(anchor)])
            pattern, hits, pos = re.compile(b".{4}".join(map(re.escape, parts)), re.S), [], text.find(anchor)
            while pos >= 0:
                if pos >= before and pattern.match(text, pos - before):
                    hits.append(pos - before)
                pos = text.find(anchor, pos + 1)
            if len(hits) == 1:
                found[TEXT + hits[0]].add(raw.rstrip(b"\0").decode())
    return found


def main():
    target = pathlib.Path(CFG["exe"])
    image, old = Image(target), Image(target.with_name("mc2.exe"))
    funcs, crt_names, convert = starts(image, ghidra_starts(target.name)), crt(image), to_target(image, old)
    names, lost, known = {(va, name): "crt" for va, all_names in crt_names.items() for name in all_names}, 0, set(funcs)
    names |= {(va, name): "exe" for va, name in class_names(image, funcs)}
    names |= {(va, name): "message" for va, name in message_names(image, funcs)}
    for va, name, source in community():
        at = convert(va)
        if at is None or at < TEXT_END and at not in known:
            lost += 1
        elif at not in crt_names:
            names.setdefault((at, name), source)
    out = ROOT / "docs/evidence"
    out.mkdir(parents=True, exist_ok=True)
    funcs = [va for va in funcs if va not in NOT_STARTS]
    funcs = [va for before, va in zip([0, *funcs], funcs) if not jump_table(image, before, va)]
    (out / "functions.tsv").write_text("addr\n" + "".join(f"{a:08x}\n" for a in funcs))
    (out / "names.tsv").write_text("addr\tname\tsource\n" + "".join(f"{a:08x}\t{n}\t{s}\n" for (a, n), s in sorted(names.items())))
    print(f"{len(funcs)} functions, {len(crt_names)} CRT functions, {len(names) - len(crt_names)} other names, {lost} not placed")


if __name__ == "__main__":
    main()
