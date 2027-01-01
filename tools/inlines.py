"""Compare inline methods and compiler-made functions, which have no tag, with their copies in the exe.

    python -I tools/inlines.py

match.py does not look at their bodies. Our exact functions call them, so the operand of the call gives the retail address.
A difference here means that the body in the header is not what the original has, and it can keep every function that inlines it
from matching. One line each: address, size, differing lines (then the lines if there are few), number of calls, name, file.
"""
import sys, struct, collections, concurrent.futures as cf, difflib, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import match as M, show
read=M.load_exe(); files=M.sources()
with cf.ThreadPoolExecutor(4) as p: res=list(p.map(M.compile_file,files,[{}]*len(files)))
tags=set(); at_=collections.defaultdict(collections.Counter); defs=collections.defaultdict(list); tagged=set()
for s,(path,_) in zip(files,res):
    if not path: print('NO COMPILE',s); continue
    o=M.Object(path); own=set()
    for va,name,sym in M.tagged(o,s.read_text()):
        if not sym: continue
        own.add(sym); tagged.add(sym); code,rel=o.section(*o.functions[sym])
        for at,t,k in rel:
            if k==0x14 or (k==6 and t[0] in o.functions):
                add=struct.unpack_from('<i',code,at)[0]; r=struct.unpack('<i',read(va+at,4))[0]
                if k==0x14: r+=va+at+4
                at_[t[0]][(r-add)&0xffffffff]+=1
    for n,h in o.functions.items():
        if n not in own: defs[n].append((s,o,h))
ok=bad=0; seen=set()
for n,l in sorted(defs.items()):
    if n in tagged or n not in at_: continue
    for va,c in at_[n].items():
        bodies={}
        for s,o,h in l:
            code,rel=o.section(*h); b=bytearray(code)
            try: t=bytearray(read(va,len(b)))
            except SystemExit: continue
            for a,_,_ in rel: b[a:a+4]=t[a:a+4]=bytes(4)
            bodies.setdefault(bytes(b),(s,bytes(t),code,rel))
        if any(b==t for b,(s,t,_,_) in bodies.items()): ok+=1; continue
        if not bodies: continue
        bad+=1; b,(s,t,code,rel)=next(iter(bodies.items()))
        ours=show.lines(code,[x[0] for x in rel]); th=show.lines(read(va,len(code)))
        d=sum(x[0] in '+-' for x in difflib.ndiff(ours,th))
        print(f'{va:08X} {len(code):4} diff {d:3} calls {c} {M.plain(n)[:60]}  {n[:70]} {s.name}')
print('same',ok,'different',bad)
