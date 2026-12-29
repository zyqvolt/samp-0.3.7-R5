# SA-MP 0.3.7-R5

The SA-MP 0.3.7-R5 client, reconstructed from the original binary. It builds into a `samp.dll` that is **byte-for-byte identical** to the official 0.3.7-R5 client, with every function and global at the original address.

## Support the project

If you find this project useful, please consider giving the repository a star.

If you think my work deserves a coffee, you can [buy me one on Ko-fi](https://ko-fi.com/zyqvolt). Thank you for your support!

## Dependencies

RakNet, zlib, LZMA, and TTMath are pinned Git submodules under `third-party/`.\
BASS, Detours, and the modified DXUT sources are included directly.\
The DirectX SDK supplies D3DX9.\
The MSVC runtime is linked statically.

| Dependency | Match status |
| --- | --- |
| zlib 1.2.11 | All verified function bodies match the original. |
| LZMA 16.04 | All verified function bodies match the original. |
| BASS | The project uses [BASS 2.4.7](http://www.un4seen.com/stuff/bass247.zip), the same build shipped with the original client. |
| TTMath | Uses the [open.mp fork of TTMath 0.9.3](https://github.com/openmultiplayer/ttmath), which includes small source changes. |
| RakNet and DXUT | Closely match the client-specific versions in the original binary. Some implementations still differ. |
| Detours | The project uses the same Detours version as the original client (1.5 Build 46). |

## Utilities

The repository also includes the server browser and supporting tools:

| Tool | Source | Purpose |
| --- | --- | --- |
| `samp.exe` | [`tools/exgui`](tools/exgui) | Server browser, favorites, server queries and game launcher. |
| `rcon.exe` | [`tools/rcon`](tools/rcon) | Console client for remote server administration. |
| `arctool2.exe` | [`tools/arctool2`](tools/arctool2) | Builds SA-MP archives from a file list. |
| `launch3.exe` | [`tools/launch3`](tools/launch3) | Alternative game launcher with DLL injection. |

## Building

There are two ways to build `samp.dll`:

| Way | Result | Use it for |
|---|---|---|
| **A. Linux or WSL (scripts)** | **byte-for-byte identical** to the original 0.3.7-R5 `samp.dll` | proving the match, releases, CI |
| **B. Visual Studio .NET 2003 (Windows)** | a working `samp.dll`, but **not guaranteed identical** | editing and debugging in an IDE |

On Windows, use way A inside **WSL** (Windows Subsystem for Linux, Ubuntu) to get the identical file.
**No PC needed:** GitHub builds it for you. Every push (to any branch) runs the **progress** workflow; open the
repository's **Actions** tab, click the latest run, and download **`samp-dll-<branch>`** at the bottom of the page
(a zip with `samp.dll` and its SHA-256). To build without pushing anything: Actions → **progress** → **Run workflow**
→ pick the branch. It takes about 15 minutes.

On a PC, the easiest way: run **`build.bat`** in the repository folder. It runs the steps below inside WSL for you:

```console
build.bat setup    (once: installs the Linux packages, asks for your Ubuntu password)
build.bat          (builds; the first run also downloads the toolchain)
build.bat check    (builds and checks that the file is identical to the official one)
```

If WSL is missing, `build.bat` tells you how to install it (`wsl --install -d Ubuntu` in an administrator PowerShell).

### A. Identical build on Linux or WSL

The finished file is `build/binaries/Release/samp.dll`: 1,204,224 bytes, SHA-256
`b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`, exactly like the official 0.3.7-R5 client.

You need Ubuntu or Debian (22.04 or newer, or WSL), about **2 GB of downloads**, **6 GB of free disk** and
**15-30 minutes** the first time. Nothing from Microsoft is installed: the tools are only unpacked and run through Wine.

**Step 1: install the packages** (once)

```console
sudo dpkg --add-architecture i386
sudo apt-get update
sudo apt-get install wine32 wine aria2 p7zip-full cabextract msitools python3 python3-pip git
python3 -m pip install capstone pefile
```

`wine32` is needed because the 2003 compiler is a 32-bit Windows program.

**Step 2: get the source** (once)

```console
git clone https://github.com/zyqvolt/samp-0.3.7-R5.git samp
cd samp
git checkout 0.3.7-R5
git submodule update --init --recursive
```

**Step 3: get the compiler and SDKs** (once, into `~/r5-tools`)

```console
bash tools/progress/setup-toolchain.sh ~/r5-tools
```

This downloads Visual C++ .NET 2003, the Platform SDK, the DirectX 9.0 SDK (April 2005) and Visual C++ 6.0 SP6
(Detours was built with it) from archive.org, checks every file by MD5 and unpacks only what the build needs.
If a download fails, run the same command again: finished files are kept.

**Step 4: build**

```console
python3 tools/progress/build.py . ~/r5-tools
```

This compiles and links everything with the 2003 tools through Wine, the same way Visual Studio .NET 2003 would,
then runs `tools/progress/stamp.py` (see "Why it is identical" below). The last lines should read
`stamped: ...` and `[saco] -> build/binaries/Release/samp.dll`.

After editing a header (`.h`), rebuild everything, because `build.py` does not track headers:

```console
find source third-party -name '*.cpp' -exec touch {} +
python3 tools/progress/build.py . ~/r5-tools
```

**Step 5: check that it is identical**

```console
bash tools/progress/get-original.sh ~/r5-original
cmp ~/r5-original/samp.dll build/binaries/Release/samp.dll && echo IDENTICAL
```

`get-original.sh` downloads the official 0.3.7-R5 installer, unpacks `samp.dll` from it with 7-Zip (the installer is
never run) and checks it by SHA-256. `cmp` prints nothing and the line says `IDENTICAL` when every byte matches.

For a detailed score (what CI reports to decompilati.onl):

```console
python3 tools/progress/compare.py ~/r5-original/samp.dll build/binaries/Release/samp.dll \
    build/binaries/Release/samp.map --list functions.tsv
python3 tools/progress/layout.py ~/r5-original/samp.dll build/binaries/Release/samp.dll functions.tsv
```

- `compare.py` compares the machine code function by function (`matching bytes 878051 (100.00%)`).
- `layout.py` checks that everything sits at the same address and compares the whole file
  (`whole file identical bytes: 1204224/1204224 (100.00%)`, `FILE IS BYTE-IDENTICAL TO R5`).

**Problems**

| Problem | Fix |
|---|---|
| `wine: could not load ... kernel32.dll` or the build hangs on the first run | Wine is creating its prefix; wait, or run `wineboot -i` once. Make sure `wine32` is installed. |
| `setup-toolchain.sh` stops with an MD5 error | The download was cut off: delete that file in `~/r5-tools/dl` and run the script again. |
| `cmp` reports a difference after you changed code | Expected: your change is in the file. Run `compare.py` and `layout.py` to see what moved. |
| A change in a `.h` file has no effect | Touch all `.cpp` files and rebuild (step 4). |

**Why it is identical**

Besides the decompiled source, four things make the file match byte for byte:

1. **Link order:** `source/saco.order` lists every function in R5's order, so each one lands at R5's address.
2. **PDB path:** R5 was linked with its debug file at `c:\sampcvs037R4\sampcvs\main\saco\Release\samp.pdb`, and that
   path is stored inside the DLL. The build uses the same path (inside Wine's `c:` drive).
3. **Import libraries:** R5 used the Windows import libraries that come inside Visual Studio .NET 2003, not the
   separate Platform SDK, which changes the Rich header. `setup-toolchain.sh` installs those.
4. **Stamp:** `tools/progress/stamp.py` writes the two values that come from *when* R5 was linked, not from its
   source: the link time (2022-11-14) and the random PDB ID. Then it recalculates the checksum. It prints every
   field it writes. That is 28 bytes; the other 1,204,196 bytes come from compiling the source.

### B. Visual Studio .NET 2003 (Windows)

Requirements:

- [Git](https://git-scm.com/install/windows).
- [Visual Studio .NET 2003 RTM](https://archive.org/details/microsoft-visual-studio-.-net-2003-professional-disc-1).
- [DirectX 9.0 SDK, April 2005](https://web.archive.org/web/20111118175754/https://download.microsoft.com/download/a/c/d/acdfb557-266f-4af4-8673-6ab8009b4ddd/dxsdk_apr2005.exe).
- [Delphi 7 (optional)](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso), for the server browser.

1. Get the dependencies: `git submodule update --init --recursive`
2. Create the folder `c:\sampcvs037R4\sampcvs\main\saco\Release` (the linker writes the PDB there).
3. Open `sa-mp.sln` in Visual Studio .NET 2003 and build `Release`. The DLL is written to `build/binaries/Release/samp.dll`.
4. Optional: `python tools/progress/stamp.py build/binaries/Release/samp.dll` adds R5's link time and PDB ID.

The result works like the original, but small parts can differ (Detours is compiled by Visual C++ 6.0 in way A, and the
IDE uses whatever Platform SDK is installed). Use way A when you need the identical file.

The solution also builds `rcon`, `arctool2` and `launch3`. To build the server browser, open `tools/exgui/samp.dpr`
in Delphi 7.

## Formatting

Run `format.cmd` to format `source/` and `tools/` using the included `.clang-format`.
