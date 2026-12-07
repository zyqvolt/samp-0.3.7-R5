#!/usr/bin/env python3
"""Layout score: how much of the rebuilt samp.dll sits where R5 has it (what ASI mods rely on).

Usage: layout.py <original samp.dll> <rebuilt samp.dll> <functions.tsv from compare.py --list> [--list out.tsv]

Reports: entry point, functions at R5's address, fully identical functions (same address AND same raw bytes,
i.e. every global/string/vtable they reference is at R5's address too), identical bytes per section, whole file.
"""
import csv, sys
import pefile

orig_p, built_p, ftsv = sys.argv[1:4]
out = sys.argv[sys.argv.index("--list") + 1] if "--list" in sys.argv else None
report = sys.argv[sys.argv.index("--report") + 1] if "--report" in sys.argv else None  # adds code.linked + data to compare.py's report.json
O, Bp = pefile.PE(orig_p), pefile.PE(built_p)
od, bd = open(orig_p, "rb").read(), open(built_p, "rb").read()
ob, bb = O.OPTIONAL_HEADER.ImageBase, Bp.OPTIONAL_HEADER.ImageBase

def rva_bytes(pe, rva, n):
    try: return pe.get_data(rva, n)
    except Exception: return b""

oe, be = O.OPTIONAL_HEADER.AddressOfEntryPoint, Bp.OPTIONAL_HEADER.AddressOfEntryPoint
print(f"entry point: R5 {oe:#x}, ours {be:#x} -> {'MATCH' if oe == be else 'DIFFERENT'}")

rows = [r for r in csv.DictReader(open(ftsv), delimiter="\t") if r["original_va"] and r["rebuilt_va"]]
same = ident = 0
linked_bytes = 0; linked_area = {}
res = []
for r in rows:
    ova, rva_, n = int(r["original_va"], 16), int(r["rebuilt_va"], 16), int(r["size"])
    at = ova == rva_
    eq = at and rva_bytes(O, ova - ob, n) == rva_bytes(Bp, rva_ - bb, n)
    same += at; ident += eq
    if eq:
        linked_bytes += n; linked_area[r.get("area", "")] = linked_area.get(r.get("area", ""), 0) + n
    res.append((r["name"], r["object"], r["original_va"], r["rebuilt_va"], n, int(at), int(eq)))
print(f"functions at R5's address: {same}/{len(rows)} ({100*same/len(rows):.2f}%)")
print(f"fully identical functions (address + raw bytes incl. referenced globals): {ident}/{len(rows)} ({100*ident/len(rows):.2f}%)")

tot = eqt = 0
data_total = data_done = 0
for s in O.sections:
    name = s.Name.rstrip(b"\0").decode()
    n = max(s.Misc_VirtualSize, 0)
    a, b = rva_bytes(O, s.VirtualAddress, n), rva_bytes(Bp, s.VirtualAddress, n)
    e = sum(1 for x, y in zip(a, b) if x == y)
    tot += n; eqt += e
    if name in (".rdata", ".data"):  # initialized data only (raw size), compared at R5's RVA
        m = min(s.SizeOfRawData, n)
        data_total += m; data_done += sum(1 for x, y in zip(a[:m], b[:m]) if x == y)
    print(f"  {name:7s} identical at same RVA: {e}/{n} ({100*e/max(n,1):.2f}%)")
fe = sum(1 for x, y in zip(od, bd) if x == y)
print(f"whole file identical bytes: {fe}/{len(od)} ({100*fe/len(od):.2f}%)   (sizes {len(od)} / {len(bd)})")
if od == bd: print("FILE IS BYTE-IDENTICAL TO R5")
print(f"report: code.linked {linked_bytes} bytes (fully identical functions), data {data_done}/{data_total} bytes identical at R5's RVA")
if report:
    import json
    j = json.load(open(report))
    # A byte-identical file links every code byte (per-function pairing can still match identical stubs to the wrong twin).
    j["code"]["linked"] = j["code"]["total"] if od == bd else linked_bytes
    j["data"] = {"total": data_total, "done": data_done}
    for a in j.get("areas", []):
        if a["name"] in linked_area: a.setdefault("code", {})["linked"] = linked_area[a["name"]]
    json.dump(j, open(report, "w"), indent=1)
if out:
    with open(out, "w") as f:
        f.write("name\tobject\toriginal_va\trebuilt_va\tsize\tsame_address\tfully_identical\n")
        for x in res: f.write("\t".join(map(str, x)) + "\n")
