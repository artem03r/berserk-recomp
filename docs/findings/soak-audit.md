# Soak, Static Coverage & Audio/Visual Audit (`dreamcomp@b68b617`)

Clean-room automated QA audit of *Sword of the Berserk: Guts' Rage* (USA, `T-36805N` V1.000) modeled on `jgr-recomp/tools/soak_sweep.py` and `jgr-recomp/docs/findings/phase-06-soak-audit.md`, run against the updated `dreamcomp` submodule (`b68b617`: `128M` OIT pool clamped to `maxStorageBufferRange / 16`, `64` fragments/px, `ALWAYS`-depth OIT fix, `Live::retarget()` resize fix, `--settings`-adjacent `vmu_a1.bin`, `--wav`, `lt`/`rt` press tokens).

## 1. Static Function-Table Sweep (`1ST_READ.BIN` vs `berserk.functions.json`)

Scanned every 4-byte aligned pointer across `1ST_READ.BIN` (`1,681,080` B, load `0x8C010000`, link `0x0C010000`; monolithic binary, 0 external overlays) targeting even addresses in `0x8C010000..0x8C1AA6B8` with real SH-4 prologues (`sts.l pr,@-r15`, `mov.l r8..r14,@-r15`, `fmov fr12..fr15,@-r15`) not present in `build/game/gen/berserk.functions.json` (`4,492` discovered functions).

- All 5 targets previously reported in a 67-minute player session (`0x0C05648A`, `0x0C056576`, `0x0C0565A4`, `0x0C0565BA`, `0x0C056884`) are already present in `berserk.functions.json`.
- **9 genuine standalone missing SH-4 dispatch functions found** (zero false positives; 0 loose single-push hits in `0x8C010000..0x8C120000`):

| Address | Table Source | Sibling Range | Prologue |
|---|---|---|---|
| `0x0C0E8CE8` | `0x8C10A020` | `0x8C10A014..0x8C10A020` (4 entries, 2 known) | `push r14..r9` (preceded by `rts; nop`) |
| `0x0C0E956C` | `0x8C10A01C` | `0x8C10A014..0x8C10A020` (4 entries, 2 known) | `push r14, r13, r11..r8` |
| `0x0C0EF904` | `0x8C112360` | `0x8C11235C..0x8C1123A0` (18 entries, 11 known) | `push r14, r13, sts.l pr` (preceded by `rts; mov.l @r15+,r14`) |
| `0x0C0EFF80` | `0x8C112370` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |
| `0x0C0F0280` | `0x8C112374` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |
| `0x0C0F0560` | `0x8C112378` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |
| `0x0C0F0800` | `0x8C11237C` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |
| `0x0C0F1080` | `0x8C112390` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |
| `0x0C0F1300` | `0x8C112394` | `0x8C11235C..0x8C1123A0` | `push r14..r9` (preceded by `nop; nop`) |

Adding these 9 entries to `[functions] extra` in `game/berserk.toml` requires a single `gen/berserk.cpp` rebuild (~7 min) and eliminates rare late-game render-dispatch interpreter fallbacks.

## 2. Automated Headless/Windowed Soak + WAV Audio Scan (`tools/soak_sweep.py`)

8 scenarios run unthrottled on GTX 1060 / Vulkan with `--vmu <temp>`, `--wav <temp>`, and `--suggest-config` (all `exit=0`, `crash=False`, `0` traps, `0/0` refused ch2/G2 DMAs, `0` texture failures, `131,072` B formatted VMU created, `0` untranslated indirect call targets):

| Scenario | Aspect / Scale | Exit | RT | Traps | Unmapped | Refused ch2/G2 | Tex Fail | Paths | PVS Hits | Key-ons | Audio (drop/clk/stuck/clip% / RMS) | Untranslated |
|---|---|---:|---:|---:|---:|---:|---:|---|---:|---:|---|---|
| `attract_extended` | `16:9` / `2x` | 0 | `0.7x` | 0 | 16 | 0/0 | 0 | `0` | 0 | 14 | `4/3/0/0.024%` (`-15.7 dB`) | none |
| `stage1_orbit_0` | `16:9` / `2x` | 0 | `1.0x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 409 | 70 | `4/0/0/0.023%` (`-19.6 dB`) | none |
| `stage1_orbit_90` | `16:9` / `2x` | 0 | `1.0x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 409 | 78 | `4/0/0/0.021%` (`-20.1 dB`) | none |
| `stage1_orbit_270` | `16:9` / `2x` | 0 | `0.9x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 409 | 81 | `4/0/0/0.023%` (`-20.0 dB`) | none |
| `stage1_21x9_180` | `3440:1440` / `2x` | 0 | `1.0x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 409 | 96 | `4/0/0/0.016%` (`-20.1 dB`) | none |
| `stage1_edges_21x9` | `3440:1440` / `2x` | 0 | `1.0x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 409 | 83 | `4/0/0/0.033%` (`-19.0 dB`) | none |
| `scale6_oit` | `16:9` / `6x` | 0 | `1.0x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 349 | 71 | `4/0/0/0.024%` (`-20.2 dB`) | none |
| `menu_pause_vmu` | `16:9` / `2x` | 0 | `1.1x` | 0 | 16 | 0/0 | 0 | `0,2,3` | 349 | 44 | `4/0/50/0.026%` (`-21.0 dB`) | none |

- **Audio notes:**
  - Zero clicks (`0`) across all gameplay runs (`3` clicks only in `attract_extended` across FMV/logo cuts).
  - Consistent `4` silence runs `> 25 ms` across every run correspond to boot/logo/FMV loading transitions rather than random dropouts.
  - `stuck=50` on `menu_pause_vmu` only (consistent with paused audio/held buffer state; `0` stuck blocks in all active gameplay/attract runs).
  - Hard clipping is minimal (`0.016%–0.033%`).
- **`--suggest-config`:** Emitted only the previously verified float data-table false positive (`0x0C096F9C`, size `0x190`, dest `0x8C00EC3C`). **Do NOT add to `game/berserk.toml`.**
- **`unmapped=16`:** Identical known frame-25 boot log (`pc 0x0c0c39d6 pr 0x0c0a77b2`) across all scenarios.

## 3. Targeted Regression & Visual Inspection

- **Camera / culler hook ordering:** Verified in `build/game/gen/berserk.cpp` that `bg_render` (`0x0C010AB4`) runs inside all 7 stage render loops (`fn_0c034ef2`, `fn_0c03620c`, `fn_0c0368c2`, `fn_0c036ad4`, `fn_0c037bce`, `fn_0c037f44`, `fn_0c038424`) strictly **after** `cam_update_stage` / `cam_update_smooth` / `nj_cam_lookat`; `on_port_vblank()` restores stock `eye` only at the start of the next vblank. Zero premature `NJS_CAMERA` restore before stage cullers run.
- **`16:9` 360° orbit (`0°`, `+90°`, `270°`) & `21:9` (`3440:1440`, `180°`):** Visually inspected — all terrain, cliff walls, wagon, characters, blood particles, shadows, and HUD render cleanly with zero vanishing geometry, zero stretch, and zero edge-snapping. (`hud_layout=edges` intentionally matches `center` because `p.hud.allow_edges = false`.)
- **Pause overlay:** Crisp centered `PAUSE / CONTINUE / QUIT GAME` with clean dimming and no clipping.
- **`6x` (`5120×2880`) OIT stress verification (`dreamcomp@b68b617`):** Verified visually on the exact `"This game is a work of fiction."` Warning screen (`5120×2880`, 100% clean, zero black rectangle, zero checkerboard/tile cutoff even on a 6 GB GTX 1060). Note: the initial `scale6_oit` frame-1050 shot landed on an intro fade, so a dedicated `6x` capture (`2800` Warning) was run to confirm; the `6x` Title screen (`5200`) should also be sanity-checked during the final pre-release smoke test since that single screenshot index did not flush before exit.

## 4. Recommended Next Steps (Awaiting Go-Ahead)

| Item | Change Type | Files |
|---|---|---|
| Keep `dreamcomp` bump (`13a601e` → `b68b617`) | Submodule bump (no `berserk.toml` change) | `dreamcomp` |
| Add 9 missing SH-4 dispatch functions | `*.toml` rebuild (~7 min) | `game/berserk.toml` (`[functions] extra`) |
| Keep `tools/soak_sweep.py` (clean-room, excluded from release zip) | Tooling only | `tools/soak_sweep.py` |
| Optional: bump `v0.1.3` → `v0.1.4` & repackage after Issue #5 (`Gitaroo326`) reply on `MFAA`/`Transparency AA` | Release | `CMakeLists.txt`, GitHub Release |

## 5. Post-Rebuild `v0.1.4` Verification (`dreamcomp@fe9fbea`)

- **Build delta:** `4,492 -> 4,500` functions, `390,510 -> 393,033` native SH-4 instructions (`+2,523` instructions; all 9 new `[functions] extra` entries verified present in `berserk.functions.json`; all 13 hooks registered cleanly).
- **`stage1_orbit_0` (`16:9` / `2x`):** `exit=0`, `1.0x` RT, `0` traps, `unmapped=16`, `0/0` refused DMAs, `0` tex failures, `pvs=409`, `131,072` B VMU, `66` key-ons, `4/0/0/0.021%` (`-19.5 dB` RMS), `0` untranslated.
- **`stage1_21x9_180` (`3440:1440` / `2x`):** `exit=0`, `1.0x` RT, `0` traps, `unmapped=16`, `0/0` refused DMAs, `0` tex failures, `pvs=409`, `131,072` B VMU, `82` key-ons, `4/0/0/0.039%` (`-19.2 dB` RMS), `0` untranslated. Visually clean.
- **`6x` (`5120×2880`) Title screen OIT capture (frame `5200`):** `exit=0`, `0` tex failures, `unmapped=16`, visually confirmed **100% clean** (`SWORD OF THE BERSERK: GUTS' RAGE`, `PRESS START BUTTON`, copyright text — zero warp cutoff or checkerboard stippling on a 6 GB GTX 1060).
