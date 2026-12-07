# Byte-matching progress

How much of the original SA-MP 0.3.7-R5 `samp.dll` this source reproduces byte for byte.
Public page: https://decompilati.onl/projects/samp-r5-bytematching (updated by `.github/workflows/progress.yml`
on every push to `0.3.7-R5`).

| Script | What it does |
| --- | --- |
| `setup-toolchain.sh <dir>` | Downloads and unpacks VC++ .NET 2003, Platform SDK Feb 2003, DirectX SDK Apr 2005 and VC++ 6.0 SP6 (for Detours) (MD5-checked, nothing is installed). |
| `get-original.sh <dir>` | Unpacks the original R5 `samp.dll` from the R5-2 installer with 7-Zip (SHA-256 checked, never run). |
| `build.py <repo> <toolchain>` | Builds `sa-mp.sln` Release with the same cl/lib/link options as the `.vcproj` files, under Wine. Writes `samp.dll`, `samp.map`, `samp.pdb`. |
| `compare.py <original> <built> <map>` | Finds each rebuilt function's bytes in the original `.text` and writes the decompilati.onl report. |

## What "matching" means

A rebuilt function matches when its bytes appear in the original `.text`. Absolute addresses (base relocations)
and `call`/`jmp` targets (decoded with capstone; near `jcc` only when it leaves the function) are ignored on both sides, because they change whenever code moves.
Functions under 48 bytes only count at a 16-byte aligned original start (import thunks excepted), so short
byte patterns can't match by chance. Everything else rebuilt counts as "partially matching".

## Local run (Linux)

```sh
sudo apt install wine32 wine aria2 p7zip-full cabextract msitools && pip install capstone
tools/progress/setup-toolchain.sh ~/r5-tools
tools/progress/get-original.sh ~/r5-original
python3 tools/progress/build.py . ~/r5-tools
python3 tools/progress/compare.py ~/r5-original/samp.dll build/binaries/Release/samp.dll \
    build/binaries/Release/samp.map --list functions.tsv
```

`functions.tsv` lists every function with its rebuilt and (if matched) original address; an empty
`original_va` is a function still to match.
