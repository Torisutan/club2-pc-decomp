# club2-pc-decomp

A work-in-progress decompilation of **Midnight Club 2** for Windows (`mc2.exe`, Rockstar San Diego, formerly Angel Studios, 2003, built with
Visual C++ .NET 2002): C++ source whose goal is byte-identical output from the original compiler, function by function, written the way
the original source was written.

**This repository contains no files of the game.** You need your own legally obtained copy, plus the original toolchain, to verify anything.
Executables, game data and toolchains are deliberately excluded.

The project is at an early stage. The source does not link to a playable game.

## Progress

Byte-identical: **64.0 %** of the code bytes, **79.2 %** of the functions, third-party libraries not counted (2027-01-01)

| Folder | Functions | Bytes |
|---|---:|---:|
| `src/age/agesnd` | 159 | 20,400 |
| `src/age/atl` | 3 | 304 |
| `src/age/cam` | 57 | 8,912 |
| `src/age/core` | 51 | 4,208 |
| `src/age/cranimation` | 105 | 17,264 |
| `src/age/data` | 267 | 28,496 |
| `src/age/fx` | 36 | 5,376 |
| `src/age/gfx` | 317 | 49,824 |
| `src/age/input` | 119 | 23,056 |
| `src/age/memory` | 38 | 4,400 |
| `src/age/model` | 5 | 656 |
| `src/age/net` | 93 | 20,544 |
| `src/age/parse` | 2 | 896 |
| `src/age/ph` | 818 | 138,048 |
| `src/age/snd_control` | 157 | 12,960 |
| `src/age/swptx` | 37 | 10,416 |
| `src/age/text` | 49 | 8,864 |
| `src/age/ui` | 249 | 26,720 |
| `src/age/vector` | 132 | 25,872 |
| `src/age/vehicle` | 205 | 33,904 |
| `src/age/zipfile` | 39 | 5,824 |
| `src/mcai` | 906 | 130,608 |
| `src/mcaudio` | 283 | 37,328 |
| `src/mcbanger` | 114 | 14,960 |
| `src/mceffects` | 164 | 36,528 |
| `src/mcfe` | 588 | 166,208 |
| `src/mcgame` | 1675 | 291,856 |
| `src/mchud` | 327 | 61,760 |
| `src/mclevel` | 248 | 48,656 |
| `src/mcped` | 141 | 18,592 |
| `src/mcraceed` | 98 | 26,720 |
| `src/mcui` | 384 | 74,176 |
| **Total** | **7,866** | **1,354,336** |

Measured against the engine and game code: 9,940 functions, 2,116,544 bytes with padding. Third-party code linked into the exe does not
count: the C runtime, GameSpy (494 functions, 69,280 bytes) and zlib 1.1.3 (18 functions, 10,000 bytes; all byte-identical, in `src/zlib`).
DirectX, Miles and Bink are DLLs, so they were never part of it. `src/age` is the engine (AGE, the Angel Game Engine), `src/mc*` the game.
Functions that LINK merged count once.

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
