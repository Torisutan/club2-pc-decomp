# club2-pc-decomp

A work-in-progress decompilation of **Midnight Club 2** for Windows (`mc2.exe`, Rockstar San Diego, formerly Angel Studios, 2003, built with
Visual C++ .NET 2002): C++ source whose goal is byte-identical output from the original compiler, function by function, written the way
the original source was written.

**This repository contains no files of the game.** You need your own legally obtained copy, plus the original toolchain, to verify anything.
Executables, game data and toolchains are deliberately excluded.

The project is at an early stage. The source does not link to a playable game.

## Progress

Byte-identical: **2.7 %** of the code bytes, **4.1 %** of the functions (2026-12-30)

| Folder | Functions | Bytes |
|---|---:|---:|
| `src/age/core` | 5 | 160 |
| `src/age/data` | 214 | 20,752 |
| `src/age/model` | 4 | 624 |
| `src/age/parse` | 2 | 896 |
| `src/age/text` | 9 | 880 |
| `src/age/vector` | 128 | 23,536 |
| `src/age/vehicle` | 62 | 11,936 |
| **Total** | **424** | **58,784** |

Measured against all code before the C runtime: 10,393 functions, 2,195,824 bytes with padding. That still includes third-party code
(GameSpy, zlib, DirectX), which is not separated yet. All of it is engine code (AGE, the Angel Game Engine) so far. Functions that LINK merged count once.

## Layout

| Path | What |
|---|---|
| `src/age/` | the reconstruction; every function here is byte-identical |
| `docs/wip/` | functions that are close, but not identical yet |
| `docs/evidence/` | function addresses, and names with their source |
| `tools/` | compile, compare, disassemble |

A comment `// 0x...` above a function is its address in the exe. Functions without a known name are called `FUN_` and their address.

## Checking it

You need Windows, Python 3 with `capstone`, Visual C++ 7.0 (13.00.9466), and the exe of the Steam version, unpacked
(MD5 `3b1816ce5e468abc138dcfbd88a32fae`). Copy `local.json.example` to `local.json`, set the two paths, then:

```
python -I tools/match.py
```

It compiles `src/` with `/O2 /Ob1 /Gy` and compares the bytes and the address operands of every function.

## Credits

- [OpenMM2](https://github.com/xshxdex98/OpenMM2) (GPL-3.0) and the linker map of the Midtown Madness 2 beta: names from the previous engine generation
- [mc2hook](https://github.com/Dummiesman/mc2hook) (MIT): names and class layouts
- Fireboyd78: a list of about 1,000 names for `mc2.exe`

## License

GPL-3.0, see `LICENSE`. This covers the source written here. Midnight Club 2 belongs to its owners; this project is not connected to them.
