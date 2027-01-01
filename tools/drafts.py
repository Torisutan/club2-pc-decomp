"""Measure how far every function of docs/wip is from retail, with the headers as they are now.

    python -I tools/drafts.py PART OF      (parts can run side by side: 0 8, 1 8, ...; each takes about a minute)

Each tagged function is put into a copy of the source file whose functions are next to it, at its place by address,
with the includes of its draft file that are missing there.
One line each: differing lines, address, name, file. "draft file alone": it compiles only that way, which can
change a few lines. 9999: it does not compile (the reason in the draft file follows), 8888: no such symbol,
5000: too large to compare. 0 can still have wrong operands: match.py decides.
"""
import sys, re, difflib, bisect, pathlib, concurrent.futures as cf
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import match as M, show
read=M.load_exe(); starts=[int(x,16) for x in (M.ROOT/'docs/evidence/functions.tsv').read_text().split()[1:]]
size=lambda va: starts[bisect.bisect_right(starts,va)]-va
src=[]  # (path,text,[(va,pos)])
for p in M.sources():
    t=p.read_text(); src.append((p,t,sorted((int(m[1],16),m.start()) for m in M.TAG.finditer(t) if int(m[1],16)<0x619170)))
jobs=[]
for w in sorted(pathlib.Path('docs/wip').rglob('*.c*')):
    t=w.read_text()
    for m in M.TAG.finditer(t):
        va=int(m[1],16); e=re.search(r'\n\}[ \t]*\n',t[m.end():]+'\n')
        if not e: continue
        body=t[m.start():m.end()+e.end()]
        best=None
        for p,s,tags in src:
            if not tags: continue
            k=bisect.bisect_left(tags,(va,0))
            lo=tags[k-1][0] if k else None; hi=tags[k][0] if k<len(tags) else None
            d=min(abs(va-x) for x in (lo,hi) if x)
            if best is None or d<best[0]: best=(d,p,s,tags,k)
        if va in [a for a,_ in best[3]]: continue
        jobs.append((va,m[2],w.stem,body,best,re.findall(r'^#include[^\n]*',t,re.M),t))
def pos_in_jobs(j):  # an address can stand twice in a draft file
    return next(i for i, x in enumerate(jobs) if x is j)


def one(j):
    va,name,w,body,(d,p,s,tags,k),includes,whole=j
    pos=tags[k][1] if k<len(tags) else len(s)
    while pos>0 and pos<len(s) and s[:pos].split('\n')[-2].startswith('//'): pos=s.rfind('\n',0,pos-1)+1
    last=max((m.end() for m in re.finditer(r'^#include[^\n]*',s[:pos],re.M)),default=0)
    more=''.join('\n'+i for i in includes if i.split()[1] not in s and i.split()[1]!=f'"{p.stem}.h"')
    f=p.parent/f'var_{w}_{pos_in_jobs(j)}{p.suffix}'
    for text,note in ((s[:last]+more+s[last:pos]+body+'\n'+s[pos:],''),(whole,' (draft file alone)')):
        f.write_text(text)
        try: o,e=M.compile_file(f)
        finally: f.unlink()
        if o: break
    if not o: return 9999,va,name,p.name,(re.findall(r'error C\d+: [^\n]*',e) or [''])[0][:90]
    o=M.Object(o); syms=M.find(o.functions,name)
    n=size(va); th=show.lines(read(va,n)); r=[]
    for sy in syms:
        code,rel=o.section(*o.functions[sy]); r.append(sum(l[0] in '+-' for l in difflib.ndiff(show.lines(code,[x[0] for x in rel]),th)) if len(code)<2.5*n and n<8000 else 5000)
    return min(r,default=8888),va,name,p.name,f'{n} bytes{note}'
if __name__=='__main__':
    part,of=int(sys.argv[1]),int(sys.argv[2])
    with cf.ThreadPoolExecutor(3) as pool:
        for r in pool.map(one,jobs[part::of]): print(r[0],f'{r[1]:08X}',*r[2:],flush=True)
