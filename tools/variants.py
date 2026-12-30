"""Try several versions of a piece of code and rank them by how far the function is from retail.

    import sys; sys.path.insert(0, 'tools'); from variants import go
    go('src/age/vehicle/axle.c', 0x574610, 'vehAxle::Update', old_text, [new_text, ...])

old_text must occur exactly once in the file. The file itself is not changed. "diff 0" can still differ in
operands such as addresses: match.py decides.
"""
import bisect, difflib, pathlib, concurrent.futures as cf
import match as M, show

read = M.load_exe()
starts = [int(x, 16) for x in (M.ROOT / 'docs/evidence/functions.tsv').read_text().split()[1:]]


def go(src, va, name, old, variants, show_below=30):
    src = pathlib.Path(src)
    text = src.read_text()
    assert text.count(old) == 1, (name, text.count(old))
    want = show.lines(read(va, starts[bisect.bisect_right(starts, va)] - va))

    def one(k):
        f = src.parent / f'var_{va:x}_{k}{src.suffix}'
        f.write_text(text.replace(old, variants[k]))
        try:
            obj, err = M.compile_file(f)
        finally:
            f.unlink()
        if obj is None:
            return 999, k, err[-300:]
        obj = M.Object(obj)
        code, relocs = obj.section(*obj.functions[M.find(obj.functions, name)[-1]])
        diff = [l for l in difflib.ndiff(show.lines(code, [x[0] for x in relocs]), want) if l[0] in '+-']
        return len(diff), k, ' | '.join(diff)

    with cf.ThreadPoolExecutor(4) as pool:
        result = sorted(pool.map(one, range(len(variants))))
    for n, k, diff in result:
        print(f'{name} variant {k} diff {n}', diff if n < show_below or n == 999 else '')
    return result
