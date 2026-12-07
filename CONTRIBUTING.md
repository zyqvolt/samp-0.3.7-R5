# Contributing to the SA-MP 0.3.7-R5 byte-matching project

Goal: change the C/C++ sources so that Visual C++ .NET 2003 (and VC++ 6.0 SP6 for Detours) produce exactly
the bytes of the original SA-MP 0.3.7-R5 `samp.dll`, function by function.
Progress: https://decompilati.onl/projects/samp-r5-bytematching

## 1. Setup

```sh
sudo apt install wine32 wine aria2 p7zip-full cabextract msitools && pip install capstone pefile
tools/progress/setup-toolchain.sh ~/r5-tools        # VC7.1, PSDK Feb 2003, DX SDK Apr 2005, VC6 SP6
git submodule update --init --recursive
python3 tools/progress/build.py . ~/r5-tools
```

The original DLL is in `original/samp.dll` (SHA-256 in `original/samp.dll.sha256`).
`tools/progress/get-original.sh <dir>` downloads and verifies the same file from the public R5-2 installer.
**The repository is private. If it is ever made public, remove `original/` first** (it is Rockstar/SA-MP
property; only the download script may be public).

## 2. Issues, claims and pull requests

All remaining work is in GitHub issues: one per object file (`Match <object> (...)`, label `matching`),
shared causes (`root-cause`), small starter objects (`good first issue`). Issues labelled `claimed` are taken.
`tools/progress/issues.py claims --available` lists the free ones.

### Taking an issue

1. **Claim it** with a comment on the issue that starts with `Claimed.` (add your branch if you have one).
   Nobody else starts it meanwhile. **One claim at a time per person.**
2. **Branch** from `0.3.7-R5` in your fork (`issue-<N>-<object>`).
3. **Match** functions (section 3). Commit per function or small group.
4. **Open a pull request** against `0.3.7-R5`, title starting with the issue number
   (`#42: CNetGame::Packet_ConnectionSucceeded match`), body `Part of #42`, or `Closes #42` when the object's
   last function matches. Fill in the template (full compare before/after). Draft PRs are welcome.
5. **Review and merge:** the maintainer builds the PR, runs the full compare against current `0.3.7-R5` and
   merges it when no function is lost, the total goes up and the rules in section 4 hold. Otherwise you get a
   review listing the functions that regressed. Outside contributors don't merge their own PRs.

### Claim rules

- **A claim stays valid while there is activity**: a PR (draft counts), a push to its branch, or a comment on
  the issue. **After 7 days with none of these** anyone may take it: ask on the issue first ("Still working on
  this? I'll take it on <date> otherwise"), wait 2 days, then claim it. Pushed work is the next claimer's start.
- **Release (park) a claim** whenever you stop with work left — out of time, a snag you won't solve now, moving
  to another issue — right after your last PR merges:
  `tools/progress/issues.py release <N> --note "<the snag, or what you'd try next>" --post`.
  It posts a `Released.` comment with the functions still unmatched. A released issue is free at once.
  Don't hold a claim you aren't working on, and don't leave unpushed work behind.
- **Shared headers** (struct layouts used by many objects) are not claimable: open a `root-cause` issue,
  because a layout change affects everyone (see rule 4).

### Keeping issues current (maintainer)

`tools/progress/issues.py sync functions.tsv --apply` after each merge: closes issues whose object now matches
completely, refreshes the function tables and titles, opens issues for objects that have none and keeps the
`claimed` label in step with the comments. `issues.py claims --stale` lists claims to ask about.

## 3. Workflow per function

```sh
tools/progress/check.sh '<decorated name>'       # incremental build + our asm next to the original
python3 tools/progress/compare.py original/samp.dll build/binaries/Release/samp.dll \
    build/binaries/Release/samp.map --list functions.tsv   # full compare (~2 min)
```

The first line of the full compare is the total. **It must never go down** in your commits.

## 4. Rules

1. **R5 is the ground truth.** Reproduce what the original binary does, including its extra/missing checks
   and its bugs. Never change behaviour relative to R5; only change how the code is written.
2. **No byte forcing.** No `_emit`, no rewriting an ordinary C function as one big `__asm` block to copy
   bytes. Inline asm is fine where the original evidently used it (see 5.2).
3. Do not touch compiler options, `.vcproj` files or `tools/progress/` in a function PR — those are
   project-wide; propose them separately with a full before/after compare.
4. Struct/class layout changes go in their own commit with the evidence (R5 addresses and offsets) and a
   full compare showing no object loses matches.
5. `third-party/zlib`, `lzma`, `ttmath` are pinned upstream code: do not edit. `third-party/RakNet` is our fork
   (`zyqvolt/RakNet`, branch `samp-r5`) and may be edited; commit in the submodule, push the fork, then bump
   the pointer here.
6. Commit messages: `<Class::Method> match: <what changed>`; mention the R5 address when you add one.
7. Keep `// 0x000xxxxx` address comments accurate (RVA of the original function).

## 5. Things we learned (read these, they save hours)

1. **Compile options are per file.** DXUT is `/GS-` and `/Ob1`; several client files are `/Ob1`;
   `DXUtil.cpp` is `/Ob2`; Detours is VC6 `/Od`. All verified by per-object sweeps.
2. **Inline asm:** VC7.1 always encodes `ds:[absolute]` with a `3E` prefix. If R5 has no prefix, that access
   was C code (`*(DWORD*)0xC9BCC0 = x;`) between `_asm` lines. A function with `push ebp / mov ebp,esp` +
   locals + `push ebx/esi/edi` in an `/Oy` file is a normal C function containing `_asm` (SA-MP style:
   `_asm mov ecx, dwPed` / `_asm push x` / `_asm mov edx, 0x5E6080` / `_asm call edx`). Assign the variable
   used by the asm *after* the checks if R5 stores it there.
3. **Block layout follows statement shape**, not logic. When only jump targets / block order differ, try:
   `if (a) return x; else if (b) return x; else return y;`, `if (f()) return TRUE; return FALSE;` instead of
   `return f() != 0;`, and the SA-MP idiom `rw = 0; if (ped && vt != X) rw = ped->rw; if (!rw) return 0;`.
   Fastest way: compile variants of one function in a scratch `.cpp` with the project flags and compare the
   mnemonic sequence with the original.
4. **BitStream:** R5 often uses `stream.Write(x)` / `Read(x)` (value copied to a temporary) rather than
   `WriteBits(&x, N, true)`. RPC handlers start with
   `unsigned char* rpcData = parameters->input; int rpcBits = parameters->numberOfBitsOfData;
   RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);`.
5. **Types:** GTA model ids at `+0x22` are `WORD` (movzx). `bool` returns compiled as `mov al, 1`.
6. **Small inline helpers shape the layout.** When R5 puts the `return 0` block right after the checks and the last
   test jumps *forward* to the work, or keeps a loop-invariant test inside a non-rotated loop, the original called a
   small `inline` helper (SA-MP style `IsModelLoaded`, `IsValidModel`, `IsPedModel`). Write the helper
   (`static inline`, and remember `/Ob1` files only inline what is marked `inline`).
   Plain `goto` rewrites or swapped conditions don't reproduce it.
7. **Output through a pointer:** if R5 passes `&param` as an out-argument but keeps using the parameter's value from a
   register, the original used a separate local (`DWORD handle; f(..., &handle); return handle;`), which the compiler
   placed in the dead parameter's stack slot. Taking `&param` yourself forces memory reloads.
8. **File placement changes caller code.** VC7.1 knows which scratch registers a function defined in the *same*
   `.cpp` leaves alone (e.g. keeps a value in `edx` across the call). If R5 keeps a value in a scratch register
   across a call, the callee was in the same file; if it saves it in `ebx/esi/edi`, the callee was elsewhere.
   R5's address order shows the original file boundaries: move helpers to the file whose functions surround them
   in R5 (`GameGetModelInfo` 0x100a7a40 sits among the custom-model functions).
   The same holds for exception handling: `new T` gets no SEH cleanup state when `T::T()` is in the same file
   and cannot throw (`CPickupPool::CPickupPool` 0x100084a0 lives in netgame.cpp).
9. **Structs** were carried over from earlier versions in several places; R5 layouts are documented by `STATIC_ASSERT`s in
   the headers. If an offset disagrees with R5 in many functions, report it instead of working around it.
