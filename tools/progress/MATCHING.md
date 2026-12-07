# Byte-matching workflow

Goal: change the C/C++ source so that VC++ .NET 2003 produces exactly the bytes of the original SA-MP 0.3.7-R5
`samp.dll`, function by function. Progress: https://decompilati.onl/projects/samp-r5-bytematching

## Loop (about 10 s per changed .cpp)

```sh
tools/progress/check.sh '?Name@Class@@QAEXXZ'     # incremental build + our asm next to the original
```

- Left column: our build. Right: the original (or its best guess, with a similarity score).
- `|` differs, `<` only ours, `>` only the original. Addresses are shown as symbol names, data as `<addr>`.
- `-> MATCH` = same instructions and size. Confirm with a full compare (below) before claiming it.
- Function names are the decorated names from `build/binaries/Release/samp.map` / `functions.tsv`.

Full compare (about 2 min, also refreshes the guesses):

```sh
python3 tools/progress/compare.py "$R5_ORIG" build/binaries/Release/samp.dll build/binaries/Release/samp.map \
    --list "$R5_TSV" --ida /home/ubuntu/mamamo/sampR5.dll.asm
```

The first line prints the total matching bytes. **It must never go down.**

## Rules

1. Behaviour must stay the same: this is the real client. Only change how the code is written
   (statement order, types, temporaries, inlining, loop shape, signedness, `if` vs `?:`, etc.).
2. Work only in the files you were given. Struct/class layout lives in headers: a header change affects many
   functions, so rebuild everything (`R5_FULL=1 tools/progress/check.sh ...`) and run the full compare.
3. Do not touch compiler options, `.vcproj` files, `tools/progress/` or the `zlib`, `lzma`, `ttmath` submodules.
   `third-party/RakNet` is our fork (github.com/zyqvolt/RakNet, branch `samp-r5`, the SA-MP client build of
   RakNet): it may be edited like the client sources. Commit inside the submodule, push to the fork, then
   commit the new submodule pointer in this repo.
4. A "guessed original" with low similarity (< 0.5) may be the wrong function: check calls, constants and strings.
5. Keep a note per function you finish or give up on (name, result, what changed / why it can't match yet).
6. Typical causes of a mismatch: struct field offsets (header layout), argument/local order, `int` vs `BYTE`/`short`,
   signed vs unsigned compares, a missing `inline` or an extra helper, `switch` case order, `const` float literals
   (`0.0f` vs `0.0`), `__forceinline`, and the per-file `/Ob1` options in `source/saco.vcproj`.
