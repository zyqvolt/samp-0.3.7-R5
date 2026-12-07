#!/usr/bin/env python3
"""Byte-match a rebuilt samp.dll against the original SA-MP 0.3.7-R5 samp.dll.

For every function in the rebuilt DLL (start/size from the linker map) look for the same
bytes in the original .text. Absolute addresses (base relocations) and E8/E9 call/jmp
displacements are masked on both sides, since they move whenever code moves.
A function counts as matching when its masked bytes appear in the original at a function
start not already taken. Output: JSON for decompilati.onl (+ per-area breakdown).

Usage: compare.py <original.dll> <rebuilt.dll> <rebuilt.map> [--json out.json] [--list out.tsv] [--ida sampR5.dll.asm]
"""
import collections, json, re, struct, sys, hashlib
try:
    import capstone  # pip install capstone; without it the older byte scan is used
except ImportError:
    capstone = None

ORIG, BUILT, MAP = sys.argv[1:4]
opts = dict(zip(sys.argv[4::2], sys.argv[5::2]))


def load(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    optsz = struct.unpack_from("<H", d, pe + 20)[0]
    opt = pe + 24
    base = struct.unpack_from("<I", d, opt + 28)[0]
    reloc_rva, reloc_size = struct.unpack_from("<II", d, opt + 96 + 5 * 8)
    secs = []
    for i in range(nsec):
        o = opt + optsz + 40 * i
        name = d[o:o + 8].rstrip(b"\0").decode()
        vs, va, rs, ra = struct.unpack_from("<IIII", d, o + 8)
        secs.append((name, va, vs, ra, rs))

    def rva2off(rva):
        for _, va, vs, ra, rs in secs:
            if va <= rva < va + max(vs, rs):
                return ra + rva - va
        return None

    text = next(s for s in secs if s[0] == ".text")
    _, tva, tvs, tra, _ = text
    code = bytearray(d[tra:tra + tvs])
    mask = bytearray(len(code))
    # base relocations -> mask the 4 address bytes
    off = rva2off(reloc_rva); end = off + reloc_size
    while off < end:
        page, size = struct.unpack_from("<II", d, off)
        if size < 8: break
        for i in range((size - 8) // 2):
            e = struct.unpack_from("<H", d, off + 8 + 2 * i)[0]
            if e >> 12 == 3:
                r = page + (e & 0xFFF) - tva
                if 0 <= r < len(code):
                    for k in range(4):
                        if r + k < len(code): mask[r + k] = 1
        off += size
    return dict(base=base, tva=tva, code=code, mask=mask, raw=d, rva2off=rva2off)


if capstone:
    _cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    _cs.skipdata = True  # keep decoding past jump tables and other data inside .text


def masked(img, start, size):
    """Bytes with relocations and branch targets replaced by 0.

    Instructions are decoded, so an 0xE8/0xE9 byte inside another instruction (e.g. the disp8 of
    'mov esp, [ebp-0x18]' = 8b 65 e8) is not mistaken for a call. Masked: the rel32 of call/jmp (E8/E9)
    and of near jcc (0F 8x) whose target lies outside [start, start+size).
    """
    code, mask = img["code"], img["mask"]
    out = bytearray(code[start:start + size])
    for i in range(size):
        if mask[start + i]: out[i] = 0
    if not capstone:  # byte scan: may mistake an 0xE8/0xE9 operand byte for a call
        i = 0
        while i < size:
            if not mask[start + i] and out[i] in (0xE8, 0xE9) and i + 5 <= size:
                out[i + 1:i + 5] = b"\0\0\0\0"; i += 5
            else:
                i += 1
        return bytes(out)
    for ins in _cs.disasm(bytes(out), 0):  # decode with relocations zeroed: identical input on both sides
        i, b = ins.address, ins.bytes
        if len(b) == 5 and b[0] in (0xE8, 0xE9) and not any(mask[start + i + 1:start + i + 5]):
            out[i + 1:i + 5] = b"\0\0\0\0"
        elif len(b) == 6 and b[0] == 0x0F and 0x80 <= b[1] <= 0x8F:
            target = i + 6 + struct.unpack_from("<i", b, 2)[0]
            if not 0 <= target < size:
                out[i + 2:i + 6] = b"\0\0\0\0"
    return bytes(out)


orig, built = load(ORIG), load(BUILT)

# ---- rebuilt functions from the map file (section 0001 = .text)
syms = []
for line in open(MAP, encoding="latin-1"):
    m = re.match(r"\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f?)\s*(i?)\s*(\S*)", line)
    if m:
        off, name, rva_base, f, _, obj = m.groups()
        syms.append((int(off, 16), name, obj))
syms = sorted(x for x in syms if x[0] < len(built["code"]))
funcs = []
pre_data = {}  # built_off of next symbol -> unrelocated pre-symbol object data marker (<= 16 B)
for i, (off, name, obj) in enumerate(syms):
    nxt = syms[i + 1][0] if i + 1 < len(syms) else len(built["code"])
    size = nxt - off
    # drop alignment padding
    while size > 0 and built["code"][off + size - 1] in (0xCC, 0x90) and not built["mask"][off + size - 1]:
        size -= 1
    # cross-object tail: the next symbol belongs to another object whose contribution starts with unlabelled
    # data (e.g. exsup3's "VC20XC00" before __except_handler3). If the function ends in ret + int3 padding up
    # to a 4-byte boundary followed by <= 16 foreign bytes, those bytes are not part of this function.
    if size > 0 and i + 1 < len(syms) and syms[i + 1][2] != obj:
        bs = built["code"][off:off + size]
        for t in range(max(1, size - 16 - 3), size):
            pad = (4 - (off + t) % 4) % 4
            if bs[t - 1] == 0xC3 and pad and all(x == 0xCC for x in bs[t:t + pad]) \
                    and t + pad < size and not any(built["mask"][off + t:off + size]):
                if off + size == nxt:
                    pre_data[nxt] = bytes(bs[t + pad:size])
                size = t; break
    if size > 0:
        funcs.append((off, size, name, obj))


def area(obj):
    o = obj.lower()
    if ":" in o:  # lib:object
        lib = o.split(":")[0].removesuffix(".lib")
        return {"raknet": "RakNet", "zlib": "zlib", "lzma": "LZMA", "detours": "Detours",
                "libcmt": "C/C++ runtime", "libcpmt": "C/C++ runtime", "oldnames": "C/C++ runtime"}.get(lib, "Windows import stubs")
    if o.startswith(("dxut", "d3dutil", "dxutil", "dxstdafx")): return "DXUT"
    return "SA-MP client"


# ---- EH unwind funclets ($L...: e.g. lea ecx, [ebp-x]; jmp dtor) sit between the parent and its thunk.
# The thunk loads the parent's FuncInfo (mov eax, offset FuncInfo); its unwind map lists every funclet
# address in state order, so a matched thunk pairs the funclets of both sides entry by entry.
def unwind_actions(img, thunk_off):
    code = img["code"]
    if code[thunk_off] != 0xB8: return None
    fi = img["rva2off"](struct.unpack_from("<I", code, thunk_off + 1)[0] - img["base"])
    if fi is None: return None
    raw = img["raw"]
    magic, nstates, umap = struct.unpack_from("<III", raw, fi)
    if magic & 0xFFFFFFF0 != 0x19930520 or not 0 < nstates < 512: return None
    um = img["rva2off"](umap - img["base"])
    if um is None: return None
    return [struct.unpack_from("<iI", raw, um + 8 * i)[1] for i in range(nstates)]


# ---- index original: every byte position, keyed by first 12 masked bytes
ocode = orig["code"]
omasked = masked(orig, 0, len(ocode))
B, O = built["tva"] + built["base"], orig["tva"] + orig["base"]
unwind_vas = set()
for off, size, name, obj in funcs:
    if name.startswith("__ehhandler$"):
        acts = unwind_actions(built, off)
        if acts:
            unwind_vas.update(a for a in acts if a)

KEY = 12
index = collections.defaultdict(list)
for i in range(len(omasked) - KEY):
    index[omasked[i:i + KEY]].append(i)

taken = bytearray(len(ocode))
results = []
for off, size, name, obj in sorted(funcs, key=lambda f: -f[1]):  # big first: avoids small ones stealing spots
    mb = masked(built, off, size)
    hit = None
    # Defer __ehhandler$ thunks, EH unwind $L funclets (leaving non-unwind catch handlers in Pass 1),
    # and 5-byte E9 jmp stubs so they cannot steal aligned tails/slots before parent-driven EH pairing
    # and unaligned >= 8 B exact copies.
    if (name.startswith("__ehhandler$")
            or (name.startswith("$L") and (B + off) in unwind_vas)
            or (size == 5 and mb == b"\xe9\0\0\0\0")):
        hit = None
    elif size < 8:
        hit = None  # placed after the >= 8 B exact copies (see "deferred short functions")
    elif size >= KEY:
        for cand in index.get(mb[:KEY], ()):
            # short functions: only at a 16-byte aligned original start (avoids chance hits)
            if not any(taken[cand:cand + size]) and (size >= 48 or cand % 16 == 0) and masked(orig, cand, size) == mb:
                hit = cand; break
    else:
        # short functions: only at a free 16-byte aligned original start (avoids chance hits);
        # import thunks (jmp [__imp_X]) sit back to back, so any free thunk slot counts
        thunk = mb == b"\xff\x25\0\0\0\0"
        pos = omasked.find(mb)
        while pos != -1 and (any(taken[pos:pos + size]) or (pos % 16 and not thunk) or (thunk and not orig["mask"][pos + 2])
                             or masked(orig, pos, size) != mb):
            pos = omasked.find(mb, pos + 1)
        hit = pos if pos != -1 else None
    if hit is not None:
        taken[hit:hit + size] = b"\1" * size
    results.append((name, obj, area(obj), size, B + off, (O + hit) if hit is not None else None))

# ---- C++ EH handler thunks (__ehhandler$F: mov eax, FuncInfo; jmp __CxxFrameHandler) are tiny and
# never 16-byte aligned, so the scan above cannot place them. A matched parent F names its thunk in its
# prologue (push -1; [mov eax, fs:[0]; ...] push offset __ehhandler$F, or mov eax, offset; call __EH_prolog),
# so read the original thunk address from the parent.
def eh_ref(img, off):
    code, mask = img["code"], img["mask"]
    if off + 10 <= len(code) and code[off] == 0xB8 and mask[off + 1] and code[off + 5] == 0xE8:
        t = struct.unpack_from("<I", code, off + 1)[0] - img["base"] - img["tva"]
        if 0 <= t < len(code):
            return t
    if capstone:
        seen_neg1 = False
        for ins in _cs.disasm(bytes(code[off:min(off + 32, len(code))]), 0):
            b = ins.bytes
            pos = off + ins.address
            if b == b"\x6a\xff":
                seen_neg1 = True
            elif seen_neg1 and len(b) == 5 and b[0] == 0x68 and mask[pos + 1]:
                t = struct.unpack_from("<I", b, 1)[0] - img["base"] - img["tva"]
                if 0 <= t < len(code):
                    return t
            elif seen_neg1 and b[0] in (0xE8, 0xE9, 0xEB, 0xC2, 0xC3):
                break
        return None
    for i in range(off, min(off + 16, len(code) - 7)):
        if code[i] == 0x6A and code[i + 1] == 0xFF and code[i + 2] == 0x68 and mask[i + 3]:
            t = struct.unpack_from("<I", code, i + 3)[0] - img["base"] - img["tva"]
            if 0 <= t < len(code):
                return t
    return None


by_name = {r[0]: k for k, r in enumerate(results)}
for k, (name, obj, ar, size, va, hit) in enumerate(results):
    if hit is not None or not name.startswith("__ehhandler$"): continue
    pk = by_name.get(name[len("__ehhandler$"):])
    if pk is None or results[pk][5] is None: continue
    bo = eh_ref(built, results[pk][4] - built["base"] - built["tva"])
    oo = eh_ref(orig, results[pk][5] - orig["base"] - orig["tva"])
    if bo is None or oo is None or bo != va - built["base"] - built["tva"]: continue
    if 0 <= oo < len(ocode) - size and not any(taken[oo:oo + size]) and masked(orig, oo, size) == masked(built, bo, size):
        taken[oo:oo + size] = b"\1" * size
        results[k] = (name, obj, ar, size, va, orig["tva"] + orig["base"] + oo)

by_va = {r[4]: k for k, r in enumerate(results)}
for k, (name, obj, ar, size, va, hit) in enumerate(list(results)):
    if hit is None or not name.startswith("__ehhandler$"): continue
    ba = unwind_actions(built, va - built["base"] - built["tva"])
    oa = unwind_actions(orig, hit - orig["base"] - orig["tva"])
    if not ba or not oa or len(ba) != len(oa): continue
    for b_va, o_va in zip(ba, oa):
        fk = by_va.get(b_va)
        if fk is None or not b_va or not o_va or results[fk][5] is not None: continue
        fsize = results[fk][3]
        bo, oo = b_va - built["base"] - built["tva"], o_va - orig["base"] - orig["tva"]
        if 0 <= oo < len(ocode) - fsize and not any(taken[oo:oo + fsize]) and masked(orig, oo, fsize) == masked(built, bo, fsize):
            taken[oo:oo + fsize] = b"\1" * fsize
            r = results[fk]; results[fk] = (r[0], r[1], r[2], r[3], r[4], o_va)

# ---- guess the original counterpart of every unmatched function
# Original function starts: matched starts, IDA sub_ addresses (optional --ida <asm>),
# call targets and 16-aligned code right after padding/ret.
starts = set(r[5] - orig["tva"] - orig["base"] for r in results if r[5] is not None)
if "--ida" in opts:
    for m in re.finditer(rb"^sub_([0-9A-Fa-f]{8}) +proc ", open(opts["--ida"], "rb").read(), re.M):
        starts.add(int(m.group(1), 16) - orig["base"] - orig["tva"])
for i in range(len(ocode) - 5):
    if ocode[i] == 0xE8 and not orig["mask"][i + 1]:
        t = i + 5 + struct.unpack_from("<i", ocode, i + 1)[0]
        if 0 < t < len(ocode) and ocode[t - 1] in (0xCC, 0x90, 0xC3):
            starts.add(t)
for i in range(16, len(ocode), 16):
    if ocode[i - 1] == 0xCC and ocode[i] not in (0xCC, 0x00):
        starts.add(i)
starts = sorted(x for x in starts if 0 <= x < len(ocode))
ends = {}
for a, b in zip(starts, starts[1:] + [len(ocode)]):
    e = b
    while e > a and ocode[e - 1] in (0xCC,): e -= 1
    ends[a] = e


def grams(bs):
    return set(bs[i:i + 4] for i in range(0, max(0, len(bs) - 3)))


order = sorted(range(len(results)), key=lambda k: results[k][4])
guess = {}
import bisect
# The link order differs from the original, but one object file's functions stay together:
# search the original around where that object's matched functions landed.
by_obj = collections.defaultdict(list)
for k in order:
    by_obj[results[k][1]].append(k)
free = [c for c in starts if not taken[c]]
used_c = set()
for obj, ks in by_obj.items():
    us = [k for k in ks if results[k][5] is None]
    hits = [results[k][5] - O for k in ks if results[k][5] is not None]
    if not us: continue
    if hits:
        slack = sum(results[k][3] for k in us) + 4096
        lo, hi = min(hits) - slack, max(hits) + slack
    else:
        lo, hi = 0, len(ocode)  # nothing matched yet: whole .text (only strong matches survive below)
    cand = free[bisect.bisect_left(free, lo):bisect.bisect_right(free, hi)]
    if not cand: continue
    ug = {k: grams(masked(built, results[k][4] - B, results[k][3])) for k in us}
    cg = {c: grams(omasked[c:ends[c]]) for c in cand}
    pairs = []
    for k in us:
        for c in cand:
            inter = len(ug[k] & cg[c])
            if inter:
                pairs.append((inter / len(ug[k] | cg[c]), k, c))
    pairs.sort(reverse=True)
    used_k = set()
    for sim, k, c in pairs:
        if k in used_k or c in used_c or sim < (0.2 if hits else 0.5): continue
        used_k.add(k); used_c.add(c); guess[k] = (O + c, ends[c] - c, sim)

# ---- deferred 5-byte E9 jmp stubs, by jmp target first: a stub whose target is already matched goes to a
# free original E9 stub (at a function start, any alignment) that jumps to that target's original address. Masked bytes are
# identical by construction (E9 + masked rel32); the target check makes the pairing semantic instead of
# first-free-slot, so identical stubs no longer swap slots when code moves. Stubs sharing one target are
# paired in address order. Repeated so that stub -> stub chains (e.g. ??_V -> ??3 -> free) resolve.
def _stub_start(p):  # a stub begins a function: aligned, or right after int3 / ret / ret n / another jmp stub
    return p % 16 == 0 or ocode[p - 1] in (0xCC, 0xC3) or ocode[p - 3] == 0xC2 or ocode[p - 5] == 0xE9
o_e9 = collections.defaultdict(list)
for p in range(5, len(ocode) - 4):
    if ocode[p] == 0xE9 and not any(orig["mask"][p:p + 5]) and _stub_start(p) and masked(orig, p, 5) == b"\xe9\0\0\0\0":
        o_e9[O + p + 5 + struct.unpack_from("<i", ocode, p + 1)[0]].append(p)
def place_stubs_by_target():
    for _ in range(4):
        b2o = {r[4]: r[5] for r in results if r[5] is not None}
        want = collections.defaultdict(list)
        for k, r in enumerate(results):
            if r[5] is not None or r[3] != 5 or r[0].startswith(("$L", "__ehhandler$")): continue
            boff = r[4] - B
            if masked(built, boff, 5) != b"\xe9\0\0\0\0" or any(built["mask"][boff:boff + 5]): continue
            ot = b2o.get(r[4] + 5 + struct.unpack_from("<i", built["code"], boff + 1)[0])
            if ot is not None: want[ot].append(k)
        placed = 0
        for ot, ks in want.items():
            free = [p for p in o_e9.get(ot, ()) if not any(taken[p:p + 5])]
            for k, p in zip(sorted(ks, key=lambda k: results[k][4]), sorted(free)):
                r = results[k]
                taken[p:p + 5] = b"\1" * 5
                results[k] = (r[0], r[1], r[2], r[3], r[4], O + p)
                guess.pop(k, None); placed += 1
        if not placed: break
place_stubs_by_target()

# ---- a guessed counterpart whose masked bytes are identical is a match (short functions that are not
# 16-byte aligned in the original, e.g. after unwind funclets, are skipped by the first scan)
for k, (va_o, osize, sim) in list(guess.items()):
    r = results[k]
    c = va_o - O
    mb = masked(built, r[4] - B, r[3])
    if r[3] == 5 and mb == b"\xe9\0\0\0\0": continue  # jmp stubs: paired by target (below), not by guess
    if r[5] is None and r[3] >= 4 and c + r[3] <= len(ocode) and not any(taken[c:c + r[3]]) \
            and masked(orig, c, r[3]) == mb:
        taken[c:c + r[3]] = b"\1" * r[3]
        results[k] = (r[0], r[1], r[2], r[3], r[4], va_o)
        del guess[k]

# ---- remaining exact copies: an unmatched function (>= 8 bytes) whose masked bytes occur verbatim in free
# original code, at any alignment. With several identical copies, take the one nearest to where the same
# object's other functions landed.
obj_hits = collections.defaultdict(list)
for r in results:
    if r[5] is not None: obj_hits[r[1]].append(r[5] - O)
for k in sorted(range(len(results)), key=lambda k: -results[k][3]):
    r = results[k]
    if r[5] is not None or r[3] < 8 or r[0].startswith(("$L", "__ehhandler$")): continue
    mb = masked(built, r[4] - B, r[3])
    cands = []
    if r[3] >= KEY:
        cands = [c for c in index.get(mb[:KEY], ()) if not any(taken[c:c + r[3]])]
    else:
        pos = omasked.find(mb)
        while pos != -1 and len(cands) < 64:
            if not any(taken[pos:pos + r[3]]): cands.append(pos)
            pos = omasked.find(mb, pos + 1)
    cands = [c for c in cands if masked(orig, c, r[3]) == mb]
    if not cands: continue
    hs = obj_hits.get(r[1])
    ref = sorted(hs)[len(hs) // 2] if hs else (guess[k][0] - O if k in guess else 0)
    c = min(cands, key=lambda c: abs(c - ref))
    taken[c:c + r[3]] = b"\1" * r[3]
    results[k] = (r[0], r[1], r[2], r[3], r[4], O + c)
    obj_hits[r[1]].append(c)
    guess.pop(k, None)

# ---- deferred short functions (< 8 B): the aligned-start scan of the first pass, run only now so that a free
# 16-byte aligned spot inside an unaligned >= 8 B function (CRT objects are not 16-aligned) is no longer free.
# 5-byte E9 jmp stubs keep their own passes below.
for k in sorted(range(len(results)), key=lambda k: -results[k][3]):
    r = results[k]
    if r[5] is not None or r[3] >= 8 or r[0].startswith(("$L", "__ehhandler$")): continue
    mb = masked(built, r[4] - B, r[3])
    if r[3] == 5 and mb == b"\xe9\0\0\0\0": continue
    thunk = mb == b"\xff\x25\0\0\0\0"
    pos = omasked.find(mb)
    while pos != -1 and (any(taken[pos:pos + r[3]]) or (pos % 16 and not thunk) or (thunk and not orig["mask"][pos + 2])
                         or masked(orig, pos, r[3]) != mb):
        pos = omasked.find(mb, pos + 1)
    if pos != -1:
        taken[pos:pos + r[3]] = b"\1" * r[3]
        results[k] = (r[0], r[1], r[2], r[3], r[4], O + pos)
        guess.pop(k, None)

place_stubs_by_target()  # again, for stubs whose targets the exact-copy passes above matched

# ---- remaining deferred 5-byte E9 jmp stubs: place at free 16-byte-aligned original starts after >= 8 B exact copies
for k, r in enumerate(results):
    if r[5] is not None or r[3] != 5 or r[0].startswith(("$L", "__ehhandler$")): continue
    mb = masked(built, r[4] - B, 5)
    if mb != b"\xe9\0\0\0\0": continue
    pos = omasked.find(mb)
    while pos != -1 and (pos % 16 or any(taken[pos:pos + 5]) or masked(orig, pos, 5) != mb):
        pos = omasked.find(mb, pos + 1)
    if pos != -1:
        taken[pos:pos + 5] = b"\1" * 5
        results[k] = (r[0], r[1], r[2], r[3], r[4], O + pos)
        guess.pop(k, None)

# ---- tiny functions without a slot: neighbour-anchored placement, chance-hit re-anchoring and unique
# same-object runs. All three accept only identical masked bytes in free original code.
def _free(c, n, own=None):
    return 0 <= c and c + n <= len(ocode) and not any(taken[x] for x in range(c, c + n) if own is None or not own[0] <= x < own[1])
order = sorted(range(len(results)), key=lambda k: results[k][4])
for _ in range(4):
    # (1) an unmatched function next to a matched one (in our map) is tried at the same distance from
    # that neighbour's original address
    for idx, k in enumerate(order):
        r = results[k]
        if r[5] is not None or r[3] < 1 or r[0].startswith(("$L", "__ehhandler$")): continue
        mb = masked(built, r[4] - B, r[3])
        for nb in (idx - 1, idx + 1):
            if not 0 <= nb < len(order): continue
            n = results[order[nb]]
            if n[5] is None: continue
            c = n[5] - O + (r[4] - n[4])
            if _free(c, r[3]) and masked(orig, c, r[3]) == mb:
                taken[c:c + r[3]] = b"\1" * r[3]
                results[k] = (r[0], r[1], r[2], r[3], r[4], O + c); break
    # (2) a short function (< 8 B) placed by the aligned-start scan, but whose same-object neighbours both
    # say it belongs elsewhere: move it there if the bytes there are identical (a chance hit otherwise)
    for idx, k in enumerate(order):
        r = results[k]
        if r[5] is None or r[3] >= 8 or r[0].startswith(("$L", "__ehhandler$")): continue
        cs = set()
        for nb in (idx - 1, idx + 1):
            if not 0 <= nb < len(order): continue
            n = results[order[nb]]
            if n[5] is not None and n[1] == r[1]: cs.add(n[5] - O + (r[4] - n[4]))
        if len(cs) != 1: continue
        c = cs.pop(); h = r[5] - O
        if c == h or not _free(c, r[3], (h, h + r[3])) or masked(orig, c, r[3]) != masked(built, r[4] - B, r[3]): continue
        taken[h:h + r[3]] = b"\0" * r[3]
        taken[c:c + r[3]] = b"\1" * r[3]
        results[k] = (r[0], r[1], r[2], r[3], r[4], O + c)
# (3) a run of consecutive unmatched functions of one object (contiguous in our image, >= 8 B in all) whose
# masked bytes occur exactly once in the original code, in free space
idx = 0
while idx < len(order):
    j = idx
    while j + 1 < len(order):
        a_, b_ = results[order[j]], results[order[j + 1]]
        if b_[5] is not None or a_[5] is not None or b_[1] != a_[1] or a_[4] + a_[3] != b_[4]: break
        j += 1
    run = [order[x] for x in range(idx, j + 1)]
    idx = j + 1
    r0, rl = results[run[0]], results[run[-1]]
    n = rl[4] + rl[3] - r0[4]
    if r0[5] is not None or n < 8 or r0[0].startswith(("$L", "__ehhandler$")): continue
    mb = masked(built, r0[4] - B, n)
    pos = omasked.find(mb); cands = []
    while pos != -1 and len(cands) < 2:
        if masked(orig, pos, n) == mb: cands.append(pos)
        pos = omasked.find(mb, pos + 1)
    if len(cands) != 1 or not _free(cands[0], n): continue
    c = cands[0]
    taken[c:c + n] = b"\1" * n
    for k in run:
        r = results[k]
        results[k] = (r[0], r[1], r[2], r[3], r[4], O + c + (r[4] - r0[4]))

# ---- short functions (< 8 B) still without a slot, by their callers: every matched caller whose call (E8) at
# offset d reaches the function in our image, and whose original has an E8 at the same offset, names its original
# address. Only a unanimous answer that lands in free original code with identical masked bytes is used.
_short = {r[4]: k for k, r in enumerate(results)
          if r[5] is None and r[3] < 8 and not r[0].startswith(("$L", "__ehhandler$"))}
_votes = collections.defaultdict(set)
for r in (results if _short else ()):
    if r[5] is None or r[3] < 5: continue
    b0, o0 = r[4] - B, r[5] - O
    for d in range(r[3] - 4):
        if built["code"][b0 + d] != 0xE8 or ocode[o0 + d] != 0xE8: continue
        t = r[4] + d + 5 + struct.unpack_from("<i", built["code"], b0 + d + 1)[0]
        if t in _short:
            _votes[t].add(o0 + d + 5 + struct.unpack_from("<i", ocode, o0 + d + 1)[0])
for t, cs in _votes.items():
    k = _short[t]; r = results[k]
    if len(cs) != 1: continue
    c = next(iter(cs))
    if _free(c, r[3]) and masked(orig, c, r[3]) == masked(built, r[4] - B, r[3]):
        taken[c:c + r[3]] = b"\1" * r[3]
        results[k] = (r[0], r[1], r[2], r[3], r[4], O + c)

# ---- trailing int3/nop of a matched function (e.g. the int3 MSVC emits after a call that does not return, such
# as _CxxThrowException or ExitProcess): functions are sized without trailing int3/nop (see "drop alignment
# padding"), so a short run that does not reach a 16-byte boundary belongs to the function before it. Count it
# when our build has the same bytes right after the same function.
for k, r in enumerate(results):
    if r[5] is None: continue
    o, b = r[5] - O + r[3], r[4] - B + r[3]
    n = 0
    while o + n < len(ocode) and n < 15 and ocode[o + n] in (0xCC, 0x90) and not taken[o + n]: n += 1
    if n == 0 or (o + n) % 16 == 0 or (o + n < len(ocode) and ocode[o + n] in (0xCC, 0x90)): continue
    if built["code"][b:b + n] != ocode[o:o + n] or any(built["mask"][b:b + n]): continue
    taken[o:o + n] = b"\1" * n
    results[k] = (r[0], r[1], r[2], r[3] + n, r[4], r[5])

# ---- totals (bytes of original .text that our functions reproduce exactly)
orig_code = len(ocode)
# Unlabelled object-start data markers (e.g. libcmt:exsup3.obj's 8-byte "VC20XC00" signature before
# __except_handler3): when a matched function's object starts with <= 16 unrelocated data bytes in our
# build (split off above as a cross-object tail) and the exact same bytes appear immediately before its
# matched original start on a 4-byte boundary, exclude them as non-code data.
data_markers = 0
marker_bytes = bytearray(orig_code)
start_obj, end_obj = {}, {}
for r in results:
    if r[5] is None: continue
    o0 = r[5] - O
    start_obj[o0] = r[1]
    end_obj[o0 + r[3]] = r[1]
    marker = pre_data.get(r[4] - B)
    if not marker: continue
    m = len(marker)
    if o0 >= m and (o0 - m) % 4 == 0 and not any(taken[o0 - m:o0]) and not any(marker_bytes[o0 - m:o0]) \
            and not any(orig["mask"][o0 - m:o0]) and bytes(ocode[o0 - m:o0]) == marker:
        marker_bytes[o0 - m:o0] = b"\1" * m
        start_obj[o0 - m] = r[1]
        data_markers += m

# Alignment filler (not code; our build emits equivalent filler, so the percentage is over the remaining
# code bytes and the raw .text figure is printed as well):
# (1) int3 (0xCC) runs outside matched functions ending on a 16-byte boundary (or end of .text);
# (2) 1..3-byte int3 runs at a cross-object boundary ending on a 4-byte boundary (linker padding before
#     4-byte-aligned CRT/asm objects such as ftol2.obj and exsup3.obj);
# (3) 1..15-byte nop (0x90) runs between two matched functions of the same object ending on a 16-byte
#     boundary (MASM ALIGN 16 inside CRT asm objects such as pow.obj between _pow and __CIpow).
padding, i = 0, 0
while i < orig_code:
    if taken[i] or marker_bytes[i]:
        i += 1
        continue
    if ocode[i] == 0xCC and not orig["mask"][i]:
        j = i
        while j < orig_code and ocode[j] == 0xCC and not taken[j] and not marker_bytes[j] and not orig["mask"][j]:
            j += 1
        if j % 16 == 0 or j == orig_code:
            padding += j - i
        elif j % 4 == 0 and j - i < 4 and i in end_obj and j in start_obj and end_obj[i] != start_obj[j]:
            padding += j - i
        i = j
    elif ocode[i] == 0x90 and not orig["mask"][i]:
        j = i
        while j < orig_code and ocode[j] == 0x90 and not taken[j] and not marker_bytes[j] and not orig["mask"][j]:
            j += 1
        if j % 16 == 0 and j - i < 16 and i in end_obj and j in start_obj and taken[j] and end_obj[i] == start_obj[j]:
            padding += j - i
        i = j
    else:
        i += 1
total = orig_code - padding - data_markers
matching = sum(r[3] for r in results if r[5] is not None)
built_unmatched = sum(r[3] for r in results if r[5] is None)
non_matching = min(built_unmatched, total - matching)
fn_total, fn_match = len(results), sum(1 for r in results if r[5] is not None)

areas = collections.OrderedDict()
for r in results:
    a = areas.setdefault(r[2], {"total": 0, "matching": 0, "non_matching": 0})
    a["total"] += r[3]
    if r[5] is not None: a["matching"] += r[3]
    else: a["non_matching"] += r[3]

report = {
    "unit": "bytes",
    "code": {"total": total, "matching": matching, "non_matching": non_matching,
             "text_bytes": orig_code, "alignment_padding": padding, "data_markers": data_markers},
    "functions": {"total": fn_total, "matching": fn_match},
    "areas": [{"name": k, "code": v} for k, v in sorted(areas.items(), key=lambda kv: -kv[1]["total"])],
}
filler_note = f"{padding} alignment filler" + (f" + {data_markers} data markers" if data_markers else "")
print(f"original code {total} bytes (.text {orig_code} minus {filler_note}; "
      f"{100*matching/orig_code:.2f}% of raw .text); rebuilt functions {fn_total}, matching {fn_match}")
print(f"matching bytes {matching} ({100*matching/total:.2f}%), non-matching rebuilt bytes {built_unmatched}")
for a in report["areas"]:
    c = a["code"]; print(f"  {a['name']:16} {c['matching']:>8}/{c['total']:<8} {100*c['matching']/max(1,c['total']):6.2f}%")
if "--json" in opts or "--json" in sys.argv:
    json.dump(report, open(opts["--json"], "w"), indent=1)
if "--list" in opts:
    with open(opts["--list"], "w") as f:
        f.write("name\tobject\tarea\tsize\trebuilt_va\toriginal_va\tguess_va\tguess_size\tguess_similarity\n")
        for k in order:
            r = results[k]; g = guess.get(k)
            f.write(f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]}\t{r[4]:08x}\t{'' if r[5] is None else format(r[5], '08x')}"
                    f"\t{'' if not g else format(g[0], '08x')}\t{'' if not g else g[1]}\t{'' if not g else round(g[2], 3)}\n")
