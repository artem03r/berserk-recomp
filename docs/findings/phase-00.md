# Phase 0: Disc Survey & Binary Inspection (`Sword of the Berserk: Guts' Rage`, USA)

Clean-room survey conducted against the owner's disc image using `dreamcomp`'s `dcdisc` tooling and static SH-4 disassembly of `1ST_READ.BIN`. No disc bytes, local user paths, or copyrighted assets are stored in this repository.

## Disc Metadata (`dcdisc info`)

| Field | Value |
|---|---|
| Title | `SWORD OF THE BERSERK GUTS RAGE` |
| Product Number | `T-36805N` |
| Version / Date | `V1.000` (`20000221`) |
| Company | `SEGA-LC-T-368` (Yuke's / ASCII / Eidos) |
| Region | `USA` |
| Device / CRC | `7BB0 GD-ROM1/1` (`CRC ok`) |
| Boot Executable | `1ST_READ.BIN` (`1,681,080` bytes / `0x19A6B8`, plain / unscrambled) |
| `1ST_READ.BIN` SHA-1 | `39624191cecc5ca225ad68c010062284e91e33a1` |
| `1ST_READ.BIN` SHA-256 | `5211c62a000b7d96e2c17f2a04b14511e4ce47c6cb585a2da89716786000b7ca` |
| Windows CE | `no` (Katana / Shinobi SDK) |
| Peripherals (`IP.BIN`) | `0x0799A10` (VGA box, Puru Puru pack, Memory card / VMU, Start, A, B, D-pad, X button, Y button, Analog R/L triggers, Analog X/Y stick) |
| Disc Tracks | 3 tracks (`1`: data LBA 0, 776 sectors; `2`: audio LBA 926, 526 sectors; `3`: data LBA 45000, 504,150 sectors) |
| Volume / Inventory | Volume `SWORD_OF_BERSERK`: `14` directories, `942` files, `705,794,272` total bytes |

## Full Filesystem & Overlay Audit (Monolithic Verdict)

All `14` directories (`/` plus `13` subdirectories) and all `942` files were audited for extension, size, entropy, magic bytes, container headers, and SH-4 instruction heuristics (`rts`, `rts+nop`, stack prologues, PC-relative literal pool ratios).

### Directory Breakdown

| Directory | Files | Total Bytes | Min..Max Size | Extensions |
|---|---:|---:|---|---|
| `/` | `24` | `568,282,332` | `588 .. 132,884,480` | `.AFS:7`, `.BIN:6`, `.DRV:1`, `.MLT:1`, `.PAC:2`, `.PVR:1`, `.SCN:1`, `.SFD:4`, `.TEX:1` |
| `/BGVIEW` | `2` | `82,944` | `41,472 .. 41,472` | `.BIN:2` |
| `/CAME` | `62` | `300,800` | `48 .. 23,188` | `.BIN:62` |
| `/EFFECT/EF00` | `41` | `743,488` | `3,456 .. 23,936` | `.PVR:41` |
| `/EFFOBJ` | `31` | `10,852` | `52 .. 1,972` | `.OBJ:31` |
| `/EVENTOBJ` | `5` | `3,296` | `328 .. 1,328` | `.BML:5` |
| `/GENE` | `57` | `12,160` | `128 .. 384` | `.GEN:57` |
| `/MODEL` | `243` | `20,310,628` | `468 .. 1,027,628` | `.NJ:3`, `.PAC:240` |
| `/MOTION` | `175` | `13,785,524` | `84 .. 735,776` | `.BML:85`, `.BML_OLD:1`, `.BPM:89` |
| `/OBJ` | `105` | `3,703,612` | `3,720 .. 236,920` | `.PAC:105` |
| `/OBJECT` | `22` | `4,008` | `20 .. 1,620` | `.BIN:22` |
| `/OSB` | `24` | `3,141,056` | `512 .. 401,568` | `.MPB:8`, `.MSB:8`, `.OSB:8` |
| `/PAC` | `61` | `68,008,944` | `128 .. 2,143,768` | `.PAC:61` |
| `/TEXTURE` | `90` | `27,404,628` | `716 .. 2,182,388` | `.PVR:16`, `.TEX:74` |

### Extension Totals

`.AFS: 7` (`504,272,896` B), `.BIN: 92` (`2,135,252` B), `.BML: 90` (`2,484,700` B), `.BML_OLD: 1` (`6,792` B), `.BPM: 89` (`11,297,328` B), `.DRV: 1` (`36,480` B), `.GEN: 57` (`12,160` B), `.MLT: 1` (`1,195,008` B), `.MPB: 8` (`1,745,312` B), `.MSB: 8` (`8,128` B), `.NJ: 3` (`19,056` B), `.OBJ: 31` (`10,852` B), `.OSB: 8` (`1,387,616` B), `.PAC: 408` (`93,210,960` B), `.PVR: 58` (`2,969,532` B), `.SCN: 1` (`16,388` B), `.SFD: 4` (`59,021,312` B), `.TEX: 75` (`25,964,500` B).

### Classification of All Non-Executable Candidates

- **Audio Driver & Sound Banks**:
  - `/MANATEE.DRV` (`36,480` B, entropy `5.91`): AICA **ARM7** sound driver (`SDRV` header `0x56524453`, ARM7 branch vector table `0xEA00003E..` at `+0x20`, banner `SEGA ENTERPRISES        1999.09.20:DigitalMedia` at `+0x58`). Not SH-4 code.
  - `/ALL.MLT` (`1,195,008` B, entropy `7.35`): Sega Multi-unit sound table (`SMLT` magic `0x544C4D53`).
  - `/OSB/*.MPB`, `*.MSB`, `*.OSB` (`8` triplets, `3.14` MB): Sega sound data containers (`SMPB`, `SMSB`, `SOSB` headers).
  - `/MA_1A.AFS`, `/MA_2A.AFS`, `/MA_3A.AFS`, `/NEWBGM.AFS`, `/NEWBGM2.AFS`, `/EXTRA.AFS`: CRI `AFS\0` ADX voice/BGM/extra audio archives (`0.32..2.15` entropy).
- **FMV Streams**:
  - `/ASCII.SFD` (`3,215,360` B), `/EIDOS.SFD` (`14,977,024` B), `/YUKES.SFD` (`4,589,568` B), `/BERSERK2.SFD` (`36,239,360` B): All MPEG-PS / CRI Sofdec (`0x000001BA`) video streams.
- **Root Small `.BIN` / `.SCN` / `.PAC` Files**:
  - `/EXTRA.BIN` (`1,500` B): Offset table (`8` entries, `rts=2`, `pro=0`).
  - `/HAICHI.BIN` (`1,540` B): Placement coordinate table (`0x40` = 64 count + IEEE-754 floats, `rts=0`, `pro=0`).
  - `/LCDIMG.BIN` (`61,944` B): VMU 1bpp LCD icon/animation pack (`0x31` = 49 offset entries, `rts=0`, `pro=0`).
  - `/MAPATTR.BIN` (`848` B): Map attribute lookup table (`rts=4`, `pro=0`).
  - `/OBJLIST.BIN` (`588` B): Object index table (`0x40` count, `rts=2`, `pro=0`).
  - `/GAME.SCN` (`16,388` B): Scene/lighting table (`0x80` count + RGBA/float records `0xFFDCDCDC`, `-1.0f`, `rts=11`, `pro=0`).
  - `/MAP.PAC` (`16,644` B): Offset table of `64` ASCII stage labels (`GAKE`, `TOWN A`, `LOBBY A`, `AJITO 1F`, etc.).
  - `/STATIC.PAC` (`1,190,188` B): 3-entry pack (`[0]` sub-pack, `[1]` sub-pack, `[2]` `PEND` terminator) containing `20` `NJCM` Ninja model chunks. Heuristic `rts=1136` / `rts_nop=2` are 16-bit triangle-strip indices (`0x000B 0x0009` flanked by `0x000E 0x0013` / `0x4F6D`).
- **Subdirectory Data Files**:
  - `/BGVIEW/BG_00.BIN`, `BG_20.BIN` (`41,472` B each, entropy `0.07`): Sparse visibility bitmaps (`20/2592` non-zero 16-byte rows starting at `0x1560`).
  - `/CAME/*.BIN` (`62` files): Camera path tables (`[count, type, float x/y/z...]`, `pro=0` across all `62` files).
  - `/OBJECT/*.BIN` (`22` files): Object coordinate lists (`[count, float x/y/z...]`, `pro=0` across all `22` files).
  - `/MODEL/*.PAC`, `/OBJ/*.PAC`, `/PAC/*.PAC` (`406` files): Nested offset-table asset packs containing `NJCM` Ninja models, vertex/strip buffers, and motion/texture blocks. Sample inspection of high-heuristic hits (`/PAC/BG_16G.PAC`, `/PAC/BG_45G.PAC`, `/MODEL/BG_45.PAC`, `/MODEL/MACHI_H.PAC`, `/OBJ/OBJ_104.PAC`) confirmed `NJCM` headers and strip-index false positives (`0x000B 0x0009` inside mesh index arrays).
  - `/MOTION/*.BPM`, `*.BML`, `*.BML_OLD` (`175` files): Offset-table animation containers (`0x0000001C` / `0x00000018` headers, `NJCM` tags where mesh data is bundled; `0` `rts+nop` pairs in `/MOTION/301.BPM`).
  - `/MODEL.AFS` (`6,367,232` B): Leading 256 zero-filled padding sectors followed at sector `256` by a standard offset-table pack (`0d000000 38000000 ...`).
  - `/GENE/*.GEN`, `/EFFOBJ/*.OBJ`, `/EVENTOBJ/*.BML`, `/EFFECT/EF00/*.PVR`, `/TEXTURE/*.PVR|*.TEX`, `/0GDTEX.PVR`, `/EFFECT2.TEX`: Pure float/coord/texture/model data.

> [!IMPORTANT]
> **Overlay Verdict: MONOLITHIC (`1ST_READ.BIN` only).** Zero external SH-4 code overlays exist anywhere on the disc, and `1ST_READ.BIN` contains no overlay loader references. Recompilation covers 100% of executable game code in `1ST_READ.BIN`.

## Memory Map & `1ST_READ.BIN` Layout

- **Katana Load / Link Layout**: `load_address = 0x8C010000`, `link_address = 0x0C010000`, `entry = 0x8C010000` (plain / unscrambled binary; RAM end `0x8C1AA6B8`).
- **Entry & CRT0**: `0x8C010000` sets `CCR` (`0xFF00001C`, `(val & 0x89AF) | 0x0800`) and jumps to CRT0 at **`0x8C0A2CA0`**. CRT0 fills `0x8C00C000..0x8C00F400` with `"SEGA"` (`0x41474553`), runs section init/zero via `0x8C0A2CD8` using the linker tables at `0x8C081E10..0x8C081E34` and `0x8C103608..0x8C10363C`, calls `0x8C0A7B92`, calls **`main` at `0x8C03C9E4`**, and then calls `0x8C0A7BEA`.
- **Verified Section Boundaries (`1ST_READ.BIN`)**:
  - `0x8C010000 .. ~0x8C081E0C` (file `0x000000 .. 0x071E0C`): Primary game `.text` + inline literal pools (~455 KB).
  - `0x8C081E10 .. 0x8C081E34`: Application linker section table (`D_begin=0x8C0831E0`, `D_end=0x8C0A2CA0`, `B_begin=0x8C11A940`, `B_end=0x8C12F020`).
  - `0x8C081E38 .. ~0x8C0A2CA0` (file `0x071E38 .. 0x092CA0`): Game `.rodata` + initialized `.data` (~131 KB; filename strings at `0x8C082360..0x8C082DDC`, color palette at `0x8C0831E0`).
  - `0x8C0A2CA0 .. ~0x8C103608` (file `0x092CA0 .. 0x0F3608`): CRT0 + middleware `.text` (Shinobi 1.62zr, Kamui 1.11.0.1, Ninja `01000103`, CRI ADXF/ADXT/SFD/DCT, ~386 KB).
  - `0x8C103608 .. 0x8C10363C`: SDK linker section table (`R_end=0x8C112920`, `B_begin=0x8C12F020`, `B_end=0x8C1A9D80`).
  - `0x8C103640 .. 0x8C11A940`: SDK `.rodata` banners (`0x8C103705..0x8C106C50`), initialized middleware data (`0x8C107800..0x8C114400`, small block `0x8C116700..0x8C116A00`).
  - `0x8C11A940 .. 0x8C12F020`: Application `.bss` (~81.7 KB, zero-filled in file and cleared by CRT0; holds core globals `0x8C11E760..0x8C11EB20`).
  - `0x8C12F020 .. 0x8C1A9D80`: SDK / middleware `.bss` (~491 KB, zero-filled in file and cleared by CRT0; holds `pd` peripheral table at `0x8C13E5A4`, `_nj_screen_` at `0x8C13F190`, active camera ptr at `0x8C1A8EA0`).
  - `0x8C1A9D80 .. 0x8C1AA6B8`: Trailing pointer table (`0x8C07AE4C..0x8C07DF38`).
- **Heap / Dynamic Allocations**: `syMalloc` (`0x8C0AA2B0`) / `syFree` (`0x8C0AA37E`) manage dynamic app structures allocated during `0x8C03CDC2..0x8C03CE20` (e.g., `app_ctx` size `0x0D38` bytes at `*0x8C11E8A0`, stage/sub-object `0x17A8` bytes at `*0x8C11E8AC`, gameplay struct `0x180BC` bytes at `*0x8C11E89C`).

## SDK & Middleware Banners (`1ST_READ.BIN`)

- **Shinobi**: `Shinobi Library for Dreamcast Version 1.62zr` (`0x8C10427C`), `Shinobi Ver 1.62zr Build:Aug 30 1999 18:02:27` (`0x8C1042FB`)
- **Kamui / Ninja**: `KAMUI Ver 1.11.0.1 Build:Jul 26 1999 19:23:44` (`0x8C106425`), `Ninja Ver 01000103 Build:Aug 20 1999 18:17:54` (`0x8C104B99`)
- **System / Peripheral SDK**: `syStart Ver 1.13 Build:Jun 01 1999`, `gdFs Ver 1.08`, `pd Ver 1.50zr`, `pdLcd Ver 1.04zr`, `pdVib Ver 1.02zr`, `bu Ver 1.47zr`, `syMalloc Ver 1.50`, `syRtc Ver 1.02`, `syHw Ver 1.07zr`, `syTmr Ver 1.04`, `syCbl Ver 1.10`, `syCfg Ver 1.15`, `syBt Ver 1.06`, `syBtCfg Ver 1.03`, `syCache Ver 1.52`, `syChain Ver 1.50`, `syInt Ver 1.50rz`, `sySq Ver 1.50`, `syMmu Ver 1.50`, `syG2 Ver 1.01.10`, `syFbr Ver 1.13`, `kd Ver 1.48zr`, `sd Ver 2.00.03zr`, `ov Ver.1.00`, `fmMng Ver 1.04`
- **CRI Middleware**: `ADXT Ver.5.58 Build:Jun 10 1999`, `ADXF Ver.5.53 Build:Jun 07 1999`, `SFA Ver.5.58`, `SJ Ver.5.50`, `mwPly Ver.1.30`, `mwSfd Ver.1.30`, `mwMng Ver.1.30`, `mwRna Ver.1.23`, `mwRnv Ver.1.30`, `CRI SFD Ver.1.14 Build:Jun 02 1999` (`MPS`/`MPV 1.14`), `CRI DCT Ver.1.17 Build:Jun 07 1999`
- **Sound Driver (`/MANATEE.DRV`)**: `SDRV`, `SEGA ENTERPRISES 1999.09.20:DigitalMedia` (ARM7 AICA driver)

## Native Frame Pacing RE

- **`njInitSystem` (`0x8C0AC850`) & EOR Wait Divisor**:
  - Reads `wait_vsync_count = (mode >> 17) & 7` at `0x8C0AC9BC..0x8C0AC9C8` (and twin at `0x8C0AC6EE..0x8C0AC6FA`) and stores it in **`0x8C13F3C8`**.
  - Startup display setup `0x8C03CAA8` checks `syCblCheck` (`0x8C0AB29C`), sets `*0x8C11E8B0 = 0x31` (49) or `0x38` (56), and passes `mode = 49 / 56` (or `20` in mode `1`) to `initGfx` (`0x8C03A09C`) -> **`(mode >> 17) & 7 == 0`**. Thus hardware Ninja wait-vsync count is `0` (single-vblank capable).
- **`njWaitVSync` (`0x8C0ACFEA`)**:
  - Checks vblank flag `0x8C13F3C4` (set by VBL callback `0x8C0AC396`, cleared with `0x8C13F3BC` = 0).
  - Spins until `*(u32*)0x8C13F3BC == 0` or hardware timer delta (`0x8C0AAD46`/`0x8C0AAD50`/`0x8C0AAD8A`) exceeds `0x00028870` (`166,000` ticks, ~16.6 ms fallback timeout).
- **Double `njWaitVSync()` Call Sites (30 FPS Pacing)**:
  - All `11` code references to `njWaitVSync` (`0x8C0ACFEA`) in `1ST_READ.BIN`:
    - `0x8C033CE2` + `0x8C033CE8` (back-to-back double call in state-3 handler `0x8C033B60`, after `0x8C061FCC`)
    - `0x8C034174` + `0x8C03417A` (back-to-back double call in state-4 handler `0x8C033FF4`, after `0x8C061FCC`)
    - `0x8C06C966` + `0x8C06C96C` (back-to-back double call in `0x8C06C604`)
    - `0x8C03BA36` (register-cached in `0x8C03B9C2`, called back-to-back at `0x8C03BA92` and `0x8C03BA96`!)
    - `0x8C03CA1E` (register-cached in `main` `0x8C03C9E4`; called once per iteration at `0x8C03CA74` / `0x8C03CA80` — 60 Hz outer loop poll!)
    - `0x8C03D170` (error / disc-tray wait loop), `0x8C055664` (`can't create ADXT` retry loop), `0x8C067B72` (single call during SFD teardown/stop inside `0x8C067B4A`).
- **Implication**: Main outer loop (`0x8C03CA62..0x8C03CA8A`) paces **1 `njWaitVSync` per loop tick** (up to **60 Hz** in menus / active 3D gameplay state `0` `0x8C034EF2` — confirm exact rendered FPS in Phase 01 runtime telemetry, since state `0` also checks `*(app_ctx + 0xCF4) == 0` and can invoke `0x8C034EF2` a second time on return `0`), while screen/stage transition handlers (`0x8C033B60`, `0x8C033FF4`, `0x8C03B9C2`, `0x8C06C604`) explicitly execute **back-to-back double `njWaitVSync()`** (30 Hz). SFD FMVs (`ASCII.SFD`, `EIDOS.SFD`, `YUKES.SFD`, `BERSERK2.SFD`) are driven via CRI `mwSfd` / `mwPly` inside `0x8C03E7C0..0x8C03EA40` + `0x8C0679D4..0x8C067BA8`.

## Widescreen Projection Constants & Aspect Architecture

Unlike Capcom's `1/640` literal scaling in *Spawn*, *Sword of the Berserk* contains **zero** `1/640` (`0x3ACCCCCD`), `1/480` (`0x3B088889`), `1/320` (`0x3B4CCCCD`), `1/240` (`0x3B888889`), `4/3` (`0x3FAAAAAB`), or `16/9` (`0x3FE38E39`) float literals anywhere in `1ST_READ.BIN`.

Instead, it uses **clean Ninja SDK aspect scaling** via `_nj_screen_.ax` and `_nj_screen_.ay`:

- **`njSetAspect(float ax, float ay)` (`0x8C0B6760`)**:
  - Writes `ax` (`fr4`) -> **`0x8C13F1C4`** (`_nj_screen_.ax`, horizontal aspect scale).
  - Writes `ay` (`fr5`) -> **`0x8C13F1C8`** (`_nj_screen_.ay`, vertical aspect scale — completely separate float!).
- **`njSetPerspective(Angle ang)` (`0x8C0B6778`)**:
  - Computes `_nj_screen_.dist` (`0x8C13F190`) = `(width / 2) / tan(ang >> 1)`. Called from `0x8C01E70C` with `ang = 60` (`0x3C` -> Ninja angle).
- **Only Two Call Sites to `njSetAspect` (`0x8C0B6760`)**:
  1. `initGfx` (`0x8C03A09C`, ref `0x8C03A0CE`):
     - Case `0` (standard 640×480): calls `njSetAspect(1.0f, 1.0f)` (`0x8C03A0FC..0x8C03A132`).
     - Case `1` (320×240 low-res): calls `njSetAspect(2.0f, 1.0f)` (`0x8C03A106..0x8C03A10C`).
     - Case `2` (alternate mode): calls `njSetAspect(1.0f, 0.9f)` using **`0x8C03A1FC`** (`0x3F666666` = `0.9f`).
  2. Render Init (`0x8C03CE5C`, ref `0x8C03CE80`):
     - Calls `njSetAspect(1.0f, 0.9f)` using `fldi1 fr4` (`1.0f`) and **`0x8C03CF54`** (`0x3F666666` = `0.9f`).
- **Hor+ Widescreen Hook Strategy**:
  - Because `ax` (`0x8C13F1C4`) and `ay` (`0x8C13F1C8`) are separate RAM floats, scaling **`_nj_screen_.ax *= (4.0f / 3.0f) / target_aspect`** (`0.75f` for 16:9) inside a hook on `njSetAspect` (or updating `0x8C13F1C4` while leaving `0x8C13F1C8` untouched) gives clean Hor+ 3D projection.
  - **Important**: Note that `0x8C03CE84` uses `fldi1` (register immediate `1.0f`), NOT a literal pool float — so patching a float literal in `1ST_READ.BIN` alone will NOT work for `ax`; hook `njSetAspect` (`0x8C0B6760`) or write `0x8C13F1C4` directly on init/vblank (and guard against 2D/FMV distortion if `0x8C13F1C4` affects 2D sprite helpers referencing `_nj_screen_.ax`).
- **Do-Not-Patch Float Constants (False-Positive Traps)**:
  - `0x8C014D1C` (`320.0f`) & `0x8C014D20` (`240.0f`) with `0x8C014D18` (`560.0f`): Bounding-sphere frustum cull (`|x * 560 / z| > 320.0 + |r * 560 / z|`), NOT projection scale. Widening `320.0f` here may be useful *later* only as a separate Hor+ frustum-cull expansion patch (to stop pop-in on widescreen edges), never as the projection aspect ratio!
  - `0x8C0AC5F0..0x8C0AC604` & `0x8C0AC95C..0x8C0AC974` (`640.0f`/`320.0f`/`240.0f`/`480.0f`): `njInitSystem` internal resolution/framebuffer setup. Do not patch.
  - `0x8C036EF4/F8`, `0x8C0370B8/BC`, `0x8C03EF24/28`, `0x8C074EC8/CC`, `0x8C07598C/90`, `0x8C07D478/7C`, `0x8C0BFE40/44`: UI / layout / scissor / sprite bounds (`640.0f`/`480.0f`/`320.0f`/`240.0f`). Do not patch.
  - All `0x3F400000` (`0.75f`) hits (`0x8C01ABA0`, `0x8C05B9B8`, `0x8C05BC9C`, `0x8C05D49C`, `0x8C06CD9C`, `0x8C074D44`, `0x8C075808`, `0x8C078D98`, `0x8C07CC28`): General gameplay/shading scalars, unrelated to aspect ratio.

## Input, Camera & State Guards (Phase 04 Groundwork)

### Maple Peripheral Layer & Built-In Analog-to-D-Pad Parity
- **`pdGetPeripheral(Sint32 port)` (`0x8C0AA010`)**:
  - Returns `(PDS_PERIPHERAL *)(0x8C13E5A4 + port * 0x34)` (stride `52` bytes).
  - Verified `PDS_PERIPHERAL` layout: `+0x00 id`, `+0x04 support`, `+0x08 on`, `+0x0C off`, `+0x10 press`, `+0x14 release`, `+0x18 r (u16)`, `+0x1A l (u16)`, `+0x1C x1 (s16)`, `+0x1E y1 (s16)`.
  - Secondary info getter: `0x8C0AA07C` (indexes `0x8C13EA84`).
- **Game Maple Wrapper (`0x8C04CF8A`)**:
  - Called every frame from `0x8C03CF10` (`0x8C03CF14`), plus `0x8C03325A` and `0x8C033282`, with `r4 = *0x8C11E898` (`input_mgr`).
  - Stores active `PDS_PERIPHERAL*` pointers at `input_mgr + 0xB4 + port*4`, connection flags at `input_mgr + 0xCC + port`, dummy/override `PDS_PERIPHERAL` (`52` B zeroed) at `input_mgr + 0x80`.
  - **Built-in Analog -> D-Pad parity (`0x8C04D0A4..0x8C04D1A2`)**: Gated by `*(u32*)(input_mgr + 0xD4) & 1`, which is **initialized to `1`** at `0x8C04CF18..0x8C04CF22` and re-set to `1` at `0x8C03CDCA`. When `support & 0x000C0000` (`AX1|AY1`), reads `x1/y1` with deadzone `> +64` / `< -64` and ORs `0x10 (UP)`, `0x20 (DOWN)`, `0x40 (LEFT)`, `0x80 (RIGHT)` directly into `per->on` (`+0x08`) and `per->press` (`+0x10`) with edge state at `input_mgr + 0x40` (L/R) and `input_mgr + 0x60` (U/D).
  - **Built-in D-Pad Auto-Repeat (`0x8C04D1AA..0x8C04D21C`)**: Holding L/R (`0xC0`) or U/D (`0x30`) for `> 20` frames re-triggers `per->press` bits.
  - **Rumble Helper**: `0x8C04D24C` wraps `pdVibMxStart` (`0x8C0AC22A`).
  - **Soft-Reset Check**: `0x8C03D274` checks `(press & 0x0008)` (`START`) + `(on & 0x0606) == 0x0606` (`A+B+X+Y` mask partial/combined); `0x8C03B910` explicitly tests `START (0x08) + A (0x04) + B (0x02) + X (0x400) + Y (0x200)`.
  - **Note on Analog Parity for Menus/QTEs**: Because `input_mgr + 0xD4` defaults to `1`, Analog -> D-Pad parity is already built into the game engine globally unless cleared at runtime by a specific QTE/event handler. Verify during Phase 04 QTE testing whether any script clears `*(u32*)(*0x8C11E898 + 0xD4)`.

### Controls & Button Architecture
- Gamepad triggers are checked via **virtual digital bits** on `per->on` / `per->press`, NOT raw `mov.w @(0x18/0x1A)` (`0` candidate raw reads in `0x8C020000..0x8C076000`):
  - `0x00010000` (`PDD_DGT_TR` / R trigger), `0x00020000` (`PDD_DGT_TL` / L trigger), e.g., confirmed at `0x8C020AF6` and `0x8C020B26`.
  - Standard face/D-pad bits: `0x0002` (B), `0x0004` (A), `0x0008` (Start), `0x0010` (Up), `0x0020` (Down), `0x0040` (Left), `0x0080` (Right), `0x0200` (Y), `0x0400` (X).
- Gameplay input readers using `input_mgr + 0xB4` and analog `x1/y1`: `0x8C020AB4` (analog deadzone `±10` + `L`/`R` `0x20000`/`0x10000`!), `0x8C02B500`, `0x8C02CAEC`, `0x8C02DFB8`, `0x8C02E404`, `0x8C02E64C`, `0x8C02EE48`, `0x8C02F6DA`, `0x8C05E53E`, `0x8C074B98`, `0x8C07569A`.
- **Input Remapping Struct**: `0x8C02E440..0x8C02E48E` reads remappable button bitmasks from player/control object offsets `+0x114`, `+0x118`, `+0x11C`. **Exact action labels** (Horizontal/Light Slash, Vertical/Heavy Slash, Dodge/Dash, Guard/Lock-on, Sub-weapon/Cannon, Camera L/R) are **not hard-labeled statically** in `1ST_READ.BIN` strings; they should be confirmed cleanly during Phase 04 live gameplay capture.
- **Input Lock / Dummy Override**: At `0x8C02E426..0x8C02E43C`, if `*0x8C11E778 != 0` or `*0x8C12EFF4 != 0`, input is swapped from `input_mgr->per[0]` (`+0xB4`) to the blank/scripted `PDS_PERIPHERAL` at `input_mgr + 0x80`.

### 3D Camera Struct & Update Hooks
- **Active Ninja Camera Pointer**: `*(NJS_CAMERA **)0x8C1A8EA0`, bound once at init by `0x8C03260E` -> `njSetCamera` (`0x8C0B67A0`) to **`app_ctx + 0x04`** (`app_ctx = *0x8C11E8A0`, allocated size `0x0D38`).
- **Verified `NJS_CAMERA` Layout (`cam = app_ctx + 0x04`)**:
  - `+0x00..+0x3F`: 4×4 matrix block (initialized to identity by `0x8C0B66F4`).
  - `+0x40` (`app_ctx + 0x44`): `px` (float)
  - `+0x44` (`app_ctx + 0x48`): `py` (float)
  - `+0x48` (`app_ctx + 0x4C`): `pz` (float)
  - `+0x4C` (`app_ctx + 0x50`): `vx` (float)
  - `+0x50` (`app_ctx + 0x54`): `vy` (float)
  - `+0x54` (`app_ctx + 0x58`): `vz` (float)
  - `+0x58` (`app_ctx + 0x5C`): `roll` (s32 Ninja angle)
- **View Matrix Rebuild**: `0x8C0AF668` (called from `0x8C03308E`, `0x8C03323A`, `0x8C033300`) copies `0x8C1128E0` into Ninja's matrix stack top (`0x8C13F1A4`), applies `(-1, -1, 1)` axis flip via `0x8C0B06F4`, and updates view from `*(0x8C1A8EA0)` via `0x8C0B0024`.
- **Camera Update / `target_pos` Status**: Exact gameplay orbit/yaw/pitch/distance/wall-clamp update routine and whether `target_pos` is rebuilt per frame or accumulated across frames **could not be conclusively isolated from static analysis alone** (no function in `1ST_READ.BIN` combined `fsca` + `fsqrt`/`fsrra` directly around `app_ctx`; camera math is likely driven by table/matrix helpers called inside `0x8C034EF2` and `/CAME/*.BIN` scripts). Treat `0x8C020AB4` (`L/R` + analog deadzone `±10`), `0x8C02B500..0x8C02F6DA`, and `0x8C1A8EA0` as Phase 04 watchpoints.

### Top-Level State Guards
- **`app_ctx = *(u32*)0x8C11E8A0`**:
  - `*(s16*)(app_ctx + 0xCF4)` — Master Game Mode (`0x8C0331D0`):
    - `0`: Main 3D gameplay (`0x8C034EF2`)
    - `1`: `0x8C03372C` (boot/title/mode init candidate)
    - `2`: `0x8C03DFD8` (opening/cutscene/FMV/menu candidate; calls `0x8C0AF668`)
    - `3`: `0x8C033B60` (transition / loading — double `njWaitVSync`)
    - `4`: `0x8C033FF4` (transition — double `njWaitVSync`, leads to mode `5`)
    - `5`: `0x8C037BCE` (menu/pause/screen candidate)
    - `6`: `0x8C03481C` -> `0x8C038424`
    - `7`: `0x8C038424`
  - `*(u32*)(app_ctx + 0xCDC)` — Sub-state / phase ID (`1..40`, jump table `0x8C0330D0`).
  - `*(u32*)(app_ctx + 0xCC4)` — Gameplay sub-phase (`== 2` required for live tick inside `0x8C034FA6`).
  - `*(u32*)(app_ctx + 0xCE8)` — Active event / transition / freeze flag (`== 0` required for live tick inside `0x8C034FB6`).
  - `*(u32*)(app_ctx + 0xCD0)` — Frame-timer gate (`0` or `2` increments `*0x8C11E80C` at `0x8C0771B4`).
  - `*(u32*)(app_ctx + 0xCCC)` — Menu selection / active index (`0x8C03A894`).
- **Global Flags**:
  - `*0x8C11EA90`: Pause / abort / mode-exit flag (checked at `0x8C034EFE`, `0x8C034FF4`, `0x8C033200`, `0x8C03E9E4`, `0x8C03CA06`).
  - `*0x8C11E774`: Secondary gameplay freeze / pause flag (checked at `0x8C034FC2`, `0x8C0361D4`).
  - `*0x8C11E778`: Input lock / cutscene override flag (swaps pad ptr to blank `input_mgr + 0x80` at `0x8C02E426`).
  - `*0x8C12EFF4`: Secondary input override / demo flag (`0x8C02E42E`).
  - `*0x8C11EA94`: Exit / reset requested flag (`0x8C03D006`, `0x8C03D25C`).
- **FMV / SFD Playback**: `0x8C03E7E4` (`EIDOS.SFD`), `0x8C03E8A0` (`ASCII.SFD`), `0x8C03E8F2` (`YUKES.SFD`), `0x8C03E9CE`/`0x8C03E9DA` (`BERSERK2.SFD`); handle managed by `0x8C0679D4..0x8C067BA8` (`*(player + 0x20)`).
- **Bonus / Extra Mode**: `EXTRA.BIN` is referenced at `0x8C07695C` (near `GAME.SCN` at `0x8C0768D4`); unlock bitfields were not traced further in Phase 00 (deferred).
