"""Functions without a tag that the compiler makes from our source: deleting destructors, inline methods and templates of headers.

    python -I tools/generated.py [--open]      (--open lists the ones that differ)

Nobody writes an address above them, so this follows the references: an exact function (or one found here) names a function or a
vtable, and the operand in the exe says where that is. What stands there counts if it has the same bytes and length and every operand
is right. progress.py adds these to the tagged functions.
"""
import bisect, collections, concurrent.futures, pathlib, struct, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import match


def same(read, starts, code, relocs, va):
    """Whether the exe has this code at va, up to the next function, operands left out."""
    after = bisect.bisect_right(starts, va)
    if after >= len(starts) or starts[after - 1] != va or va + len(code) > starts[after]:
        return False
    ours, theirs = bytearray(code), bytearray(read(va, len(code)))
    for at, _, _ in relocs:
        ours[at:at + 4] = theirs[at:at + 4] = bytes(4)
    return ours == theirs and not read(va + len(code), starts[after] - va - len(code)).strip(b"\x90\xCC")


def generated():
    """({address: symbol} of the functions found, {address: symbol} of those that differ)"""
    read, files = match.load_exe(), match.sources()
    starts = [int(line, 16) for line in (match.ROOT / "docs/evidence/functions.tsv").read_text().split()[1:]]
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        objects = [(src, match.Object(path)) for src, (path, _) in zip(files, pool.map(match.compile_file, files, [{}] * len(files))) if path]
    operands, tags, places = match.Operands(read, starts), set(), {}
    defined, todo = collections.defaultdict(list), []  # symbol -> where; (object, section, offset, address, is code)
    for src, obj in objects:
        own = set()
        for va, name, symbol in match.tagged(obj, src.read_text()):
            tags.add(va)
            operands.owners[va].add(name)
            if symbol:
                own.add(symbol)
                operands.local[id(obj), symbol] = va
                if symbol not in obj.static:
                    operands.placed[symbol] = {va}
                    operands.sure.add(symbol)
                code, relocs = obj.section(*obj.functions[symbol])
                if same(read, starts, code, relocs, va):
                    todo.append((obj, *obj.functions[symbol], va, True))
        for name, value, sec in obj.symbols.values():
            if sec > 0 and name not in own and (name in obj.functions or name.startswith("??_7")):
                defined[name].append((obj, sec, value))
    for name in [name for name in defined if name.startswith("??_G")]:  # a vtable names ??_E, which stands for ??_G without new[]
        defined.setdefault("??_E" + name[4:], defined[name])
    found, differ, done = {}, {}, set()
    while todo:
        obj, sec, start, va, is_code = todo.pop()
        code, relocs = obj.section(sec, start)
        for at, (name, _, _), kind in relocs:
            if name not in defined or name in operands.sure or (id(obj), name) in operands.local:
                continue
            target = struct.unpack("<i", read(va + at, 4))[0] - struct.unpack_from("<i", code, at)[0]
            target = (target + va + at + 4 if kind == 0x14 else target) & 0xFFFFFFFF
            if (name, target) in done:
                continue
            done.add((name, target))
            for other, section, offset in defined[name]:
                if name.startswith("??_7"):
                    todo.append((other, section, offset, target, False))
                    break
                body, inner = other.section(section, offset)
                if same(read, starts, body, inner, target):
                    home = section, offset
                    if all(operands.check(other, home, target, a, symbol, k) is None for a, symbol, k in inner):
                        found.setdefault(target, name)
                        todo.append((other, section, offset, target, True))
                        break
            else:
                differ.setdefault(target, name)
    return {va: name for va, name in found.items() if va not in tags}, {va: name for va, name in differ.items() if va not in tags and va not in found}


if __name__ == "__main__":
    found, differ = generated()
    if "--open" in sys.argv:
        for va, name in sorted(differ.items()):
            print(f"0x{va:08X} {match.plain(name)[:60]}  {name[:90]}")
    print(f"{len(found)} functions made by the compiler are the same, {len(differ)} differ")
