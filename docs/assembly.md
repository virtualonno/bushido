# Assembly units

All 98 of Bushido Blade's own C translation units are decompiled to C; **zero** compiled-C assembly units
remain in the tree. Five game units under `src/` remain MIPS R3000A assembly (four GTE rendering units plus one
callback thunk) because the retail machine code exhibits hand-written instruction and ABI patterns that the
game's C compiler never emits. This tree assembles them with SN Systems `ASMPSX` using reconstructed assembler
directives (`opt c+,at-,m+` / `opt at+`) and PsyQ `INLINE_A.H` / `include/gte_word.inc` macro spellings that
reproduce the retail bytes; those directive and macro spellings are a reconstruction choice here, not recovered
original source text. Separately, `src/lib/` holds 90 assembly modules from Sony's PlayStation Runtime Library
alongside 106 C modules.

## Game assembly units (`src/*.s`)

| Unit | Routines (`SCUS`/`SCES` / `SLPM`) | `.text` span (`SCUS`/`SCES`) | `.rdata` | Role |
| --- | ---: | --- | ---: | --- |
| `src/call_thunk.s` | 1 / 1 | `0x8002837C..0x800283A8` (44 B) | — | Unused callback thunk preserving its first argument |
| `src/render.s` | 68 / 74 | `0x800283BC..0x8002FE94` (31,448 B) | 1,004 B | Core 3D display-list renderer, polygon drawers, and GTE math |
| `src/pov_tex.s` | 2 / 2 | `0x800336DC..0x80033A5C` (896 B) | — | First-person POV overlay textured polygon drawers |
| `src/cuttable_fade.s` | 2 / 2 | `0x80036528..0x80036918` (1,008 B) | — | Fading textured drawers for falling cut props |
| `src/pov_flat.s` | 2 / 2 | `0x80037DB0..0x8003815C` (940 B) | — | First-person POV overlay flat-shaded polygon drawers |

The retail machine code of these five units exhibits instruction and ABI patterns that the game's C compiler
(GNU C 2.7.2 / `CC1PSX` at `-O2 -G8`) never emits:

- **Trapping signed arithmetic (`add`, `addi`, `sub`):** `CC1PSX` emits only non-trapping `addu`, `addiu`,
  and `subu` for integer arithmetic and stack adjustments; across all five retail spans there are 628 trapping
  `add`, `addi`, and `sub` instructions (1 in `call_thunk.s`, 596 in `render.s`, 13 in `pov_tex.s`, 5 in
  `cuttable_fade.s`, and 13 in `pov_flat.s`).
- **Direct `$at` register use (in the four rendering units):** the retail rendering routines use `$at` as a
  general scratch register across address calculations and depth-limit comparisons outside assembler macro
  expansions; the reconstructed `ASMPSX` source expresses this under `opt at-`, toggling `opt at+` only
  around symbolic global stores such as `sw s6,gPacketCursor`.
- **Non-ABI register contracts (in the four rendering units):** the polygon drawers and scene-node handlers
  pass state across calls in callee-saved registers (`$s0` mesh stream, `$s1` scratchpad base `0x1F800000`,
  `$s2` `SceneNode`, `$s3` `LightSlot`, `$s4` primitive dispatch table, `$s5` coordinate shift, `$s6` view
  matrix, `$s7` render queue cursor) rather than through `$a0..$a3`.
- **Direct GTE coprocessor scheduling (in the four rendering units):** the retail code interleaves
  `lwc2`/`swc2`/`mtc2`/`mfc2`/`ctc2` and GTE coprocessor instructions with MIPS loads, stores, and delay
  slots in sequences that PsyQ's `inline_c.h`/`inline_o.h` C macros cannot express (spelled here using
  `INLINE_A.H` and `include/gte_word.inc` macros such as `NCLIP`, `nRTPT`/`RTPT`, `NCS`, `NCCS`, `GPF`/`GPL`,
  `MVMVA`, and `wAVSZ3`). `src/call_thunk.s` contains no GTE instructions and is identified as hand-written
  assembly by its trapping `addi sp,sp,24` stack-frame release.

### `src/call_thunk.s`

Holds one unreferenced 11-instruction routine, `CallWithPreservedReturn(value, fn, arg)`, which saves `$a0`
in `$s0`, calls `fn(arg)` via `jalr ra,a1`, restores `$s0` into `$v0`, and frees its 24-byte stack frame in
the `jr ra` delay slot with trapping `addi sp,sp,24`. Because `CC1PSX` always uses `addiu` for stack-pointer
adjustments, this thunk is verified hand-written assembly. It links between compiled C units `src/foliage.c`
and `src/gte_ir.c`.

### `src/render.s`

The game's main 3D renderer and GTE math core (68 routines in `SCUS`/`SCES`, 74 in `SLPM`, plus 1,004 bytes
of `.rdata` holding `gSceneNodeRenderDispatch`, `gMeshBatchDispatch`, `gTilePrimRenderDispatch`,
`gClothPrimRenderDispatch`, `gRecipSqrtLutQ12`, and `gSqrtLutQ9`):

- **Display-list engine:** `RenderSceneDisplayList` enters once, sets up `$s0..$s7`, and jumps through
  `gSceneNodeRenderDispatch` and `gMeshBatchDispatch` into internal handlers that branch directly back to
  `.walk_node_mesh`, `.mesh_batch_done`, or `.scene_node_done` under the same stack frame.
- **Vertex projection and subdivision:** `TransformVertices8ByteRtpt` and `TransformVertices6ByteRtpt`
  software-pipeline three-vertex `nRTPT`/`RTPT` batches into scratchpad screen-XY and Z buffers while
  storing the previous triple's depths; `SubdividePolyFt3Recursive` and `SubdividePolyFt4Recursive` manage
  explicit recursion frames inside the scratchpad (`0x1F800000`).
- **Primitive drawers:** flat, Gouraud, textured, double-lit, unlit, prelit skinned-mesh, cloth softbody,
  stage tile (with LOD/area mipmap selection), and shadow polygon emitters (`POLY_F3`..`POLY_GT4`) sharing
  the scratchpad layout defined in `include/render_scratch.inc`.
- **Vector and matrix math:** `BuildRotationMatrixFast`, `InterpolateOrthonormalMatrix`,
  `NormalizeGteIrVector`, `ComputeVectorLength3D`, `ComputeVectorLengthSq3D`, `LerpSvector`,
  `LerpMatrix3x3`, `MulMatrix3x3Fast`, `TransformSvectorByMatrix`, and the seven frameless GTE leaves at the
  tail (`SetGteRotAndTransMatrix` through `TriggerDebugTrap`, loading directly into `$t0..$t7` and writing
  `ctc2 zero,...` without the `$12` temporary move emitted by `inline_o.h`).
- **Japanese-only routines (`#ifdef VERSION_JP`):** `SLPM` retains six additional hand-written routines
  removed before the Western builds: `GetPackedSinCos`, `GetPackedSin`, `GetPackedCos`,
  `BuildRotationMatrixPackedLut`, `BuildRotationMatrixSumAngles`, and the unreached `ProbeGteMvmva`
  hardware probe.

### `src/pov_tex.s`

Links between compiled C units and holds two routines, `DrawOverlayPolyFt3` and `DrawOverlayPolyFt4`,
dispatched from `gPovPrimRenderDispatch` for the first-person POV overlay mannequin. Both follow `render.s`'s
internal register convention (`$a0` face count, `$s0` `MFT3`/`MFT4` face stream), apply `OVERLAY_DEPTH_BIAS`
(`5500`), light with `NCS`, and link primitives directly into `gOverlayOt`. They contain 13 trapping
`add`/`addi` instructions and 25 GTE operations.

### `src/cuttable_fade.s`

Links between `src/sightline.c` and `src/options_ui.c` and holds `DrawFadingPolyFt3` and `DrawFadingPolyFt4`
(dynamic primitive types 42 and 43), used when cut props fall and fade out. They mirror `render.s`'s
packed-vertex textured drawers but load `SN_propFade(s2)` into `C2_IR0` and follow `NCS` with `GPF 1` to
scale the lit colour by the piece's fade factor. They contain 5 trapping `add`/`addi` instructions, explicit
`$at` control around `gPacketCursor`, and 29 GTE operations.

### `src/pov_flat.s`

Links between `src/font_hud.c` and `src/main_menu_ui.c` and holds `DrawOverlayPolyF3` and
`DrawOverlayPolyF4` (POV primitive types 0 and 8) for flat-shaded triangles and quads on the first-person
overlay mannequin. Both apply `OVERLAY_FLAT_DEPTH_BIAS` (`1000`), check `DEPTH_LIMIT` using explicit `$at`
under `opt at-`, light with `NCCS`, and link into `gOverlayOt`. They contain 13 trapping `add`/`addi`
instructions and 27 GTE operations.

## Shared assembly headers (`include/*.inc`)

The game's assembly units share seven assembler include files under `include/` defining GTE word encodings
and record offsets kept in sync with the C headers:

- `include/gte_word.inc` — raw GTE macro encodings (`wAVSZ3`, `wGPF`, `wGPL`, `nRTPT`, `nMVMVA`)
- `include/libgpu.inc` — GPU primitive packet offsets and tags (`POLY_F3`..`POLY_GT4`, `OT_ADDR_MASK`)
- `include/libgte.inc` — `MATRIX`, `SVECTOR`, `VECTOR`, and `CVECTOR` field offsets
- `include/mesh_prims.inc` — static and dynamic mesh face record layouts (`MF3`, `MF4`, `MFT3`, `MFT4`, `DTRI`, `DQUAD`)
- `include/pov_overlay.inc` — POV overlay ordering-table length constant
- `include/render_scratch.inc` — scratchpad (`0x1F800000`) vertex, depth, and dispatch buffer layout
- `include/scene_node.inc` — `SceneNode` struct offsets read by the renderer and fading drawers

## Sony Runtime Library assembly (`src/lib/`)

The 90 assembly modules in `src/lib/` are distributed as follows:

- `src/lib/api/` (38 files): PlayStation BIOS `A0`/`B0`/`C0` kernel call stubs and `PAD` / `PATCH` helpers
- `src/lib/c2/` (9 files): BIOS-backed C runtime stubs (`puts`, `setjmp`, `strcpy`, `strlen`, `memcpy`, `memchr`, `rand`, `srand`, `printf`)
- `src/lib/card/` (9 files): memory-card BIOS call wrappers
- `src/lib/gte/` (32 files): Sony's hand-written GTE matrix, rotation, screen-projection, and interpolation routines
- `src/lib/libsn/` (1 file): `snmain.s` startup (`$gp` setup, `.bss` clear, constructor walk)
- `src/lib/press/` (1 file): `vlc.s`, the hand-written MDEC variable-length-code Huffman decoder (`DecDCTvlc`)

Two data-only modules are counted as C: `src/lib/gte/sqrtbl.c` defines the 192 halfwords of `SQRT`, and
`src/lib/libsn/sndef.c` defines the default stack and RAM sizes read by `snmain.s`.
