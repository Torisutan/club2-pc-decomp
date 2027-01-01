# club2-pc-decomp

A work-in-progress decompilation of **Midnight Club 2** for Windows (`mc2.exe`, Rockstar San Diego, formerly Angel Studios, 2003, built with
Visual C++ .NET 2002): C++ source whose goal is byte-identical output from the original compiler, function by function, written the way
the original source was written.

**This repository contains no files of the game.** You need your own legally obtained copy, plus the original toolchain, to verify anything.
Executables, game data and toolchains are deliberately excluded.

The project is at an early stage. The source does not link to a playable game.

## Progress

Byte-identical: **74.2 %** of the code bytes, **94.3 %** of the functions, third-party libraries not counted (2027-01-01)

| Folder | Functions | Bytes |
|---|---:|---:|
| `src/age/agesnd` | 160 | 20,512 |
| `src/age/atl` | 4 | 464 |
| `src/age/cam` | 58 | 9,296 |
| `src/age/core` | 51 | 4,288 |
| `src/age/cranimation` | 105 | 17,264 |
| `src/age/data` | 268 | 28,624 |
| `src/age/fx` | 40 | 6,608 |
| `src/age/gfx` | 322 | 50,928 |
| `src/age/input` | 119 | 23,264 |
| `src/age/memory` | 38 | 4,400 |
| `src/age/model` | 5 | 656 |
| `src/age/net` | 93 | 20,544 |
| `src/age/parse` | 2 | 896 |
| `src/age/ph` | 871 | 175,104 |
| `src/age/snd_control` | 157 | 12,960 |
| `src/age/swptx` | 41 | 12,544 |
| `src/age/text` | 54 | 9,312 |
| `src/age/ui` | 249 | 26,720 |
| `src/age/vector` | 140 | 28,464 |
| `src/age/vehicle` | 210 | 34,752 |
| `src/age/zipfile` | 39 | 5,824 |
| `src/mcai` | 938 | 146,960 |
| `src/mcaudio` | 284 | 37,360 |
| `src/mcbanger` | 115 | 16,448 |
| `src/mceffects` | 167 | 38,720 |
| `src/mcfe` | 596 | 179,936 |
| `src/mcgame` | 1695 | 305,296 |
| `src/mchud` | 329 | 62,032 |
| `src/mclevel` | 251 | 48,880 |
| `src/mcped` | 148 | 22,624 |
| `src/mcraceed` | 100 | 35,296 |
| `src/mcui` | 391 | 79,104 |
| Made by the compiler from these (`tools/generated.py`) | 1,307 | 103,984 |
| **Total** | **9,347** | **1,570,064** |

Measured against the engine and game code: 9,909 functions, 2,116,544 bytes with padding. Third-party code linked into the exe does not
count: the C runtime, GameSpy (493 functions, 69,280 bytes) and zlib 1.1.3 (18 functions, 10,000 bytes; all byte-identical, in `src/zlib`).
DirectX, Miles and Bink are DLLs, so they were never part of it. `src/age` is the engine (AGE, the Angel Game Engine), `src/mc*` the game.
Functions that LINK merged count once. The row "Made by the compiler" has the destructors, inline methods and templates that the compiler
generates from the source and that are byte-identical too; they have been counted since 2027-01-01.

## Layout

| Path | What |
|---|---|
| `src/` | the reconstruction; every function here is byte-identical |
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
- zlib by Jean-loup Gailly and Mark Adler, in `src/zlib`, under its own license
- `src/age/net/md5c.c` is derived from the RSA Data Security, Inc. MD5 Message-Digest Algorithm; `desc.c` next to it is the DES code of RSAREF 2.0. Both keep their notices
- [OpenMC2](https://github.com/OpenMC2/OpenMC2) (GPL-3.0, LRFLEW): parts of `src/mcgame/game.c`

## License

GPL-3.0, see `LICENSE`. This covers the source written here. Midnight Club 2 belongs to its owners; this project is not connected to them.
