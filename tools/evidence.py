"""Write docs/evidence/ from the two exes and the function lists of the open Ghidra project.

    python -I tools/evidence.py

functions.tsv  function starts of the match target
pairs.tsv      functions that are identical (operands masked) and unique in both builds: target address, mc2.exe address
crt.tsv        functions of VC7.0's libc.lib found in the target: address, symbol
"""
import collections, concurrent.futures, json, pathlib, re, struct, urllib.parse, urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
CFG = json.loads((ROOT / "local.json").read_text())
BASE, TEXT, TEXT_END = 0x400000, 0x401000, 0x62D000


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


def starts(program):
    query = urllib.parse.urlencode({"program": "/" + program, "limit": 20000})
    with urllib.request.urlopen(f"http://127.0.0.1:8089/find_functions?{query}", timeout=50) as reply:
        found = {int(f["address"], 16) for f in json.load(reply)["functions"] if not f["is_external"]}
    return sorted(a for a in found if TEXT <= a < TEXT_END)


def masked(image, funcs):
    """masked code -> addresses"""
    out = collections.defaultdict(list)
    for start, end in zip(funcs, funcs[1:] + [TEXT_END]):
        code, i = bytearray(image.mem[start - BASE:end - BASE]), 0
        while i < len(code):
            step = 1
            if start + i in image.relocs:
                step = 4
                code[i:i + 4] = bytes(len(code[i:i + 4]))
            elif code[i] in (0xE8, 0xE9) and i + 5 <= len(code):
                target = start + i + 5 + struct.unpack_from("<i", code, i + 1)[0]
                if TEXT <= target < TEXT_END:
                    step = 5
                    code[i + 1:i + 5] = bytes(4)
            i += step
        out[bytes(code).rstrip(b"\x90\xCC")].append(start)
    return out


def crt(image):
    text = bytes(image.mem[TEXT - BASE:TEXT_END - BASE])
    lib = (pathlib.Path(CFG["vc7"]) / "lib/libc.lib").read_bytes()
    at, found = 8, {}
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
                found[TEXT + hits[0]] = raw.rstrip(b"\0").decode()
    return found


def main():
    target = pathlib.Path(CFG["exe"])
    old = target.with_name("mc2.exe")
    with concurrent.futures.ThreadPoolExecutor() as pool:
        funcs, old_funcs = pool.map(starts, (target.name, old.name))
    image = Image(target)
    ours, theirs = masked(image, funcs), masked(Image(old), old_funcs)
    pairs = sorted((a[0], theirs[c][0]) for c, a in ours.items() if len(a) == 1 and len(theirs.get(c, ())) == 1)
    names = crt(image)
    out = ROOT / "docs/evidence"
    out.mkdir(parents=True, exist_ok=True)
    (out / "functions.tsv").write_text("addr\n" + "".join(f"{a:08x}\n" for a in funcs))
    (out / "pairs.tsv").write_text("addr\tmc2_exe\n" + "".join(f"{a:08x}\t{b:08x}\n" for a, b in pairs))
    (out / "crt.tsv").write_text("addr\tname\n" + "".join(f"{a:08x}\t{n}\n" for a, n in sorted(names.items())))
    print(f"{len(funcs)} functions, {len(pairs)} unique pairs, {len(names)} CRT functions")


if __name__ == "__main__":
    main()
