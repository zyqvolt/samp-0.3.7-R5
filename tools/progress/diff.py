#!/usr/bin/env python3
"""Show a rebuilt function next to its original (or guessed original) counterpart.

Usage: diff.py <functions.tsv> <original.dll> <rebuilt.dll> <name or substring> [--map rebuilt.map] [--all]
functions.tsv comes from compare.py --list. Original addresses never change, so after a rebuild pass
--map <new samp.map> instead of rerunning compare: our address/size are then taken from the new map.
Lines marked '|' differ, '<' only in ours, '>' only in the original. Addresses are replaced by
symbol names (rebuilt: linker map names; original: names of matched functions, else sub_XXXXXXXX).
"""
import csv, difflib, re, struct, sys
import capstone

TSV, ORIG, BUILT, WANT = sys.argv[1:5]
rows = list(csv.DictReader(open(TSV), delimiter="\t"))
hits = [r for r in rows if r["name"] == WANT] or [r for r in rows if WANT in r["name"]]
if not hits: sys.exit(f"no function matching {WANT!r}")
if len(hits) > 1 and "--all" not in sys.argv:
    for r in hits[:30]:
        print(f"  {r['name']}  size={r['size']} {'MATCH' if r['original_va'] else 'guess=' + (r['guess_va'] or '-')}")
    sys.exit(f"{len(hits)} functions match {WANT!r}; give the full name")


def image(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    n = struct.unpack_from("<H", d, pe + 6)[0]; o = pe + 24 + struct.unpack_from("<H", d, pe + 20)[0]
    secs = [struct.unpack_from("<8sIIII", d, o + 40 * i) for i in range(n)]
    def read(va, size):
        rva = va - base
        for name, vs, sva, rs, ra in secs:
            if sva <= rva < sva + vs:
                return d[ra + rva - sva: ra + rva - sva + size]
        return b""
    return read


rd_built, rd_orig = image(BUILT), image(ORIG)
built_names = {int(r["rebuilt_va"], 16): r["name"] for r in rows}
if "--map" in sys.argv:  # fresh build: take our addresses and sizes from its map
    syms = []
    for line in open(sys.argv[sys.argv.index("--map") + 1], encoding="latin-1"):
        m = re.match(r"\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})", line)
        if m: syms.append((int(m.group(3), 16), m.group(2)))
    syms.sort()
    at = {n: (v, (syms[i + 1][0] if i + 1 < len(syms) else v + 0x1000) - v) for i, (v, n) in enumerate(syms)}
    built_names = {v: n for v, n in syms}
    for r in hits:
        if r["name"] in at:
            v, sz = at[r["name"]]
            body = rd_built(v, sz)
            while sz > 0 and body[sz - 1] in (0xCC, 0x90): sz -= 1
            r["rebuilt_va"], r["size"] = format(v, "08x"), str(sz)
orig_names = {int(r["original_va"], 16): r["name"] for r in rows if r["original_va"]}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
HEX = re.compile(r"0x([0-9a-f]{6,8})")


def lines(read, names, va, size, unknown):
    out = []
    for ins in md.disasm(read(va, size), va):
        text = f"{ins.mnemonic} {ins.op_str}".strip()
        def sub(m):
            v = int(m.group(1), 16)
            if v in names: return names[v]
            if va <= v < va + size: return f"+{v - va:#x}"   # branch inside the function
            if v >= 0x10000000: return unknown(v)
            return m.group(0)
        out.append(HEX.sub(sub, text))
    return out


for r in hits:
    size = int(r["size"])
    bva = int(r["rebuilt_va"], 16)
    if r["original_va"]:
        ova, osize, how = int(r["original_va"], 16), size, "matched the original at the last full compare"
    elif r["guess_va"]:
        ova, osize, how = int(r["guess_va"], 16), int(r["guess_size"]), f"guessed original (similarity {r['guess_similarity']})"
    else:
        print(f"{r['name']}: no original counterpart found yet"); continue
    a = lines(rd_built, built_names, bva, size, lambda v: "<addr>")
    b = lines(rd_orig, orig_names, ova, osize, lambda v: f"sub_{v:08X}" if v < 0x100E5000 else "<addr>")
    print(f"== {r['name']}  [{r['object']}]  ours {bva:08x} ({size} B)  original {ova:08x} ({osize} B): {how}")
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    same = sum(bl.size for bl in sm.get_matching_blocks())
    exact = len(a) == len(b) == same and size == osize
    print(f"   {same}/{max(len(a), len(b))} instructions equal{'  -> MATCH (run compare.py to confirm bytes)' if exact else ''}")
    W = 52
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for x in a[i1:i2]: print(f"  {x[:W]:{W}}   {x[:W]}")
            continue
        for k in range(max(i2 - i1, j2 - j1)):
            x = a[i1 + k] if i1 + k < i2 else ""
            y = b[j1 + k] if j1 + k < j2 else ""
            mark = "|" if x and y else ("<" if x else ">")
            print(f"  {x[:W]:{W}} {mark} {y[:W]}")
