"""Reorder a function until it matches: declarations, factors, terms and independent neighbouring statements.

    python -I tools/permute.py FILE SECONDS 0xVA...

Only for a function that already has the right shape and differs in registers, stack slots or operand order.
It never changes what is computed beyond float rounding. The best version found is written back to FILE: read it, tidy it, and run match.py.
If nothing improves at all, the order is not the cause; look for a missing inline method or local variable.
"""
import sys,re,random,subprocess,os,pathlib,bisect,difflib,time,concurrent.futures as cf,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import match as M, show
src=pathlib.Path(sys.argv[1]).resolve(); T=float(sys.argv[2]); vas=[int(x,16) for x in sys.argv[3:]]
read=M.load_exe(); starts=[int(x,16) for x in open(M.ROOT/'docs/evidence/functions.tsv').read().split()[1:]]
text=src.read_text(); D=src.parent/f"_perm_{src.stem}"; D.mkdir(exist_ok=True)
vc=pathlib.Path(M.CFG['vc7']); env=dict(os.environ,INCLUDE=f"{vc/'include'};{vc/'PlatformSDK/Include'};{vc/'PlatformSDK/Include/prerelease'}",PATH=f"{vc/'bin'};{os.environ['PATH']}")
head=text[:re.search(r'^// 0x',text,re.M).start()]
A=r'-?[A-Za-z_][\w.]*(?:\[\w+\])?(?![\w.(])|\d[\d.e-]*f'; P=rf'(?:{A})(?: \* (?:{A}))*'
def mutate(b):
    for _ in range(random.choice((1,1,1,2,3))):
        k=random.random()
        if k<.55: ms=[m for m in re.finditer(rf'(?=(?<![\w.])({A}) \* ({A}))',b)]
        elif k<.75: ms=[m for m in re.finditer(rf'(?=(?:(?<== )|(?<=\())({P}) \+ ({P})(?=[;)]| [+-]))',b)]
        elif k<.9:
            ds=[m for m in re.finditer(r'^\tfloat ((?:\w+, )+\w+);',b,re.M)]
            if ds:
                m=random.choice(ds); v=m[1].split(', '); i,j=random.sample(range(len(v)),2); v[i],v[j]=v[j],v[i]; b=b[:m.start(1)]+', '.join(v)+b[m.end(1):]
            continue
        else:
            L=b.split('\n'); i=random.randrange(len(L)-1); r=re.compile(r'\t+(?:float )?([\w.]+) (?:[-+*]?=) (.*);$'); x,y=r.match(L[i]),r.match(L[i+1])
            if x and y and L[i].count('\t')==L[i+1].count('\t') and x[1]!=y[1] and not re.search(rf'\b{re.escape(x[1])}\b',y[2]) and not re.search(rf'\b{re.escape(y[1])}\b',x[2]): L[i],L[i+1]=L[i+1],L[i]; b='\n'.join(L)
            continue
        if ms:
            m=random.choice(ms); b=b[:m.start(1)]+m[2]+b[m.end(1):m.start(2)]+m[1]+b[m.end(2):]
    return b
def run(va):
    m=re.search(r'// 0x%08X\n([^\n]*)\n\{\n(.*?)^\}\n'%va,text,re.S|re.M); pre=text[text.rfind('\n}\n',0,m.start())+3:m.start()] if m.start()>len(head) else ''
    pre='' if '// 0x' in pre else pre
    name=re.search(r'([\w:]+)\(',m[1])[1]; want=show.lines(read(va,starts[bisect.bisect_right(starts,va)]-va)); d=D/f'{va:x}'; d.mkdir(exist_ok=True)
    def score(bs):
        for f in d.glob('*'): f.unlink()
        for i,b in enumerate(bs): (d/f'v{i}.cpp').write_text(head+pre+m[1]+'\n{\n'+b+'}\n')
        subprocess.run([str(vc/'bin/cl.exe'),*M.FLAGS,f'/I{M.ROOT/"src"}',f'/I{M.ROOT/"src/age"}',f'/I{src.parent}',*[f'v{i}.cpp' for i in range(len(bs))]],cwd=d,env=env,capture_output=True)
        r=[]
        for i in range(len(bs)):
            o=d/f'v{i}.obj'
            if not o.exists(): r.append(9999); continue
            o=M.Object(o); f=[x for x in M.find(o.functions,name)]
            c,rel=o.section(*o.functions[f[0]]); a=show.lines(c,[x[0] for x in rel])
            sm=difflib.SequenceMatcher(None,a,want,False); r.append(len(a)+len(want)-2*sum(x.size for x in sm.get_matching_blocks()))
        return r
    pool=[(score([m[2]])[0],m[2])]; first=pool[0][0]; seen={m[2]}; end=time.time()+T
    while pool[0][0] and time.time()<end:
        bs=[]
        for _ in range(400):
            b=mutate(random.choice(pool)[1])
            if b not in seen: seen.add(b); bs.append(b)
            if len(bs)==24: break
        if not bs: break
        pool=sorted(pool+list(zip(score(bs),bs)),key=lambda x:x[0]+random.random()*.5)[:10]
        pool.sort(key=lambda x:x[0])
    return va,name,first,pool[0]
try:
    with cf.ThreadPoolExecutor(8) as ex: R=list(ex.map(run,vas))
finally:
    shutil.rmtree(D)
for va,name,f,(n,b) in R:
    print(f'{va:#x} {name} {f} -> {n}')
    if n<f:
        m=re.search(r'// 0x%08X\n([^\n]*)\n\{\n(.*?)^\}\n'%va,text,re.S|re.M); text=text[:m.start(2)]+b+text[m.end(2):]
src.write_text(text)
