"""Disassemble functions of the retail exe, with the names of docs/evidence/names.tsv.

    python -I tools/show.py 0xVA|NAME...
    python -I tools/show.py --diff FILE [0xVA...]     our code (-) against retail (+) for the functions of FILE that differ
"""
import bisect, collections, difflib, pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import capstone
import match


DISASSEMBLER = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def lines(code, relocs=()):
    """Instructions, with every address replaced by a word, so that ours and retail compare as text."""
    code = bytearray(code)
    for at in relocs:
        code[at:at + 4] = b"\x00\x00\x40\x00"
    out = []
    for i in DISASSEMBLER.disasm(bytes(code).rstrip(b"\x90\xCC"), 0):
        text = "function" if i.mnemonic == "call" and i.op_str[0] == "0" else re.sub(r"0x[4-8][0-9a-f]{5}\b", "address", i.op_str)
        out.append(f"{i.mnemonic:7} {'label' if i.mnemonic[0] == 'j' and text[0] == '0' else text}".rstrip())
    return out


def diff(path, wanted):
    read, src = match.load_exe(), pathlib.Path(path)
    obj, errors = match.compile_file(src)
    if obj is None:
        sys.exit(errors)
    obj, starts = match.Object(obj), [int(line, 16) for line in (match.ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    for va, name in match.TAG.findall(src.read_text()):
        va, symbol = int(va, 16), match.find(obj.functions, name)
        if symbol is None or wanted and va not in wanted:
            continue
        code, relocs = obj.section(*obj.functions[symbol])
        end = starts[bisect.bisect_right(starts, va)]
        ours, theirs = lines(code, [r[0] for r in relocs]), lines(read(va, end - va))
        if ours != theirs:
            print(f"\n{va:08X} {name}", *(line for line in difflib.ndiff(ours, theirs) if line[0] != "?"), sep="\n")


def main():
    if sys.argv[1:2] == ["--diff"]:
        return diff(sys.argv[2], [int(a, 16) for a in sys.argv[3:]])
    read = match.load_exe()
    rows = [line.split("\t") for line in (match.ROOT / "docs/evidence/names.tsv").read_text().splitlines()[1:]]
    starts = [int(line, 16) for line in (match.ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    names = collections.defaultdict(list)
    for va, name, _ in rows:
        names[int(va, 16)].append(name)

    def label(m):
        va = int(m[0], 16)
        if va in names:
            return f"{m[0]} <{names[va][0]}>"
        if 0x62D000 <= va < 0x662000:
            text = read(va, 48).split(b"\0")[0]
            if len(text) > 3 and all(32 <= c < 127 or c in (9, 10) for c in text):
                return f"{m[0]} {text.decode()!r}"
            return f"{m[0]} (float {struct.unpack('<f', read(va, 4))[0]:g}, double {struct.unpack('<d', read(va, 8))[0]:g})"
        return m[0]

    for arg in sys.argv[1:]:
        found = [int(arg, 16)] if arg.startswith("0x") else [va for va, all_names in names.items() if any(arg in n for n in all_names)]
        for va in found:
            k = bisect.bisect_right(starts, va)
            code = read(va, (starts[k] if k < len(starts) else va + 256) - va).rstrip(b"\x90\xCC")
            print(f"\n{va:08X} {' | '.join(names[va])} ({len(code)} bytes)")
            for i in DISASSEMBLER.disasm(code, va):
                print(f"  {i.address:08X}  {i.mnemonic:7} {re.sub(r'0x[0-9a-f]{6}(?![0-9a-f])', label, i.op_str)}")


if __name__ == "__main__":
    main()
