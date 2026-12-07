#!/usr/bin/env python3
"""mkorder.py <functions.tsv> <built samp.dll> <out.order> [cut_va]: write the linker /ORDER file that lays out
.text in R5's order (phase 2, step P1). Functions come from compare.py --list, sorted by original_va, up to cut_va
(R5's first lzma function: lzma.lib and everything after it keeps the linker's natural order).
Functions with byte-identical R5 bodies (getters, empty dtors...) are assigned to R5 slots by call-site evidence
first: a matched caller's E8/E9 at offset d in our build and in R5 names the callee's R5 address.
C names are written without their leading underscore (link.exe adds it). $L funclets and __ehhandler$ thunks
are not COMDATs and are skipped. Usage (wD): mkorder.py functions.tsv build/binaries/Release/samp.dll source/saco.order 100bc7c0"""
import csv,sys,struct,pefile,collections
tsv,bdll,out=sys.argv[1:4]
CUT=int(sys.argv[4],16) if len(sys.argv)>4 else 1<<40
def text(p):
    pe=pefile.PE(p,fast_load=True); s=[x for x in pe.sections if x.Name.startswith(b'.text')][0]
    return pe.OPTIONAL_HEADER.ImageBase+s.VirtualAddress, s.get_data()
O,oc=text('/home/ubuntu/r5-original/samp.dll'); B,bc=text(bdll)
rows=[r for r in csv.DictReader(open(tsv),delimiter='\t')]
start={int(r['rebuilt_va'],16):r for r in rows}
votes=collections.defaultdict(collections.Counter)
for r in rows:
    if not r['original_va']: continue
    b,o,n=int(r['rebuilt_va'],16),int(r['original_va'],16),int(r['size'])
    for d in range(n-4):
        op=bc[b-B+d]
        if op not in (0xE8,0xE9) or oc[o-O+d]!=op: continue
        tb=b+d+5+struct.unpack_from('<i',bc,b-B+d+1)[0]; to=o+d+5+struct.unpack_from('<i',oc,o-O+d+1)[0]
        if tb in start: votes[tb][to]+=1
va={r['name']:int(r['original_va'],16) for r in rows if r['original_va']}
groups=collections.defaultdict(list)
for r in rows:
    if r['original_va'] and int(r['size'])<=64:
        o=int(r['original_va'],16); groups[bytes(oc[o-O:o-O+int(r['size'])])].append(r)
moved=0
for g in groups.values():
    if len(g)<2: continue
    slots={int(r['original_va'],16) for r in g}; free=set(slots); todo=[]
    for r in g:
        c=votes.get(int(r['rebuilt_va'],16))
        if c and len(c)==1 and next(iter(c)) in free:
            t=next(iter(c)); free.discard(t)
            if t!=va[r['name']]: moved+=1
            va[r['name']]=t
        else: todo.append(r)
    for r in todo:
        if va[r['name']] in free: free.discard(va[r['name']])
        else: todo2=r; t=min(free); free.discard(t); va[r['name']]=t; moved+=1
names=sorted((v,n) for n,v in va.items() if v<CUT and not n.startswith(('$L','__ehhandler$')))
seen=set(); lines=[]
for v,n in names:
    if n not in seen: seen.add(n); lines.append(n if n.startswith('?') or not n.startswith('_') else n[1:])  # link adds the C underscore
open(out,'w').write('\n'.join(lines)+'\n'); print('order',len(lines),'reassigned',moved)
