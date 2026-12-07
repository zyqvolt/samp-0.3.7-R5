#!/usr/bin/env python3
"""Build SA-MP 0.3.7-R5 (sa-mp.sln, Release|Win32) with VC7.1 under Wine, without devenv.

Reads the .vcproj files and runs the same cl/lib/link steps Visual Studio .NET 2003 would.
Usage: build.py <repo> <tools>   (tools = folder made by setup-toolchain.sh: vs/, sdk/, dx/in/)
Wine prefix: $R5_WINEPREFIX (default <tools>/wine), created on first use.
Writes <repo>/build/binaries/Release/samp.dll + samp.map + samp.pdb.
"""
import re, os, subprocess, sys, collections
import xml.etree.ElementTree as ET

REPO, TOOLS = map(os.path.abspath, sys.argv[1:3])
VS = os.path.join(TOOLS, "vs")
DX = os.path.join(TOOLS, "dx", "in")
OUT = os.path.join(REPO, "build")
BIN = os.path.join(OUT, "binaries", "Release")
LIBS = os.path.join(OUT, "libraries", "Release")


def win(path):
    return "Z:" + os.path.abspath(path).replace("/", "\\")


ENV = dict(os.environ, WINEARCH="win32", WINEDEBUG="-all",
           WINEPREFIX=os.environ.get("R5_WINEPREFIX") or os.path.join(TOOLS, "wine"))
# One build at a time per Wine prefix: concurrent builds sharing a wineserver can deadlock
# (cl.exe left defunct, build never finishes). Later builds wait for the lock.
import fcntl
_lock = open(ENV["WINEPREFIX"].rstrip("/") + ".build.lock", "a")
fcntl.flock(_lock, fcntl.LOCK_EX)
if not os.path.isdir(ENV["WINEPREFIX"]):
    subprocess.run(["wineboot", "-i"], env=ENV, capture_output=True)
ENV["INCLUDE"] = ";".join(win(p) for p in (f"{VS}/Vc7/include", f"{TOOLS}/sdk/include", f"{DX}/Include"))
ENV["LIB"] = ";".join(win(p) for p in (f"{VS}/Vc7/lib", f"{TOOLS}/sdk/lib", f"{DX}/Lib/x86"))
DX_DIR = r"C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (April 2005)"


# Detours 1.5 was linked into R5 as a prebuilt VC6 SP6 library (Rich header: Utc12 C++ build 9782).
# When <tools>/vc6 exists (VC6 RTM + SP6 cl/c1/c1xx + processor-pack c2), Detours is compiled with it.
VC6 = os.path.join(TOOLS, "vc6")
VC6_PROJECTS = {"detours"} if os.path.isdir(VC6) else set()
ENV6 = dict(ENV, INCLUDE=win(f"{VC6}/Include"), LIB=win(f"{VC6}/Lib"))


def run(tool, args, cwd, vc6=False):
    if tool == "rc":  # rc.exe takes no response file
        p = subprocess.run(["wine", f"{VS}/Vc7/bin/rc.exe"] + args, cwd=cwd, env=ENV,
                           capture_output=True, text=True, errors="replace")
        if p.returncode != 0:
            print((p.stdout + p.stderr)[-6000:]); sys.exit(f"rc failed in {cwd}")
        return p.stdout
    rsp = os.path.join(cwd, f"_{tool}.rsp")
    with open(rsp, "w", encoding="cp1252", newline="\r\n") as f:
        f.write("\n".join(args) + "\n")
    exe = f"{VC6}/Bin/{tool}.exe" if vc6 else f"{VS}/Vc7/bin/{tool}.exe"
    p = subprocess.run(["wine", exe, "@" + os.path.basename(rsp)],
                       cwd=cwd, env=ENV6 if vc6 else ENV, capture_output=True, text=True, errors="replace")
    os.remove(rsp)
    out = p.stdout + p.stderr
    errors = [l for l in out.splitlines() if " error " in l or "fatal error" in l]
    if p.returncode != 0 or errors:
        print(out[-6000:])
        sys.exit(f"{tool} failed in {cwd}")
    return out


def load(path):
    raw = open(path, "rb").read().decode("cp1252")
    return ET.fromstring(raw.split("?>", 1)[1])


def expand(value, proj, intdir, outdir):
    return (value.replace("$(SolutionDir)", REPO + os.sep).replace("$(ConfigurationName)", "Release")
            .replace("$(ProjectName)", proj).replace("$(IntDir)", intdir).replace("$(OutDir)", outdir)
            .replace("$(ProjectDir)", ".\\").replace("\\", os.sep))


def fix_path(value):
    """vcproj paths: DirectX SDK location -> our copy; Windows separators -> Wine."""
    value = value.strip('"')
    if value.startswith(DX_DIR):
        return win(DX + value[len(DX_DIR):].replace("\\", "/"))
    return value


def cl_flags(a, proj, intdir, outdir):
    f = ["/nologo", "/c"]
    opt = a.get("Optimization", "2")
    f += {"0": ["/Od"], "1": ["/O1"], "2": ["/O2"], "3": ["/Ox"], "4": []}[opt]
    if a.get("GlobalOptimizations") == "TRUE": f.append("/Og")
    if "InlineFunctionExpansion" in a: f.append("/Ob" + a["InlineFunctionExpansion"])
    if a.get("EnableIntrinsicFunctions") == "TRUE": f.append("/Oi")
    if a.get("FavorSizeOrSpeed") == "1": f.append("/Ot")
    if a.get("FavorSizeOrSpeed") == "2": f.append("/Os")
    if a.get("OmitFramePointers") == "TRUE": f.append("/Oy")
    if a.get("OmitFramePointers") == "FALSE" and opt != "0": f.append("/Oy-")
    for d in filter(None, a.get("AdditionalIncludeDirectories", "").split(";")):
        f.append("/I" + '"' + fix_path(expand(d, proj, intdir, outdir).replace(os.sep, "\\")) + '"')
    for d in filter(None, a.get("PreprocessorDefinitions", "").split(";")):
        f.append("/D" + d)
    if a.get("StringPooling") == "TRUE": f.append("/GF")
    if a.get("ExceptionHandling", "TRUE") == "TRUE": f.append("/EHsc")
    f.append({"0": "/MT", "1": "/MTd", "2": "/MD", "3": "/MDd"}[a.get("RuntimeLibrary", "2")])
    if "StructMemberAlignment" in a:
        f.append({"1": "/Zp1", "2": "/Zp2", "3": "/Zp4", "4": "/Zp8", "5": "/Zp16"}[a["StructMemberAlignment"]])
    if a.get("BufferSecurityCheck") == "TRUE": f.append("/GS")
    if a.get("EnableFunctionLevelLinking") == "TRUE": f.append("/Gy")
    if a.get("RuntimeTypeInfo") == "FALSE": f.append("/GR-")
    if a.get("RuntimeTypeInfo") == "TRUE": f.append("/GR")
    f.append("/W" + a.get("WarningLevel", "1"))
    if a.get("DebugInformationFormat") == "3":
        pdb = expand(a.get("ProgramDataBaseFileName", "$(IntDir)\\vc70.pdb"), proj, intdir, outdir)
        f += ["/Zi", '/Fd"' + win(pdb) + '"']
    for inc in filter(None, a.get("ForcedIncludeFiles", "").split(";")):
        f.append("/FI" + inc)
    f += a.get("AdditionalOptions", "").split()
    return f


def project(path):
    t = load(os.path.join(REPO, path))
    pdir = os.path.dirname(os.path.join(REPO, path))
    name = t.get("Name")
    cfg = next(c for c in t.iter("Configuration") if c.get("Name") == "Release|Win32")
    # relative paths in the .vcproj are relative to the project file, not the cwd
    # (cwd-relative "..\build" made every checkout share /srv/r5/build/intermediate)
    intdir = os.path.normpath(os.path.join(pdir, expand(cfg.get("IntermediateDirectory"), name, "", "")))
    outdir = os.path.normpath(os.path.join(pdir, expand(cfg.get("OutputDirectory"), name, intdir, "")))
    os.makedirs(intdir, exist_ok=True); os.makedirs(outdir, exist_ok=True)
    tools = {tl.get("Name"): dict(tl.attrib) for tl in cfg.iter("Tool")}
    base = tools.get("VCCLCompilerTool", {})

    groups = collections.OrderedDict(); objs = []; res = []
    for fe in t.iter("File"):
        rel = fe.get("RelativePath"); ext = os.path.splitext(rel)[1].lower()
        over = {}; excluded = False
        for fc in fe.iter("FileConfiguration"):
            if fc.get("Name") == "Release|Win32":
                excluded = fc.get("ExcludedFromBuild") == "TRUE"
                for tl in fc.iter("Tool"):
                    over.update({k: v for k, v in tl.attrib.items() if k != "Name"})
        if excluded: continue
        if ext in (".c", ".cpp"):
            attrs = dict(base)
            for k, v in over.items():
                if k == "ForcedIncludeFiles" and "$(NoInherit)" in v:
                    attrs[k] = v.replace(";$(NoInherit)", "")
                else:
                    attrs[k] = v
            obj = os.path.join(intdir, os.path.splitext(os.path.basename(rel.replace("\\", "/")))[0] + ".obj")
            objs.append(obj)
            key = tuple(cl_flags(attrs, name, intdir, outdir))
            groups.setdefault(key, []).append(rel)
        elif ext == ".rc":
            res.append(rel)
        elif ext == ".obj":
            objs.append(os.path.normpath(os.path.join(pdir, rel.replace("\\", "/"))))

    # Incremental: only sources newer than their .obj (R5_FULL=1 forces everything; header edits need it).
    full = os.environ.get("R5_FULL") == "1"
    def stale(rel):
        obj = os.path.join(intdir, os.path.splitext(os.path.basename(rel.replace("\\", "/")))[0] + ".obj")
        src = os.path.join(pdir, rel.replace("\\", "/"))
        return full or not os.path.exists(obj) or os.path.getmtime(src) > os.path.getmtime(obj)
    todo = {k: [f for f in v if stale(f)] for k, v in groups.items()}
    count = sum(len(v) for v in todo.values())
    print(f"[{name}] compiling {count} of {len(objs)} files", flush=True)
    if name in VC6_PROJECTS and count:  # VC6 cannot reuse a VC7-format program database
        for f in os.listdir(intdir) if os.path.isdir(intdir) else []:
            if f.endswith((".pdb", ".idb")): os.remove(os.path.join(intdir, f))
    for flags, files in todo.items():
        if files:
            run("cl", list(flags) + ['/Fo"' + win(intdir) + '\\\\"'] + files, pdir, vc6=name in VC6_PROJECTS)
    if count == 0 and cfg.get("ConfigurationType") == "4" and \
            os.path.exists(expand(tools["VCLibrarianTool"]["OutputFile"], name, intdir, outdir)):
        return

    if cfg.get("ConfigurationType") == "4":
        lib = expand(tools["VCLibrarianTool"]["OutputFile"], name, intdir, outdir)
        run("lib", ["/nologo", '/OUT:"' + win(lib) + '"'] + ['"' + win(o) + '"' for o in objs], pdir)
        print(f"[{name}] -> {os.path.relpath(lib, REPO)}")
        return

    rc_tool = tools.get("VCResourceCompilerTool", {})
    for r in res:
        out = os.path.join(intdir, os.path.splitext(os.path.basename(r))[0] + ".res")
        args = ["/l", "0x409"] + ["/d" + d for d in filter(None, rc_tool.get("PreprocessorDefinitions", "").split(";"))]
        args += ["/i" + d for d in filter(None, rc_tool.get("AdditionalIncludeDirectories", "").split(";"))]
        run("rc", args + ["/fo" + win(out), r], pdir)
        objs.append(out)

    ln = tools["VCLinkerTool"]
    dll = expand(ln["OutputFile"], name, intdir, outdir)
    args = ["/nologo", "/DLL", '/OUT:"' + win(dll) + '"', "/INCREMENTAL:NO", "/MACHINE:X86"]
    args += ln.get("AdditionalOptions", "").split()
    for d in filter(None, ln.get("AdditionalLibraryDirectories", "").split(";")):
        args.append('/LIBPATH:"' + fix_path(expand(d, name, intdir, outdir).replace(os.sep, "\\")) + '"')
    if ln.get("GenerateDebugInformation") == "TRUE":
        pdb = ln["ProgramDatabaseFile"]
        if re.match(r"^[A-Za-z]:\\", pdb):  # absolute Windows path (R5's own PDB path): create it in the Wine prefix
            host = os.path.join(ENV["WINEPREFIX"], "drive_" + pdb[0].lower(), *pdb[3:].split("\\"))
            os.makedirs(os.path.dirname(host), exist_ok=True)
            if os.path.exists(host): os.remove(host)  # a fresh PDB has age 1, like R5's
            args += ["/DEBUG", '/PDB:"' + pdb + '"']
        else:
            args += ["/DEBUG", '/PDB:"' + win(expand(pdb, name, intdir, outdir)) + '"']
    args += ["/SUBSYSTEM:WINDOWS" if ln.get("SubSystem") == "2" else "/SUBSYSTEM:CONSOLE"]
    if ln.get("OptimizeReferences") == "2": args.append("/OPT:REF")
    if ln.get("EnableCOMDATFolding") == "2": args.append("/OPT:ICF")
    if ln.get("OptimizeReferences") == "1": args.append("/OPT:NOREF")
    if ln.get("EnableCOMDATFolding") == "1": args.append("/OPT:NOICF")
    if "ImportLibrary" in ln: args.append('/IMPLIB:"' + win(expand(ln["ImportLibrary"], name, intdir, outdir)) + '"')
    args.append('/MAP:"' + win(os.path.splitext(dll)[0] + ".map") + '"')
    # Visual Studio .NET 2003 passes AdditionalDependencies before the project's own object files.
    args += ln.get("AdditionalDependencies", "").split()
    args += ['"' + win(o) + '"' for o in objs]
    run("link", args, pdir)
    if os.path.basename(dll).lower() == "samp.dll":  # R5's link time and PDB GUID, then the checksum
        subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "stamp.py"), dll], check=True)
    print(f"[{name}] -> {os.path.relpath(dll, REPO)}")


for p in ["third-party/zlib.vcproj", "third-party/lzma.vcproj", "third-party/RakNet.vcproj",
          "third-party/detours.vcproj", "source/saco.vcproj"]:
    project(p)
