#!/usr/bin/env bash
# Fetch and unpack the toolchain the R5 client is built with (no installers are run):
#   - Visual C++ .NET 2003 (7.1) compiler, headers, libs  <- VS .NET 2003 Professional disc 1 (+ msobj71.dll, disc 2)
#   - Platform SDK February 2003 (core + IE headers/libs)  <- what VS .NET 2003 shipped with
#   - DirectX 9.0 SDK April 2005 (Include, Lib/x86)
#   - Visual C++ 6.0 + SP6 front end + processor-pack c2 (Detours 1.5 was a prebuilt VC6 library in R5)
# Every download is checked against a known MD5. Needs: aria2c 7z cabextract msiextract.
# Usage: setup-toolchain.sh <dir>     -> <dir>/vs, <dir>/sdk, <dir>/dx, <dir>/vc6
set -euo pipefail
D=$(realpath -m "$1")
DL="$D/dl"
mkdir -p "$DL"

fetch() { # <file> <md5> <url>
    local out=$1 md5=$2 url=$3
    if [ -f "$DL/$out" ] && echo "$md5  $DL/$out" | md5sum -c --quiet 2>/dev/null; then return; fi
    aria2c -q -x16 -s16 -k1M -d "$DL" -o "$out" --allow-overwrite=true "$url"
    echo "$md5  $DL/$out" | md5sum -c --quiet
}

IA=https://archive.org/download
fetch vs2003-disc1.iso 24ca99de678660770f874e84914e9181 \
    "$IA/microsoft-visual-studio-.-net-2003-professional-disc-1/Microsoft%20Visual%20Studio%20.NET%202003%20Professional%20-%20Disc%201.iso"
fetch vs2003-disc2.iso 20598ed3a862ecb650474578973ee4d4 \
    "$IA/microsoft-visual-studio-.-net-2003-professional-disc-2/Microsoft%20Visual%20Studio%20.NET%202003%20Professional%20-%20Disc%202.iso"
fetch dxsdk_apr2005.exe 5d16634b0b42e219a3f1893b50a543e6 \
    "https://web.archive.org/web/20111118175754/https://download.microsoft.com/download/a/c/d/acdfb557-266f-4af4-8673-6ab8009b4ddd/dxsdk_apr2005.exe"
while read -r n md5; do
    fetch "PSDK-FULL.$n.cab" "$md5" "$IA/psdk-full.-1/Feb%202003/PSDK-FULL.$n.cab"
done <<'EOF'
1 22faff1b6487e4a47d8d074588abebd9
2 ee20466f503e04d98ecea1ce4b88c602
3 a3f06ab1bfb8893a66319bdc247dd00a
4 eee891476d38d831dc23153a1429c16f
5 fe3c4788f7240c6a9e3f5a1a71b591c0
6 e4a5ff80b5b32f35b8d7ba1447ada0a9
7 272e8d096c093a09584a64b755d37f60
8 52550ce4127c17dc885a849f3a70d4bd
9 700ce8328128749e2e66929ac6d5168d
10 0c17fe0a254e4f88518277fa29e77adf
11 de2c5e495eebba138154429f290236be
12 da4be2ea3d80590ad3bf745e92ced1e3
13 66171583c3752f8e66aa09cb36b121b3
EOF

T=$(mktemp -d "$D/tmp.XXXX")
trap 'rm -rf "$T"' EXIT

# Visual C++ 7.1: plain files on the disc
VSP="Program Files/Microsoft Visual Studio .NET 2003"
7z x -y -bso0 -bsp0 -o"$T/vs" "$DL/vs2003-disc1.iso" "$VSP/Vc7/bin/*" "$VSP/Vc7/include/*" "$VSP/Vc7/lib/*" "$VSP/Common7/IDE/ms*.dll" -r
7z e -y -bso0 -bsp0 -o"$T/vs/$VSP/Vc7/bin" "$DL/vs2003-disc2.iso" "$VSP/Common7/IDE/msobj71.dll"
cp "$T/vs/$VSP/Common7/IDE/mspdb71.dll" "$T/vs/$VSP/Common7/IDE/msvcr71.dll" "$T/vs/$VSP/Vc7/bin/"
rm -rf "$D/vs"; mkdir -p "$D/vs"; mv "$T/vs/$VSP/Vc7" "$D/vs/Vc7"

# Platform SDK Feb 2003: cab chain -> CoreSDK/IESDK msi -> headers + libs
cabextract -q -d "$T/psdk" "$DL/PSDK-FULL.1.cab"
rm -rf "$D/sdk"; mkdir -p "$D/sdk/include" "$D/sdk/lib"
for msi in CoreSDK-x86 IESDK-x86; do
    msiextract -C "$T/$msi" "$T/psdk/setup/$msi.msi" >/dev/null
    C="$T/$msi/SOURCEDIR/Program Files/Microsoft SDK:./.:common"
    cp -an "$C/include/." "$D/sdk/include/"
    [ -d "$C/Lib" ] && find "$C/Lib" -maxdepth 1 -type f -exec cp -an {} "$D/sdk/lib/" \;
done

# VS .NET 2003 bundled Vc7/PlatformSDK/Lib (inside vs_setup.msi -> _1162_zWin32_b.common.msm):
# R5 linked User32.Lib (93/2067, +1 hints from RegisterClassA), ComCtl32.Lib + Shell32.Lib (25/9210),
# and the other Win32 import libs (93/2179) from here rather than standalone Feb 2003 PSDK.
7z x -y -bso0 -bsp0 -o"$T/vsmsi" "$DL/vs2003-disc1.iso" vs_setup.msi
7z x -y -bso0 -bsp0 -o"$T/vsmsi" "$T/vsmsi/vs_setup.msi" _1162_zWin32_b.common.msm
7z x -y -bso0 -bsp0 -o"$T/vslib" "$T/vsmsi/_1162_zWin32_b.common.msm"
for f in "$T/vslib/"*_[Ll][Ii][Bb].*; do
    base="${f##*/}"; base="${base%%.*}"; base="${base%_*}"
    find "$D/sdk/lib" -maxdepth 1 -iname "$base.lib" -delete
    cp -f "$f" "$D/sdk/lib/$base.Lib"
done

# DirectX SDK April 2005: self-extractor -> dxsdk.exe -> Include, Lib
7z x -y -bso0 -bsp0 -o"$T/dx1" "$DL/dxsdk_apr2005.exe"
7z x -y -bso0 -bsp0 -o"$T/dx2" "$T/dx1/dxsdk.exe" "Include/*" "Lib/*" -r
rm -rf "$D/dx"; mkdir -p "$D/dx/in"; mv "$T/dx2/Include" "$T/dx2/Lib" "$D/dx/in/"

# Visual C++ 6.0 for Detours: RTM compiler package, SP6 cl/c1/c1xx/c2 (all 12.00.9782).
# SP6 ships c2.dll renamed as os/system/msvcep.dll (sp698ent.inf: "c2_exe" = os\system\msvcep.dll<c2.dll>).
# R5's Rich header has Utc12 C++ id 11 build 9782 (count 2); c2 is what stamps @comp.id.
fetch msvc6.0.tar.gz 32ccdbf9df4fef3a37b1c30592c4280d "$IA/compiler-microsoft-visual-c-6.0-win32/msvc6.0.tar.gz"
fetch vs6sp6.rar b252e6f2b21f043080ecc574e0cbc9e1 "$IA/visual.-studio.v-6.0.-sp-6.-enterprise/Service.Pack.6.for.Visual.Studio.6.rar"
rm -rf "$D/vc6"; mkdir -p "$D/vc6" "$T/vc6tar" "$T/sp6"
tar -xzf "$DL/msvc6.0.tar.gz" -C "$T/vc6tar"; cp -r "$T/vc6tar/." "$D/vc6/"
7z x -y -bso0 -bsp0 -o"$T/sp6" "$DL/vs6sp6.rar" "*/VS6sp6*.cab" -r >/dev/null 2>&1 || true
cabextract -q -d "$T/sp6/x" "$(find "$T/sp6" -name VS6sp61.cab | head -1)" 2>/dev/null || true
rm -f "$D/vc6/Bin/CL.EXE" "$D/vc6/Bin/C1.DLL" "$D/vc6/Bin/C1XX.DLL" "$D/vc6/Bin/C2.DLL"
cp "$T/sp6/x/vc98/bin/cl.exe" "$T/sp6/x/vc98/bin/c1.dll" "$T/sp6/x/vc98/bin/c1xx.dll" "$D/vc6/Bin/"
echo "58a4c2028efd5b894eef0f099ba43947  $T/sp6/x/os/system/msvcep.dll" | md5sum -c --quiet
cp "$T/sp6/x/os/system/msvcep.dll" "$D/vc6/Bin/c2.dll"

[ -n "${KEEP_DOWNLOADS:-}" ] || rm -rf "$DL"
echo "toolchain ready in $D ($(du -sh "$D" | cut -f1))"
