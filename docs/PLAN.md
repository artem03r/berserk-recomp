# Sword of the Berserk: Guts' Rage -- Port Plan

## Standing Constraints

- **Clean-room repository:** No game data, disc images, extracted binaries, or generated C++ (`gen/`) in git ([dreamcomp/docs/LEGAL.md](../dreamcomp/docs/LEGAL.md)). Pre-commit audit hook installed via `dreamcomp/tools/audit.py`.
- **One verified change at a time:** Enhancements live behind settings and are enabled only after verification.
- **Display & pacing integrity:** No forced stretching or black-bar workarounds; native frame timing (30 FPS gameplay / 60 Hz FMVs) must never be altered by host display rate.

## Phases

| Phase | Entry Gate | Exit Criteria (Visible Behaviour) | Status |
|---|---|---|---|
| 00 Survey | USA disc (`T-36805N`) present | Identity, SHA-1/SHA-256, monolithic overlay verdict (`14` dirs / `942` files), memory map, native pacing, `njSetAspect`, and initial input/state guards recorded | Done |
| 01 Boot | `game/berserk.toml` builds | Boot past Sofdec FMVs to Title Menu (`NEW GAME`, `CONTINUE GAME`, `OPTION`, `PRIZE BOX`); `0` untranslated calls | Done |
| 02 Audio & VMU | Phase 01 | ARM7 Manatee (`SDRV`) AICA playback, `ADX`/`SFD` streams, and VMU format/save creation verified (`Save Successful!` at f300) | Done |
| 03 Full Play | Phase 02 | Stage 1 live 3D combat, Pause, letterboxed in-engine cutscene, and Continue verified (`0` new untranslated calls across `11,500` frames; locked `30.00` FPS gameplay; WAV `69.0%` non-zero, VMU persistence verified) | Done (live SDL speaker sink & QTE untested) |
| 04 Enhancements | Phase 03 | Guarded Hor+ 16:9 widescreen (`ax=0.75`, restores `1.0`) + frustum-cull expansion (`0x8C014D1C=426.66`, restores `320.0`), centered 4:3 HUD (`allow_edges=false`, `polygon_min_z=0.5f`), snapshot+restore camera hooks (`0x8C020F68` + `0x8C0B4314`, zero drift, cutscene override guard), conflict-free `WASD + Mouse` preset | Done (`8600de7`) |
| 05 Packaging | Phase 04 | `recomplauncher.json`, CI workflow, `port.rcss`, cover-art launcher, clean-room `tools/package_release.py` zip + `SHA256SUMS.txt` | Done |

## Decisions

| Date | Decision | Options | Why | By |
|---|---|---|---|---|
| 2026-12-20 | Target USA V1.000 (`T-36805N`) as primary disc | USA / JP / EU | Single primary English retail release | team |
| 2026-12-20 | Monolithic `1ST_READ.BIN` build (zero external SH-4 overlays) | Monolithic vs. overlay units | Full audit of `14` dirs / `942` files confirmed no external SH-4 code (`MANATEE.DRV` = ARM7 AICA, `.PAC`/`.BIN` = data/assets) | re-analyst |
| 2026-12-20 | Reject `--suggest-config` relocation `0x0C096F9C` | Add vs. reject | Verified IEEE 754 float table data (`-16.0f, 32.0f, 0.0f, ...`), not SH-4 code | scaffold-builder |
| 2026-12-20 | Default `fps = "60"` (`default_fps = "60"`) | `"60"` vs. `"auto"` vs. `"120"` | Preserves native locked 30 FPS gameplay / 60 Hz FMVs without unwanted interpolation; users can still opt into `Auto`/`120` | team |
| 2026-12-20 | Snapshot+restore camera hooks around `cam_mgr` (`0x8C11E89C`) | In-place mutation vs. snapshot+restore | `cam_pos` (`+0x18060..68`) and `target_pos` (`+0x180B0..B8`) persist across frames and smooth incrementally in `0x8C01E9A0` | re-analyst |
| 2026-12-20 | Use `{data}/settings.ini` under RecompLauncher | `%APPDATA%` vs. `{data}` | Meets RecompLauncher portable data rules while keeping `%APPDATA%/dreamcomp/berserk` for standalone runs | re-analyst |

## Verified Checkpoints

| Date | Port Commit | What Was Confirmed |
|---|---|---|
| 2026-12-20 | `ed43768` | Initial scaffold, CMake build, and boot smoke passed |
| 2026-12-20 | `dc0b5f7` | Phase 00 docs committed (`1ST_READ.BIN` `1,681,080` B, SHA-1 `39624191cecc5ca225ad68c010062284e91e33a1`, monolithic verdict, `njSetAspect`, input/state guards); clean-room check passed |
| 2026-12-20 | Stage 2A | `11,500`-frame run with `--vmu`: Title -> Stage 1 combat -> Pause -> cutscene -> Continue; `0` new untranslated calls; locked `30.00` FPS gameplay (`0.500 r/vb`); `704` textures decoded (`0` failed); VMU save written; Phase 04 deep camera/button/frustum-cull RE completed ([phase-04-camera.md](findings/phase-04-camera.md)) |
| 2026-12-20 | `8600de7` | Stage 2B verified: 6 hooks registered, 0 warnings, `*0x8C11E75C==0` (`cam_post_clamp` + `nj_cam_lookat` drive per-frame aim), 16:9 Hor+ `ax=0.75`/`cull=426.66`, 4:3 restored `1.0`/`320.0`, centered HUD, +55/+18/1.55x zero drift across 1000f, cutscene override clean, 72 Hz `--interpolate` 90.9% paired (`0.07 ms/blend`), 51.5s WAV `69.0%` non-zero, VMU SHA-1 persisted across restart |
