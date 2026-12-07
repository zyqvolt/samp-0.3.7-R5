#!/usr/bin/env python3
"""Post-link stamp: write R5's build-environment labels into the linked samp.dll.

These fields come from when and where R5 was linked, not from its source: the link time (PE header and debug
directory) and the random PDB GUID the linker makes on every link. They are written here after linking; the
PE checksum is then recalculated from the final bytes. Nothing else is changed, and the bytes written are
listed so the stamp stays visible. (The PDB path and age come from the build itself: saco.vcproj links to
R5's c:\\sampcvs037R4\\...\\samp.pdb, and build.py deletes the old PDB first so the age is 1.)

Usage: stamp.py <samp.dll>
"""
import sys
import pefile

R5_LINK_TIME = 0x6372C39E                                       # 2022-11-14 22:37:18 UTC
R5_PDB_GUID = bytes.fromhex("2eb2d20d44e6cd40affe4829ed551a10")  # RSDS signature GUID

path = sys.argv[1]
pe = pefile.PE(path)
changed = []
pe.FILE_HEADER.TimeDateStamp = R5_LINK_TIME; changed.append("PE header link time (4 B)")
guid_offs = []
for d in getattr(pe, "DIRECTORY_ENTRY_DEBUG", []):
    d.struct.TimeDateStamp = R5_LINK_TIME; changed.append("debug directory time (4 B)")
    if d.struct.Type == 2:  # CodeView RSDS: signature(4) GUID(16) age(4) path
        off = d.struct.PointerToRawData
        if pe.__data__[off:off + 4] == b"RSDS":
            guid_offs.append(off + 4); changed.append("PDB GUID (16 B)")
data = bytearray(pe.write())
for goff in guid_offs:
    data[goff:goff + 16] = R5_PDB_GUID
pe = pefile.PE(data=bytes(data))
pe.OPTIONAL_HEADER.CheckSum = pe.generate_checksum(); changed.append("PE checksum, recalculated (4 B)")
open(path, "wb").write(pe.write())
print("stamped: " + ", ".join(changed))
