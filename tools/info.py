"""One line per function: size, name or the source file that has it, callers, vtable[slot], strings.

    python -I tools/info.py 0xVA... | 0xLO-0xHI...      (the index is cached in build/map/info.pkl; delete that after evidence.py)
"""
import sys,re,bisect,collections,struct,pathlib,pickle,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import evidence as E, match as M
cache=pathlib.Path('build/map/info.pkl'); cache.parent.mkdir(parents=True,exist_ok=True)
S=[int(x,16) for x in open('docs/evidence/functions.tsv').read().split()[1:]]; SS=set(S)
fn=lambda a:S[bisect.bisect_right(S,a)-1]
if cache.exists(): im,call,vt,strs=pickle.load(open(cache,'rb'))
else:
    im=E.Image(E.CFG['exe']); call=collections.defaultdict(set); vt=collections.defaultdict(list); strs=collections.defaultdict(list)
    for at in range(0x401000,0x62D000-5):
        if im.mem[at-E.BASE] in(0xE8,0xE9):
            t=at+5+struct.unpack_from('<i',im.mem,at+1-E.BASE)[0]
            if t in SS: call[t].add(fn(at))
    heads={im.dword(a) for a in im.relocs if 0x401000<=a<0x62D000 and 0x62D000<=im.dword(a)<0x662000}
    for a in sorted(im.relocs):
        v=im.dword(a)
        if a>=0x62D000 and v in SS:
            h=a
            while h not in heads and h-4 in im.relocs and h-4>=0x62D000: h-=4
            vt[v].append((h,(a-h)//4))
        elif 0x401000<=a<0x62D000 and 0x62D000<=v<0x700000:
            t=bytes(im.mem[v-E.BASE:v-E.BASE+60]).split(b'\0')[0]
            if len(t)>2 and all(31<c<127 or c in(9,10) for c in t): strs[fn(a)].append(t.decode())
    pickle.dump((im,call,vt,strs),open(cache,'wb'))
names=collections.defaultdict(list)
for l in open('docs/evidence/names.tsv').read().splitlines()[1:]:
    a,b,c=l.split('\t'); names[int(a,16)].append(M.plain(b)+'('+c+')')
tags={}
for p in pathlib.Path('src').rglob('*.c*'):
    for m in M.TAG.finditer(p.read_text()): tags[int(m[1],16)]=f'{m[2]} [{p.as_posix()}]'
for a in sys.argv[1:]:
    if '-' in a: lo,hi=(int(x,16) for x in a.split('-')); L=[s for s in S if lo<=s<hi]
    else: L=[fn(int(a,16))]
    for s in L:
        z=S[S.index(s)+1]-s
        print(f'{s:08X} {z:5}',('DONE '+tags[s]) if s in tags else ' '.join(names[s]) or '-','| callers',' '.join(f'{c:X}' for c in sorted(call[s])[:6])+('..%d'%len(call[s]) if len(call[s])>6 else ''),'| vt',' '.join(f'{h:X}[{i}]' for h,i in vt[s][:4]),'|',' '.join(repr(x[:40]) for x in strs[s][:5]))
