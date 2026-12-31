"""Disassemble retail functions in compact form (one line per block, constants and strings resolved).

    python -I tools/disasm.py 0xVA...
"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import evidence as E,bisect,re,struct
from capstone import *
im=E.Image(E.CFG['exe']); f=[int(x,16) for x in open(E.ROOT/'docs/evidence/functions.tsv').read().split()[1:]]; md=Cs(CS_ARCH_X86,CS_MODE_32)
def lab(m):
    v=int(m[0],16)
    if 0x62d000<=v<0x662000:
        t=bytes(im.mem[v-E.BASE:v-E.BASE+40]).split(b'\0')[0]
        if len(t)>2 and all(31<c<127 or c in(9,10) for c in t): return repr(t.decode())
        return m[0]+'{%g}'%struct.unpack('<f',bytes(im.mem[v-E.BASE:v-E.BASE+4]))[0]
    return m[0]
for a in sys.argv[1:]:
    a=int(a,16); b=f[bisect.bisect_right(f,a)]
    I=list(md.disasm(bytes(im.mem[a-E.BASE:b-E.BASE]).rstrip(b'\x90\xcc'),a)); J={int(i.op_str,16) for i in I if i.mnemonic[0]=='j' and i.op_str[:2]=='0x'}
    print('##',hex(a)); print(' | '.join((('\n@%x '%i.address) if i.address in J else '')+i.mnemonic+' '+re.sub(r'0x[0-9a-f]{6}\b',lab,i.op_str.replace('dword ptr ','').replace(' + ','+').replace('0x0','0')) for i in I))
