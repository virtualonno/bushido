# Bushido

A matching decompilation and disassembly of **Bushido Blade** (*ブシドーブレード*, Lightweight / Square / Sony Computer Entertainment, 1997,
PlayStation / PS1) in C and MIPS assembly. One tree builds the Japanese, North American, and European executables,
each identical byte for byte to the one on its retail disc under the original compiler, assembler, and linker.
Sony's Runtime Library, which the game links, is reconstructed in C and MIPS assembly here too.

The full documentation is published as a static reference at [virtualonno.github.io/bushido](https://virtualonno.github.io/bushido/).

![Matching progress](https://github.com/virtualonno/bushido/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/bushido/blob/pages/assets/naming.png?raw=true)

## Builds

| Build | Region | Serial | Version | Executable | Size | Routines | Executable SHA-256 |
| --- | --- | --- | --- | --- | ---: | ---: | --- |
| `japan` | NTSC-J | SLPM-86020 | 1.1, built 1997-02-13 | `SLPM_860.20` | 604,160 B | 1,486 | `0164189a870ba87495a3c0010adb85535ae5a798bbd0dd276b88bf24ecc3ceda` |
| `usa` | NTSC-U/C | SCUS-94180 | 1.1c, built 1997-05-29 | `SCUS_941.80` | 595,968 B | 1,456 | `3db8eb15607e5f67a5efbf52143e57515bbfbfc3976e1ca6ef9150e67094e264` |
| `europe` | PAL | SCES-00899 | 1.1d, built 1997-06-19 | `SCES_008.99` | 595,968 B | 1,456 | `7f9c11d57d08358f8513a0886233ebbcfbcfbda178f7eceb725af70deb2db3ce` |

The version is the banner the executable prints at boot and the date its build stamp records. Each disc is
one MODE2/2352 data track:

| Build | Disc image | Size | `.bin` SHA-256 | `.cue` SHA-256 |
| --- | --- | ---: | --- | --- |
| `japan` | `Bushido Blade (Japan).bin` | 510,021,792 B | `7d89b9254c5001ad7fc4f0c2fc3cda9600417d075292c34d3b60aa3b600dba96` | `f68bde9f810797f7c1343f0f88653e3d2821e63685be4535f722987625db765d` |
| `usa` | `Bushido Blade (USA).bin` | 582,258,768 B | `c5cba1e3e8bc68f15e32492907ac37add7f8e8d3e10ddb36742a729ce1a970bf` | `20f9af8aa85f6e2c6b2fa9eaa8a5b204634dd573b1aab4a2ef24de15f875546d` |
| `europe` | `Bushido Blade (Europe).bin` | 582,475,152 B | `c8851f243fa8d7e6350488039024640beb5aa80b9a53473de86993201733ac4f` | `100a49823ccbf1adc754f778ab09dafc8ba8e4cc77b2aa8267523ae2529472b8` |

## State

- **Every byte of the three executables comes from this tree,** except the loading-screen picture (below).
  Built with the original tools, each relinks identical to its retail executable: the game's own code (984
  symbol-table rows in the North American and European builds and 1,006 in the Japanese, corresponding to
  983 / 1,005 / 983 game routines in the runtime coverage catalogue), all its initialized data, and the Runtime
  Library modules the game links. All three builds are also verified in bounded multi-region headless
  PlayStation gameplay runs (NTSC-U, NTSC-J, PAL 50 Hz), alongside a +4,096-byte shifted-layout probe of
  `SCUS_941.80` moving `.text`, `.data`, `.sdata`, `.sbss`, and `.bss` while `.rdata` stays at the load base
  ([docs/building.md](docs/building.md#bounded-runtime-and-shiftability-verification)).
- **Source composition:** 98 C units (97 game units plus `src/globals.c`) and 5 hand-written MIPS
  assembly units (`src/call_thunk.s`, `src/render.s`, `src/pov_tex.s`, `src/cuttable_fade.s`, `src/pov_flat.s`,
  documented in [docs/assembly.md](docs/assembly.md)), with no compiled-C assembly units remaining. Linked
  Sony Runtime Library modules are decompiled to C and assembly in `src/lib/`.
- **Non-source inputs:** the order in which the linker placed the game's uninitialized globals
  (`config/bushidoblade/commons.tsv`, derived from the original link order; [docs/building.md](docs/building.md))
  and the loading-screen picture extracted from the reader's own executable (`config/bushidoblade/assets.tsv`).
- **What matching means here.** A routine, datum or executable matches when the original tools turn this
  source into the same bytes the retail disc holds. That is a claim about the output, not about the text:
  where the compiler's output does not decide a construct, the source's form is a reconstruction, and the
  names are mostly descriptive names chosen here ([docs/names.md](docs/names.md) says which names are the
  authors' and how each was proven).
- **Only the executables are rebuilt.** Everything else on the disc (models, motion, stages, textures,
  sound, movies) is data the game loads and is not part of this tree; [docs/formats.md](docs/formats.md)
  describes it.

## Architecture

- Combat has no hit points: `gBaseHitSpheres` (scaled per fighter into RAM and transformed onto the 1 KB scratchpad each frame) are intersected against swept blade trajectories (`src/collision.c`, `src/combat_hit.c`), while `MotionPlacement` trigger graphs in the loaded motion archive drive every attack, guard, wound reaction, and blade lock ([docs/systems/combat.md](docs/systems/combat.md), [docs/systems/fighter.md](docs/systems/fighter.md)).
- Four hand-written MIPS/GTE assembly units (alongside a fifth callback thunk, `src/call_thunk.s`; [docs/assembly.md](docs/assembly.md)) transform and sort scene-graph meshes through the PlayStation's 1 KB scratchpad (`0x1F800000`) with perspective subdivision, first-person mannequin drawers, cuttable-prop fades, and VRAM palette-swap distance fog ([docs/systems/rendering.md](docs/systems/rendering.md), [docs/systems/lighting.md](docs/systems/lighting.md)).
- A real-time mass-spring cloth solver animates fighter garments and stage banners against limb colliders ([docs/systems/cloth.md](docs/systems/cloth.md)), while stages connect through arena portals and support cuttable props ([docs/systems/stages.md](docs/systems/stages.md)).
- Japan (`SLPM-86020`), North America (`SCUS-94180`), and Europe (`SCES-00899`) build from one source tree (`#ifdef VERSION_JP` / `VERSION_EU`), preserving Japan's 24-bit direct-display `STR/` movie path and analog-controller menu alongside the Western 16-bit textured-strip `STR16/` subtitled movie player and PAL video timing ([docs/history.md](docs/history.md), [docs/systems/movies.md](docs/systems/movies.md)).

## The build

This repository holds no file of the game or of Sony's development kit. It states the
build as facts: each tool by name, version and SHA-256, the options each part is compiled and assembled with,
the link order, the kit's headers by SHA-256, and each executable's SHA-256
([docs/building.md](docs/building.md) and the tables in `config/bushidoblade/`). With exactly those tools, this
source was built into all three executables, and each is identical byte for byte to its retail one.

To do the same, a reader needs their own disc image matching a SHA-256 above and the period tools: SN Systems'
PsyQ preprocessor, compilers, assemblers, GTE post-processor and linker, and Sony's Runtime Library 3.6
headers. One array the source includes is not in the tree: the loading-screen picture, which
`src/font_hud.c` includes from the reader's own executable (`config/bushidoblade/assets.tsv` gives its address,
size and SHA-256 in each build). Several of the tools are DOS programs of 1994 and 1995; how to run them is
the reader's choice.

### Verifying with `build.sh`

`build.sh` is a standalone POSIX shell script generated from the tables in `config/bushidoblade/`. Point it at
your copies of the required PsyQ kit slots (`PSYQ_3_6` — Runtime Library 3.6 headers from `DTL-S2310` paired with
the pinned Win32 tools from Japanese PsyQ 4.0 `DTL-S2320` and 4.3 `DTL-S2340` — plus `PSYQ_3_3_DOS`,
`PSYQ_3_5_DOS`, `PSYQ_3_6_DOS`, or pass all unmodified disc trees in `PSYQ_ROOTS`; see
[docs/building.md](docs/building.md#the-tools)), your retail executables (`SCUS_EXE`, `SLPM_EXE`, `SCES_EXE`, or
`ORIG_DIR`), and a `DOS_RUNNER` (plus `WIN32_RUNNER` off Windows), then run `sh build.sh`. It verifies every tool
and SDK header by SHA-256, compiles all 12 libraries and 103 game units from source, links all three executables,
and checks each SHA-256.

```
export PSYQ_3_6=/path/to/psyq-3.6 PSYQ_3_3_DOS=/path/to/psyq-3.3-dos
export PSYQ_3_5_DOS=/path/to/psyq-3.5-dos PSYQ_3_6_DOS=/path/to/psyq-3.6-dos
export ORIG_DIR=/path/to/your/executables DOS_RUNNER=/path/to/a/dos/runner
sh build.sh
```

It needs only a POSIX shell with its standard utilities and `sha256sum` or `shasum`; `sh build.sh --help` lists
every variable and option. A run that reproduces all three executables ends with
`Verified 3 executable(s) cleanly.`; any input or result whose SHA-256 differs stops it with an error.

`.github/workflows/verify.yml` publishes the committed objdiff match reports under `config/bushidoblade/reports/`
on pushes to `master` without compiling in CI and skips cleanly on forks. Local byte-for-byte verification runs
through `sh build.sh`; the period toolchains and retail executables are not in this repository.

## Layout

| Path | Holds |
| --- | --- |
| `src/*.c`, `src/*.s` | The game's own code: 97 C units, 5 hand-written assembly units (one per object of the original link, each named for what it holds), and `src/globals.c`, which defines the uninitialized globals no other unit defines. |
| `src/lib/<library>/` | Sony's Runtime Library, decompiled, one file per module, under the directories Sony's objects record (`api`, `c2`, `card`, `cd`, `etc`, `gpu`, `gte`, `press`, `snd`, `spu`; LIBCOMB's and LIBSN's record none, and sit in `comb` and `libsn`), with a header beside the modules when only they include it. Each `<LIB>.LST` lists its library's members in archive order. |
| `include/` | The game's headers: its records, constants and declarations; and the library's headers that modules of several directories, or the game, include. |
| `config/bushidoblade/` | The build as tables (`tools.tsv`, `flags.tsv`, `builds.tsv`, `libraries.tsv`, `assets.tsv`, `headers.sha256`), the linker command file `SCUS.LNK`, the declared commons order `commons.tsv`, and the per-executable match reports under `reports/`. |
| `build.sh` | Standalone POSIX shell script generated from `config/bushidoblade/` that verifies inputs, compiles every library and game unit, links all three executables, and checks each SHA-256. |
| `docs/` | The documents below. |
| `assets/` | Redrawn PC-98 style pixel-art covers; the progress images live on the `pages` branch. |

Where the builds differ, the source says so with `#ifdef VERSION_JP` (Japan) or `VERSION_EU` (Europe); the
North American build is the unconditioned text.

## Documents

- [Online documentation](https://virtualonno.github.io/bushido/): all reference chapters, subsystem guides, and progress figures rendered as a static document.
- [docs/building.md](docs/building.md): toolchain identification, library recipes, declared commons order, and verification bounds.
- [docs/program-map.md](docs/program-map.md): memory map, main loop, key records, and subsystem index.
- [docs/formats.md](docs/formats.md): disc archives and binary file formats with the routines that parse them.
- [docs/names.md](docs/names.md): linker-proven original names, literal string provenance, and descriptive naming conventions.
- [docs/history.md](docs/history.md): code, data, and timing differences across the Japanese, North American, and European builds.
- [docs/kept-constructs.md](docs/kept-constructs.md): constructs retained in unusual C form because the original bytes require them.
- [docs/assembly.md](docs/assembly.md): provenance of the five hand-written MIPS assembly units and Sony's Runtime Library assembly modules.
- [docs/findings.md](docs/findings.md): unreachable code, unused tables, rare behaviours, and build quirks with source or disc proof.
- [docs/systems/](docs/systems/): twenty-eight subsystem guides indexed in [docs/program-map.md](docs/program-map.md#systems).

## Licence

Original game: **Bushido Blade** © 1997 Square / Lightweight, published by Sony Computer Entertainment. No
original game files are in this repository; the cover images in `assets/` are redrawn PC-98 style pixel art,
not scans or downsampled photographs of retail box art.

The material authored here (reconstructed source text, names, comments, documentation, and build
configuration) is licensed under both the Viral Public License ([LICENSE-VPL](LICENSE-VPL)) and the Source
Seppuku License ([LICENSE-SSL](LICENSE-SSL)). That grant covers only what is authored here; the original game
and Sony's PlayStation SDK remain their respective owners'.
