"""Put the drafts of docs/wip into copies of the source files, so that everything can be linked.

    python -I tools/compose.py [PART OF]

Writes build/exe/src/ (the sources with their drafts) and build/exe/obj/. A draft stands at its place by address. If a file does not compile
with all of its drafts, the one at the first error gets the text that stands above it in the draft file (helpers, statics), then it is left out.
What fits nowhere is listed with the first error in build/exe/left_PART.txt. src/ and docs/wip are only read.
"""
import bisect, collections, concurrent.futures, hashlib, os, pathlib, re, subprocess, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import match as M

OUT = M.ROOT / "build/exe"
INCLUDE = re.compile(r"^#include[^\n]*", re.M)


def compile_text(path, text):
    """Compile text as if it were the source file `path`: (object or None, first error)."""
    rel = path.relative_to(M.ROOT / "src")
    copy, obj = OUT / "src" / rel, (OUT / "obj" / rel).with_suffix(".obj")
    for p in (copy, obj):
        p.parent.mkdir(parents=True, exist_ok=True)
    # the copy stands in another folder; /I of the old one would make <string.h> find data/string.h
    beside = lambda m: f'{m[1]}"{(path.parent / m[2]).as_posix()}"' if (path.parent / m[2]).exists() else m[0]
    text = re.sub(r'^([ \t]*#[ \t]*include[ \t]*)"([^"\n]+)"', beside, text, flags=re.M)
    copy.write_text(text)
    stamp, now = obj.with_suffix(".md5"), M.fingerprint(path, {}) + hashlib.md5(text.encode()).hexdigest() + headers()
    if obj.exists() and stamp.exists() and stamp.read_text() == now:
        return obj, ""
    stamp.unlink(missing_ok=True)
    vc = pathlib.Path(M.CFG["vc7"])
    flags = ["/TC" if f == "/TP" and rel.parts[0] == "zlib" else f for f in M.FLAGS]
    env = dict(os.environ, INCLUDE=f"{vc / 'include'};{vc / 'PlatformSDK/Include'};{vc / 'PlatformSDK/Include/prerelease'}", PATH=f"{vc / 'bin'};{os.environ['PATH']}")
    try:
        run = subprocess.run([str(vc / "bin/cl.exe"), *flags, f"/I{M.ROOT / 'src'}", f"/I{M.ROOT / 'src/age'}", f"/Fo{obj}", str(copy)],
                             cwd=path.parent, env=env, capture_output=True, text=True, errors="replace", timeout=25)
    except subprocess.TimeoutExpired:
        return None, "the compiler does not finish"
    if run.returncode:
        obj.unlink(missing_ok=True)
        return None, (re.findall(r"(?:\(\d+\) : )?(?:fatal )?error C\d+: [^\n]*", run.stdout) or [run.stdout[-200:]])[0]
    stamp.write_text(now)
    return obj, ""


_headers = []


def headers():
    """Hash of every header: drafts bring includes that the source file does not have."""
    if not _headers:
        total = hashlib.md5()
        for p in sorted((M.ROOT / "src").rglob("*.h")):
            total.update(p.read_bytes())
        _headers.append(total.hexdigest())
    return _headers[0]


def items(text):
    """[(name, text)] of the declarations and helper functions at the top level of text"""
    out, lines, depth = [], [], 0
    for line in text.split("\n"):
        if not lines and (not line.strip() or line.startswith(("//", "#include"))):
            continue
        lines.append(line)
        code = re.sub(r'"(\\.|[^"\\])*"|\'(\\.|[^\'\\])*\'|//.*', "", line)
        depth += code.count("{") - code.count("}")
        code = code.rstrip()
        if depth == 0 and (code.endswith((";", "}")) or lines[0].startswith("#") and not line.endswith("\\")):
            whole = "\n".join(lines)
            head = re.sub(r"//.*", "", whole)
            m = (re.match(r"\s*enum\s*\{\s*(\w+)", head) or re.match(r"\s*#\s*define\s+(\w+)", head) or re.match(r"\s*(?:typedef\s+)?(?:struct|class|enum|union)\s+(\w+)[^;(]*\{", head)
                 or re.match(r"[^={;(]*?([\w:~]+)\s*(?:\[[^={;]*)?[=;]", head) or re.match(r"[^={;]*?([\w:~]+)\s*\(", head))
            # a declaration can stand twice, and the source can have the function further down
            twice = code.endswith(");") and "{" not in head and not head.startswith("static") or head.startswith("extern")
            out.append((m[1] if m and not twice else "", whole))
            lines = []
    return out


def has(text, name):
    """Whether the source declares name at its top level"""
    return bool(name) and (re.search(rf"^enum\b[^}};]*\b{re.escape(name)}\b", text, re.M) is not None or any(re.search(rf"(?<![\w:]){re.escape(name)}(?!\w)", line.split("//")[0]) for line in text.split("\n") if line[:1] not in ("\t", " ", "/", "}")))


def drafts(texts):
    """source file -> [(address, name, function, helpers above it, includes, draft file)]"""
    places = {p: sorted(int(m[1], 16) for m in M.TAG.finditer(t) if int(m[1], 16) < M.CODE_END) for p, t in texts.items()}
    have = {va for tags in places.values() for va in tags}
    jobs, seen = collections.defaultdict(list), set()
    for wip in sorted((M.ROOT / "docs/wip").rglob("*.c*")):
        text, done, helpers = wip.read_text(), 0, ()
        for m in M.TAG.finditer(text):
            va, end = int(m[1], 16), re.search(r"\n\}[ \t]*(?=\n|$)", text[m.end():])
            if m.start() < done or not end:
                continue
            helpers += tuple(items(text[done:m.start()]))
            done = m.end() + end.end()
            if va in have or va in seen:
                continue
            seen.add(va)

            def distance(tags):
                k = bisect.bisect_left(tags, va)
                return min(abs(va - x) for x in tags[max(k - 1, 0):k + 1])
            same = [p for p in texts if places[p] and p.stem.lower() == wip.stem.lower()]  # the draft file is called like its source (git and the disk can differ in case), if that is near
            nearest = lambda files: min(files, key=lambda p: distance(places[p]))
            home = nearest([p for p in same if distance(places[p]) < 0x2000] or [p for p in texts if places[p]])
            jobs[home].append((va, m[2], text[m.start():done], helpers, tuple(i for i in INCLUDE.findall(text) if not re.search(r"\.c(pp)?\"", i)) + (("#include <malloc.h>",) if "_alloca(" in text else ()), wip.name))
    return jobs


def build(text, jobs):
    """text with the drafts at their places, and the lines of each. jobs: [(draft, whether the text above it comes too)]"""
    tags = [(int(m[1], 16), m.start()) for m in M.TAG.finditer(text) if int(m[1], 16) < M.CODE_END]
    places = collections.defaultdict(list)
    for job, whole in sorted(jobs):
        pos = next((at for va, at in tags if va > job[0]), len(text))
        while 0 < pos < len(text) and text[:pos].split("\n")[-2].startswith("//"):
            pos = text.rfind("\n", 0, pos - 1) + 1
        places[pos].append((job, whole))
    includes = [i for job, _ in jobs for i in job[4]]
    more = [i for i in dict.fromkeys(includes) if i.split()[1] not in text]
    first = min(places, default=len(text))
    top = max((m.end() for m in INCLUDE.finditer(text[:first])), default=0)
    out, spans, helpers = text[:top] + "".join("\n" + i for i in more) + "\n", [], set()
    last = top
    for pos in sorted(places):
        out += text[last:pos]
        last = pos
        for job, whole in places[pos]:
            start = out.count("\n")
            for name, item in job[3] if whole else ():
                if item not in helpers and not has(text, name):
                    helpers.add(item)
                    out += "\n" + item + "\n"
            out += "\n" + job[2] + "\n\n"
            spans.append((start, out.count("\n"), job))
    return out + text[last:], spans


def compose(path, text, jobs):
    """[(draft, error)] of the drafts that do not fit"""
    state, left, seconds = {job: False for job in sorted(jobs)}, {}, True
    while True:
        full, spans = build(text, list(state.items()))
        obj, error = compile_text(path, full)
        if obj:
            if left and seconds:  # some can have needed another one
                seconds = False
                for job in list(left):
                    for whole in (False, True):
                        if compile_text(path, build(text, [*state.items(), (job, whole)])[0])[0]:
                            state[job] = whole
                            del left[job]
                            break
                continue
            return sorted(left.items())
        if not state:
            return [((0, path.name, "", (), (), path.name), "without drafts: " + error)]
        line = re.match(r"\((\d+)\)", error)
        bad = next((job for start, end, job in spans if line and start <= int(line[1]) <= end + 1), None)
        if bad is None:  # no line, or it is in the source: the draft whose absence helps
            bad = next((job for job in state if compile_text(path, build(text, [x for x in state.items() if x[0] is not job])[0])[0]), list(state)[-1])
            left[bad] = error
            del state[bad]
        elif state[bad]:
            left[bad] = error
            del state[bad]
        else:
            state[bad] = True


if __name__ == "__main__":
    part, of = map(int, sys.argv[1:3]) if sys.argv[1:] else (0, 1)
    texts = {p: p.read_text() for p in M.sources()}
    jobs = drafts(texts)
    mine = [p for i, p in enumerate(sorted(texts, key=lambda p: (-len(jobs.get(p, ())), p))) if i % of == part]
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        left = [x for r in pool.map(lambda p: compose(p, texts[p], jobs.get(p, [])), mine) for x in r]
    (OUT / f"left_{part}.txt").write_text("".join(f"{j[0]:08X} {j[1]} {j[5]}: {e}\n" for j, e in sorted(left)))
    print(f"{len(mine)} files, {sum(len(jobs.get(p, ())) for p in mine)} drafts, {len(left)} do not fit")
