#!/usr/bin/env python3
"""rdord.py <repo> [obj]: .rdata items (strings/consts/tables) of our build whose bytes sit at a different address in R5.
For each misplaced item: our address, R5 address (where its exact bytes are found nearest), object, symbol, text."""
import pefile,re,sys,bisect
repo=sys.argv[1]; want=sys.argv[2] if len(sys.argv)>2 else None
o=pefile.PE(repo+'/original/samp.dll'); b=pefile.PE(repo+'/build/binaries/Release/samp.dll')
s=o.sections[1]; va=s.VirtualAddress; n=s.Misc_VirtualSize
A=o.get_data(va,n); B=b.get_data(va,n)
syms=[]
for l in open(repo+'/build/binaries/Release/samp.map',errors='ignore'):
    m=re.match(r'\s*0002:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+(.*)',l)
    if m: syms.append((int(m.group(2),16)-0x10000000-va,m.group(1),m.group(3).split()[-1]))
syms.sort()
for i,(off,nm,ob) in enumerate(syms):
    if off<0 or off>=n: continue
    end=syms[i+1][0] if i+1<len(syms) else n
    size=min(end-off,256)
    if size<=0 or A[off:off+size]==B[off:off+size]: continue
    if want and want not in ob: continue
    item=B[off:off+size]
    core=item.rstrip(b'\0') or item
    hits=[m.start() for m in re.finditer(re.escape(core),A)] if len(core)>=4 else []
    best=min(hits,key=lambda h:abs(h-off)) if hits else None
    txt=core[:40].decode('latin1').encode('unicode_escape').decode() if nm.startswith('??_C@') else ''
    print(f"ours {va+off+0x10000000:08x} R5 {('%08x'%(va+best+0x10000000)) if best is not None else '   ?    '} d={'%+d'%(best-off) if best is not None else '?':>6} {size:4d} {ob:22s} {nm[:50]} {txt}")
