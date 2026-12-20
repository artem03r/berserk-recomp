# Sword of the Berserk: Guts' Rage -- Game Internals

Facts about **Sword of the Berserk: Guts' Rage** (Yuke's / ASCII / Eidos, USA, `T-36805N`, V1.000), measured from the owner's disc and recorded for clean-room configuration. No copyrighted binaries or local user paths are stored in this repository.

## Disc & Executable Identity

| Property | Value | How Measured |
|---|---|---|
| Title | `SWORD OF THE BERSERK GUTS RAGE` | `IP.BIN` header (`dcdisc info`) |
| Region | `USA` | `IP.BIN` header |
| Product Code | `T-36805N` | `IP.BIN` header |
| Disc Version | `V1.000` (`20000221`) | `IP.BIN` header |
| Boot Executable | `1ST_READ.BIN` (plain / unscrambled) | `dcdisc` / `dreamcomp/tools/dc.py setup` |
| `1ST_READ.BIN` Size | `1,681,080` bytes (`0x19A6B8`) | File length of extracted `1ST_READ.BIN` |
| `1ST_READ.BIN` SHA-1 | `39624191cecc5ca225ad68c010062284e91e33a1` | `sha1` of plain `1ST_READ.BIN` |
| `1ST_READ.BIN` SHA-256 | `5211c62a000b7d96e2c17f2a04b14511e4ce47c6cb585a2da89716786000b7ca` | `sha256` of plain `1ST_READ.BIN` |
| External Overlays | **None (monolithic)** | Full audit of `14` dirs / `942` files (`dcdisc` + header/entropy/heuristic check) |

## Memory Map & Entry Point (`1ST_READ.BIN`)

| Property | Address / Range | Notes |
|---|---|---|
| Load Address | `0x8C010000` | P1-cached SH-4 RAM base for `1ST_READ.BIN` |
| Link Address | `0x0C010000` | Virtual/physical link base |
| Binary End (RAM) | `0x8C1AA6B8` | `0x8C010000 + 0x19A6B8` |
| Entry Point | `0x8C010000` | Sets `CCR` (`0xFF00001C`) and jumps to CRT0 (`0x8C0A2CA0`) |
| CRT0 / `main` | `0x8C0A2CA0` / `0x8C03C9E4` | Fills `0x8C00C000..0x8C00F400` (`"SEGA"`), inits sections, calls `0x8C0A7B92` then `main` (`0x8C03C9E4`) |
| Primary `.text` + Pools | `0x8C010000 .. ~0x8C081E0C` | Core game loop, gameplay, rendering wrappers, input wrapper |
| App Section Table | `0x8C081E10 .. 0x8C081E34` | `D_begin=0x8C0831E0`, `D_end=0x8C0A2CA0`, `B_begin=0x8C11A940`, `B_end=0x8C12F020` |
| Game `.rodata` / `.data` | `0x8C081E38 .. ~0x8C0A2CA0` | Filename table (`0x8C082360..0x8C082DDC`), palettes, static tables |
| Middleware `.text` | `0x8C0A2CA0 .. ~0x8C103608` | CRT0, Shinobi `1.62zr`, Kamui `1.11.0.1`, Ninja `01000103`, CRI ADX/SFD/DCT |
| SDK Section Table | `0x8C103608 .. 0x8C10363C` | `R_end=0x8C112920`, `B_begin=0x8C12F020`, `B_end=0x8C1A9D80` |
| SDK `.rodata` / `.data` | `0x8C103640 .. 0x8C11A940` | Version banners (`0x8C103705..0x8C106C50`), initialized SDK data |
| Application `.bss` | `0x8C11A940 .. 0x8C12F020` | Zero-filled in binary & cleared by CRT0; core ptrs at `0x8C11E760..0x8C11EB20` |
| SDK `.bss` | `0x8C12F020 .. 0x8C1A9D80` | `pd` array (`0x8C13E5A4`), `_nj_screen_` (`0x8C13F190`), active cam ptr (`0x8C1A8EA0`) |
| Trailing Pointer Table | `0x8C1A9D80 .. 0x8C1AA6B8` | Function pointers (`0x8C07AE4C..0x8C07DF38`) |

## Overlay Verdict

**Monolithic (`1ST_READ.BIN` only).** Zero external SH-4 overlays exist anywhere across all `14` directories / `942` files:
- `MANATEE.DRV` (`36,480` B) is the **ARM7** AICA sound driver (`SDRV`, `1999.09.20:DigitalMedia`).
- `ALL.MLT` (`SMLT`), `/OSB/*.{MPB,MSB,OSB}` (`SMPB`/`SMSB`/`SOSB`), and `*.AFS` (`AFS\0`) are audio archives/banks.
- `ASCII.SFD`, `EIDOS.SFD`, `YUKES.SFD`, `BERSERK2.SFD` are MPEG-PS / CRI Sofdec streams (`0x000001BA`).
- All `.PAC` (`408`), `.BIN` (`91` non-boot), `.BPM`/`.BML`, `.SCN`, `.GEN`, `.OBJ`, `.NJ`, `.PVR`, `.TEX`, and `MODEL.AFS` files are pure data/asset containers (`NJCM`/`NJTL`/`GBIX`, float tables, bitmaps, or strip indices).

## Native Frame Pacing

| Symbol / Address | Value / Behavior | Notes |
|---|---|---|
| `njInitSystem` | `0x8C0AC850` | Stores wait divisor `(mode >> 17) & 7` into `0x8C13F3C8` (`0x8C0AC9BE`) |
| `wait_vsync_count` | `0x8C13F3C8` | Set to **`0`** at boot (`mode = 0x31` / `0x38` / `0x14` from `0x8C03A09C`) |
| `njWaitVSync` | `0x8C0ACFEA` | Waits on VBL clear flag `0x8C13F3BC` (with `0x00028870` tick fallback timeout) |
| Outer `main` Loop | `0x8C03CA62..0x8C03CA8A` | Single `njWaitVSync()` per tick (60 Hz loop cadence) |
| Transition Loops | `0x8C033CE2/E8`, `0x8C034174/7A`, `0x8C03BA92/96`, `0x8C06C966/6C` | **Double back-to-back `njWaitVSync()`** (30 FPS) |
| FMV / SFD Playback | `0x8C03E7C0..0x8C03EA40`, `0x8C0679D4..0x8C067BA8` | CRI `mwSfd` / `mwPly`; single `njWaitVSync` on teardown (`0x8C067B72`) |

Note: Confirm exact rendered cadence during live gameplay (30 vs 60 FPS) and QTEs in Phase 01/03 runtime logs, since `0x8C0331F8` (state `0` -> `0x8C034EF2`) conditionally invokes `0x8C034EF2` a second time when it returns `0`.

## Widescreen Projection Addresses & Do-Not-Patch List

There are **zero** `1/640`, `1/480`, `1/320`, `1/240`, `4/3`, or `16/9` float literals in `1ST_READ.BIN`. Projection aspect is controlled directly through Ninja's `_nj_screen_` struct:

| Symbol / Data | Guest RAM Address | Stock Value / Notes |
|---|---|---|
| `njSetAspect(ax, ay)` | `0x8C0B6760` | Recommended hook target; writes `fr4 -> 0x8C13F1C4`, `fr5 -> 0x8C13F1C8` |
| `_nj_screen_.ax` (Horiz.) | `0x8C13F1C4` | Set to `1.0f` (`0x8C03CE86` via `fldi1`) or `2.0f` (320×240 mode `0x8C03A10C`). Scale by `(4/3) / aspect` (`0.75f` for 16:9) for Hor+. |
| `_nj_screen_.ay` (Vert.) | `0x8C13F1C8` | Separate float! Set to `0.9f` (`0x8C03CF54` / `0x8C03A1FC`) or `1.0f` (`0x8C03A0FC`). Leave unchanged for Hor+. |
| `_nj_screen_.dist` | `0x8C13F190` | Written by `njSetPerspective` (`0x8C0B6778`, called at `0x8C01E70C` with `ang = 60`). |
| `njSetAspect` Call Site #1 | `0x8C03A0CE` (`0x8C03A09C`) | Display mode init (`(1,1)`, `(2,1)`, `(1,0.9)`) |
| `njSetAspect` Call Site #2 | `0x8C03CE80` (`0x8C03CE5C`) | Render init (`(1.0f, 0.9f)`). Never called per frame; `_nj_screen_.ax/.ay/.dist` have `0` direct game-code refs (SDK-only: `39`/`39`/`41`). |

### Do-Not-Patch Float Constants

| Address / Range | Value | Why Not to Patch |
|---|---|---|
| `0x8C014D1C` (`0x8C014D20` / `0x8C014D18`) | `320.0f` (`240.0f` / `560.0f`) | 3D bounding-sphere frustum cull (`0x8C014C76..0x8C014CA8`). Not projection aspect; optional separate Hor+ cull expansion: `*(float*)0x8C014D1C = 320.0f * (aspect / (4.0f/3.0f))` (`426.67f` at 16:9). Leave `240.0f` and `560.0f` unchanged. |
| `0x8C06559C` | `320.0f` | 3D billboard/particle projection center (`x*560/z + 320.0f` at `0x8C06539E`). Widening shifts billboards right. |
| `0x8C02572C`, `0x8C03771A`, `0x8C0380E0`, `0x8C038BAA` | `560.0f` | Billboard perspective scale & literal 3D point array coordinates (`0x8C01E80C`). |
| `0x8C0AC5F0..0x8C0AC604` | `640/320/240/480` | `njInitSystem` internal resolution setup. |
| `0x8C0AC95C..0x8C0AC974` | `640/320/240/480` | `njInitSystem` internal resolution setup (twin). |
| `0x8C036EF4/F8`, `0x8C0370B8/BC`, `0x8C03EF24/28`, `0x8C074EC8/CC`, `0x8C07598C/90`, `0x8C07D478/7C`, `0x8C0BFE40/44` | `640/480/320/240` | UI, layout, scissor, and sprite coordinates. |
| `0x8C01ABA0`, `0x8C05B9B8`, `0x8C05BC9C`, `0x8C05D49C`, `0x8C06CD9C`, `0x8C074D44`, `0x8C075808`, `0x8C078D98`, `0x8C07CC28` | `0.75f` (`0x3F400000`) | Unrelated gameplay/shading scalars. |

## Input, Camera & State Guards

### Input Structs & Hook Candidates

| Symbol / Struct | Address | Notes |
|---|---|---|
| `pdGetPeripheral(port)` | `0x8C0AA010` | Returns `0x8C13E5A4 + port * 0x34` (`PDS_PERIPHERAL`, 52 B) |
| Peripheral Array Base | `0x8C13E5A4` | `+0x04 support`, `+0x08 on`, `+0x0C off`, `+0x10 press`, `+0x14 release`, `+0x18 r`, `+0x1A l`, `+0x1C x1`, `+0x1E y1` |
| Game Maple Wrapper | `0x8C04CF8A` | Called per frame at `0x8C03CF14` (`r4 = *0x8C11E898`). Stores `per[]` at `input_mgr + 0xB4`, dummy pad at `+0x80`. |
| Built-in Analog->D-Pad Flag | `*(u32*)(*0x8C11E898 + 0xD4)` | Init to **`1`** (`0x8C04CF18`, `0x8C03CDCA`). Threshold `±64` on `x1/y1` -> ORs `0x10/0x20/0x40/0x80` into `on`/`press`. |
| Rumble Helper | `0x8C04D24C` | Calls `pdVibMxStart` (`0x8C0AC22A`). |
| Soft-Reset Check | `0x8C03B910` / `0x8C03D274` | `START (0x08) + A (0x04) + B (0x02) + X (0x400) + Y (0x200)` |
| Analog/Trigger Readers | `0x8C020AB4`, `0x8C02B500..0x8C02F6DA`, `0x8C05E53E`, `0x8C074B98`, `0x8C07569A` | Triggers read as virtual digital bits `0x10000` (R) / `0x20000` (L) (also analog at `0x8C020AF6`/`0x8C020B26`). |
| Default 6-Slot Button Table | `0x8C11E9D8..0x8C11E9EC` (`player+0x114..+0x128`) | Init `0x8C03C014..3C`, copied `0x8C02C746..6C`, saved to VMU `+0x774`: `[0]=0x0400 (X)`, `[1]=0x0004 (A)`, `[2]=0x0200 (Y, hold toggle/guard stance)`, `[3]=0x0002 (B)`, `[4]=0x20000 (L)`, `[5]=0x10000 (R)`. Exact English labels deferred to Stage 2B live test. |

### Camera Struct & Update Hooks (`cam_mgr = *(u32*)0x8C11E89C`, `0x180BC` B)

| Symbol / Offset | Address / Offset | Notes |
|---|---|---|
| `cam_mgr` Init | `0x8C01E6B8` | Allocates `0x000180BC` B; calls `njSetPerspective(60)` (`0x8C01E70C`) |
| `njSetCamera` / `NJS_CAMERA` | `0x8C0B67A0` / `*(0x8C1A8EA0)` | Binds `app_ctx + 0x04`: `+0x40..48` pos, `+0x4C..54` vec, `+0x58` roll |
| Collision / Look-at Ptr | `+0x10` / `+0x18` | Stage collision mesh ptr / active `vec3*` look-at |
| Shake Fields | `+0x2E..+0x3C` | `+0x2E` phase deg, `+0x30` amp, `+0x34` frames, `+0x36` step, `+0x3C` Y offset |
| Mode / Timer / Node | `+0x18048` / `+0x1804C` / `+0x18054` / `+0x1805C` | Mode flags (`112` refs), transition timer, sub-mode, collision/node idx |
| `cam_pos` (XYZ) | `+0x18060..+0x18068` | **Persistent across frames** (smoothed in `0x8C01E9A0`: XZ deadzone `10.0` `/4`, Y deadzone `25.0` `/8`) |
| Target Offset / Clamp | `+0x1806C..+0x18074` / `+0x18078..+0x18098` | Target offset added to player pos; dynamic clamp (`+0x78..80`, min `+0x84..8C`, max `+0x90..98`) |
| Cutscene / Fixed Override | `+0x1809C..+0x180A4` | When non-zero, `0x8C01F464` skips follow/collision and uses `target + override` |
| `cam_yaw` / `cam_pitch` | `+0x180A8` / `+0x180AC` | `s32` Ninja angles (`0x10000` = 360°); `cam_yaw = atan2(lookat.x - eye.x, lookat.z - eye.z) * 65536 / 6.28318357f` (verified `0` BAMS error in Stage 1 live logs; synced in `nj_cam_lookat` with snapshot/restore) |
| `target_pos` (XYZ) | `+0x180B0..+0x180B8` | **Persistent across frames**; snapshot + restore required for orbit/pitch/zoom hooks |
| Primary Update (`#1`) | `0x8C01F464` | Called at `0x8C0347DE` (`*0x8C11E75C != 0`); runs `0x8C01E9A0` + `0x8C01F072` + `0x8C0B4314` |
| Alternate Update (`#2`) | `0x8C020770` | Called at `0x8C034762` (`*0x8C11E75C == 0`) |
| Yaw-Smooth Mode | `0x8C01ED20` | Calls `0x8C01E9A0`, lerps `cam_yaw` by `(delta >> 2)` |
| Post-Update Commit (`#3`) | `0x8C020F68` | Unconditional at `0x8C0347E4` (`app_ctx+0xCD0 == 0`): shake Y + bounds clamp |
| Run Thresholds (`98.0f → 55.0f`) | `0x8C02E398`, `0x8C02E818`, `0x8C02F898` | All three `.text` `0x42C40000` (`98.0f`) stick-magnitude run thresholds guarded-patched to `0x425C0000` (`55.0f`) |
| Movement Turn / Skid Hooks | `0x8C04CF8A` (`input_poll@exit`), `0x8C02E64C` (`player_move_tick@entry`) | D-Pad (`0x10/20/40/80`) → `s16 x1/y1` (`±127`/`±90`) when stick centered; anti-skid `45°..135°` turn assist preserves `player+316` (`run_timer`) and respects `Y` lock-on (`player+0x11C`) |
| View Matrix Rebuild | `0x8C0AF668` | Applies `(-1, -1, 1)` flip and multiplies `*(0x8C1A8EA0)` via `0x8C0B0024` -> `0x8C1A8EC0` |

Note: Verify `*0x8C11E75C` during Stage 1 combat and whether `0x8C020FDE..46` clamp affects wide zoom in Stage 2B.

### State Guards

| Guard | Address / Expression | Meaning |
|---|---|---|
| `app_ctx` | `*(u32*)0x8C11E8A0` | Root application context (`0x0D38` B) |
| Master Mode | `*(s16*)(app_ctx + 0xCF4)` | `0`=gameplay (`0x8C034EF2`), `1`=`0x8C03372C`, `2`=`0x8C03DFD8`, `3`/`4`=transitions (double vsync), `5`=`0x8C037BCE` (menu/pause candidate), `6`=`0x8C03481C`->`0x8C038424`, `7`=`0x8C038424` |
| Sub-state ID | `*(u32*)(app_ctx + 0xCDC)` | `1..40` jump table at `0x8C0330D0` |
| Gameplay Live Gate | `*(u32*)(app_ctx + 0xCC4) == 2 && *(u32*)(app_ctx + 0xCE8) == 0 && *(u32*)0x8C11E774 == 0` | Checked at entry to `0x8C034F9E..0x8C034FCE` |
| Pause / Exit Flag | `*(u32*)0x8C11EA90` | Non-zero skips gameplay tick (`0x8C034EFE`, `0x8C034FF4`) |
| Input Lock / Override | `*(u32*)0x8C11E778`, `*(u32*)0x8C12EFF4` | Non-zero swaps pad ptr to blank `input_mgr + 0x80` (`0x8C02E426`) |
| SFD / FMV Refs | `0x8C03E7E4`, `0x8C03E8A0`, `0x8C03E8F2`, `0x8C03E9CE` | `EIDOS.SFD`, `ASCII.SFD`, `YUKES.SFD`, `BERSERK2.SFD` (`0x8C0679D4..0x8C067BA8`) |

See [docs/findings/phase-00.md](findings/phase-00.md) for the full disc audit, SDK banner list, and Phase 00 disassembly notes, and [docs/findings/phase-04-camera.md](findings/phase-04-camera.md) for the full camera, button table, and widescreen frustum-cull RE.
