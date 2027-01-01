"""Link an exe from our sources, with the drafts in the places that do not match yet.

    python -I tools/compose.py        (first: the sources with their drafts, parts can run side by side)
    python -I tools/link.py           (writes build/exe/mc2_ours.exe, .map and link.txt, the messages of the linker)
    python -I tools/link.py --args="-window -skipintro"   (adds to the arguments that Main has instead of those of the command line; for tests)

Not for matching: GameSpy is replaced by tools/exe/gamespy_off.cpp. Needs the DirectX 9.0 SDK in docs/reference/dx9sdk, and the game folder:
the import libraries of Miles and Bink are made from the names in its DLLs, and the shader byte code and the font, which are not in the repo,
are read from the retail exe. Nothing else comes from there.
"""
import os, pathlib, re, struct, subprocess, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import match as M

OUT = M.ROOT / "build/exe"
VC = pathlib.Path(M.CFG["vc7"])
DX = M.ROOT / "docs/reference/dx9sdk"
ENV = dict(os.environ, PATH=f"{VC / 'bin'};{os.environ['PATH']}",
           INCLUDE=f"{VC / 'include'};{VC / 'PlatformSDK/Include'};{VC / 'PlatformSDK/Include/prerelease'}",
           LIB=f"{VC / 'lib'};{VC / 'PlatformSDK/lib'};{DX / 'Lib'};{OUT / 'lib'}")
SHADERS = {"FresnelHeadlightsCode": 0x648658, "ProjectedMaskCode": 0x648970, "ProjectedMaskWindowsCode": 0x648A00, "ProjectedMaskCarCode": 0x648A98,
           "ProjectedMaskDetailMapCode": 0x648B18, "UnlitSkinnedCode": 0x675868, "LitSkinnedCode": 0x675950, "LitSkinned3Code": 0x675B30,
           "CubeMapFresnelCode": 0x675DF0, "FresnelCode": 0x676088}


def run(tool, *args):
    return subprocess.run([str(VC / "bin" / tool), *map(str, args)], env=ENV, cwd=OUT, capture_output=True, text=True, errors="replace", timeout=110)


def import_library(name):
    """The import library of a DLL in the game folder, from the names that it exports."""
    lib = OUT / f"lib/{name}.lib"
    if lib.exists():
        return
    lib.parent.mkdir(parents=True, exist_ok=True)
    data = (pathlib.Path(M.CFG["exe"]).parent / f"{name}.dll").read_bytes()
    pe = struct.unpack_from("<I", data, 60)[0]
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    sections = [struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8) for i in range(count)]
    at = lambda rva: next(raw + rva - va for size, va, rawsize, raw in sections if va <= rva < va + max(size, rawsize))
    table = at(struct.unpack_from("<I", data, pe + 24 + 96)[0])
    total, names = struct.unpack_from("<I", data, table + 24)[0], at(struct.unpack_from("<I", data, table + 32)[0])
    exports = []
    for i in range(total):
        start = at(struct.unpack_from("<I", data, names + 4 * i)[0])
        exports.append(data[start:data.index(b"\0", start)].decode())
    (OUT / f"lib/{name}.def").write_text(f"LIBRARY {name}.dll\nEXPORTS\n" + "\n".join(n[1:] if n[0] == "_" and "@" in n else n for n in exports) + "\n")
    done = run("lib.exe", "/nologo", "/machine:ix86", f"/def:lib/{name}.def", f"/out:{lib}")
    if done.returncode:
        sys.exit(done.stdout)
    # LIB notes the decorated names without their underscore ("no prefix"), but these DLLs export them with it
    data, i = bytearray(lib.read_bytes()), 0
    while (i := data.find(b"\0\0\xff\xff\0\0\x4c\x01", i)) >= 0:
        kind = struct.unpack_from("<H", data, i + 18)[0]
        if kind >> 2 & 7 == 2:
            struct.pack_into("<H", data, i + 18, kind & ~0x1C | 1 << 2)
        i += 20
    lib.write_bytes(data)


def shaders():
    """A source file with the shader byte code and the font of the retail exe. It stays in build/."""
    read, text = M.load_exe(), "extern const unsigned long " + ", ".join(f"{n}[]" for n in SHADERS) + ";\n"
    for name, va in SHADERS.items():
        code = []
        while not code or code[-1] != 0xFFFF:  # the end token
            code.append(struct.unpack("<I", read(va + 4 * len(code), 4))[0])
        text += f"const unsigned long {name}[] = {{ {', '.join(f'0x{c:X}' for c in code)} }};\n"
    font = ", ".join("{ " + ", ".join(map(str, read(0x675050 + 8 * i, 8))) + " }" for i in range(127))
    text += f"extern const unsigned char FontBits[][8];\nconst unsigned char FontBits[][8] = {{ {font} }};\n"
    (OUT / "shaders.cpp").write_text(text)


def main():
    import_library("mss32")
    import_library("binkw32")
    shaders()
    extra = []
    for src in (OUT / "shaders.cpp", M.ROOT / "tools/exe/gamespy_off.cpp"):
        obj = OUT / f"{src.stem}.obj"
        done = run("cl.exe", *M.FLAGS, f"/I{M.ROOT / 'src'}", f"/Fo{obj}", src)
        if done.returncode:
            sys.exit(done.stdout)
        extra.append(obj)
    objects = [OUT / "obj" / p.relative_to(M.ROOT / "src").with_suffix(".obj") for p in M.sources()]
    more = next((a[7:] for a in sys.argv[1:] if a.startswith("--args=")), "")
    if more:
        text = (M.ROOT / "src/mcgame/mc.cpp").read_text()
        fixed = "-archive=assets_p.dat"
        if text.count(fixed) != 1:
            sys.exit("mc.cpp: the arguments of Main are not where they were")
        src, obj = OUT / "mc_args.cpp", OUT / "mc_args.obj"
        src.write_text(text.replace(fixed, f"{fixed} {more}"))
        done = run("cl.exe", *M.FLAGS, f"/I{M.ROOT / 'src'}", f"/I{M.ROOT / 'src/age'}", f"/Fo{obj}", src)
        if done.returncode:
            sys.exit(done.stdout)
        objects[objects.index(OUT / "obj/mcgame/mc.obj")] = obj
    missing = [p for p in objects if not p.exists()]
    if missing:
        sys.exit(f"{len(missing)} objects are missing, run compose.py first: {missing[0]}")
    libs = "libc libcp oldnames mss32 binkw32 d3d9 dinput8 dxguid WSock32 WinMM Kernel32 User32 Gdi32 AdvAPI32 Ole32 Uuid".split()
    (OUT / "link.rsp").write_text("\n".join(f'"{p}"' for p in [*objects, *extra]) + "\n" + "\n".join(f"{l}.lib" for l in libs) + "\n")
    done = run("link.exe", "/nologo", "/subsystem:windows", "/entry:mainCRTStartup" if "--main" in sys.argv else "/incremental:no", "/map:mc2_ours.map",
               "/out:mc2_ours.exe", "@link.rsp")
    (OUT / "link.txt").write_text(done.stdout)
    names = sorted(set(re.findall(r'unresolved external symbol (?:"[^"]*" )?\(?([^\s)]+)', done.stdout)))
    other = [l for l in done.stdout.splitlines() if ("error" in l or "warning" in l) and "LNK2001" not in l and "LNK2019" not in l]
    print("\n".join(other[:20]))
    print(f"{len(names)} symbols are missing" if names else "linked" if done.returncode == 0 else "not linked")
    return done.returncode


if __name__ == "__main__":
    sys.exit(main())
