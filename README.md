# Sword of the Berserk: Guts' Rage: Recompiled

A clean-room static recompilation of **Sword of the Berserk: Guts' Rage** (Yuke's / ASCII / Eidos, USA `T-36805N` V1.000) for Windows x64, built on [dreamcomp](dreamcomp/README.md).

> [!IMPORTANT]
> **No copyrighted game data is included in this repository.**
> You must supply your own legally owned **Sword of the Berserk: Guts' Rage (USA)** disc image (`.cue`, `.gdi`, or `.chd`) to configure, build, and play.

---

## Features & Architecture

- **Monolithic Static SH-4 Recompilation:** Full disc audit across all `14` directories / `942` files confirmed **zero external SH-4 code overlays**. `1ST_READ.BIN` (`1,681,080` bytes, plain/unscrambled) is translated directly to native x86-64 C++ via `dreamcomp` and `clang-cl` + Ninja (`0` untranslated call targets across combat, pause, cutscene, and continue progression).
- **Vulkan 1.3 Renderer & True 16:9 Hor+ Widescreen:** Hardware-accelerated PowerVR2 (PVR) rendering with 1x–8x internal resolution scaling, **native 30 FPS gameplay / 60 Hz FMV** pacing (`fps = "60"` default runs native Dreamcast timing without blending; optional `Auto` / `120` interpolation verified at 72 Hz: `90.9%` verts paired, `0` camera cuts, `0.07 ms/blend`), guarded `njSetAspect` Hor+ widescreen (`_nj_screen_.ax = 0.75` at 16:9, restores `1.0` at 4:3), horizontal frustum-cull expansion (`0x8C014D1C = 426.66` at 16:9, restores `320.0` at 4:3), and centered 4:3 HUD anchoring (`allow_edges = false`, `polygon_min_z = 0.5f`).
- **Audio & VMU Saves:** ARM7 Manatee (`SDRV`) AICA playback and CRI `ADX` / `SFD` streaming (verified 51.5 s 44.1 kHz stereo WAV: `69.0%` non-zero samples, `53` key-ons, `rms = 4854`, `peak = 32768`; soft-clip available) with verified VMU formatting, save creation, and persistence across restart (`131,072` B `vmu_a1.bin`, SHA-1 identical).
- **RmlUi Launcher & In-Game Overlay:** Charcoal iron and dark crimson launcher (`--launcher`) and live in-game Options Menu (`F1` / `Escape` / gamepad `Select`), plus HUD anchor editor (`F2` outlines / `F3` list).
- **Modern Camera & 360° Controls:** Optional Twin-Stick / Mouse orbit camera (`twin_stick_camera = 1` default; `Mouse Right` / `R-Stick Right` turns view right) with bounded vertical pitch toggle (`vertical_camera = false` default), live Invert Y, and Camera Zoom presets (`close` `0.72x` / `default` `1.00x` / `far` `1.32x` / `wide` `1.65x`, cycle live with `V` / `R3`), hooked cleanly through `cam_post_clamp` (`0x8C020F68`) + `nj_cam_lookat` (`0x8C0B4314`) with exact `atan2(lookat - eye)` `cam_yaw` sync (`0` BAMS orbit drift at `+60°`), snapshot+restore, and automatic cutscene override guard. Full modern 360° movement adds D-Pad → analog parity (`input_poll@exit` `0x8C04CF8A`, `±127` / `±90`, Title/Pause D-Pad preserved), responsive `98.0f → 55.0f` run thresholds (`0x8C02E398`, `0x8C02E818`, `0x8C02F898`), and fluid anti-skid `45°..135°` turning (`player_move_tick@entry` `0x8C02E64C`, `0` skid-stops on `90°` run-turns while preserving `run_timer`, `Y` lock-on/strafe, and `>= 135°` brake-skids). Note: aggressive wide zoom or yaw angles can clip tight canyon walls in narrow Stage 1 geometry.

---

## Requirements (Windows x64)

- **OS:** Windows 10 or Windows 11 (x64)
- **GPU:** Vulkan 1.3-capable graphics driver
- **Build Tools (for building from source):**
  - Visual Studio 2022 (Desktop development with C++ + Clang/LLVM `clang-cl` component)
  - Ninja (`winget install Ninja-build.Ninja`)
  - Khronos Vulkan SDK (`winget install KhronosGroup.VulkanSDK`)
  - Python 3.12+
  - Your own **Sword of the Berserk: Guts' Rage (USA, `T-36805N`)** disc image (`.cue` + `.bin`, `.gdi`, or `.chd`)

---

## Quick Start (Building from Source)

Run all commands from the repository root in a PowerShell terminal:

```powershell
# 1. Fetch SDL3 dependencies into dreamcomp/.deps/
python dreamcomp/tools/dc.py deps

# 2. Verify your USA disc image (T-36805N) and extract 1ST_READ.BIN locally (git-ignored)
python dreamcomp/tools/dc.py setup . --disc "C:/path/to/Sword of the Berserk - Guts' Rage (USA).cue"

# 3. Configure and build berserk-recomp.exe (clang-cl + Ninja)
python dreamcomp/tools/dc.py build .

# 4. Launch the game
python dreamcomp/tools/dc.py run . --window
```

You can also double-click `build/game/berserk-recomp.exe` directly to open the built-in RmlUi launcher, or launch it via **RecompLauncher** using `recomplauncher.json`.

---

## Configuration & Settings

When launched standalone, settings and VMU saves are stored at:

```text
%APPDATA%/dreamcomp/berserk/settings.ini
```

When launched through **RecompLauncher**, settings and VMU saves are stored in the launcher-managed `{data}` directory (`--settings {data}/settings.ini`).

### Controls & Hotkeys

| Input | Action |
|---|---|
| `F1` / `Esc` / Gamepad `Select` | Toggle the in-game Options Menu (`General`, `Controls`, `Graphics`, `Sound`) |
| `F2` / `F3` | Open the in-game HUD anchor editor (`F2` visual outlines, `F3` per-piece list) |
| `V` / Gamepad `R3` | Cycle **Camera zoom** preset live in game (`Default` -> `Far` -> `Wide` -> `Close`) |
| `Alt+M` | Toggle relative mouse capture in game when **Mouse aim** is enabled |
| `Alt+Enter` | Toggle borderless fullscreen |

In **Controls -> Edit Profile**, you can bind individual keyboard keys, mouse buttons, or controller inputs, enable **Mouse aim**, or select the conflict-free **`WASD + Mouse`** preset (`X=LMB`, `A=RMB`, `B=Space`, `Y=LShift`, `L=Q`, `R=E`, `Start=Return`). Default Dreamcast remappable button slots live at `0x8C11E9D8..0x8C11E9EC` (`X=0x0400`, `A=0x0004`, `Y=0x0200` guard/toggle stance, `B=0x0002`, `L=0x20000`, `R=0x10000`); exact combat action labels can be confirmed interactively and remapped via the in-game `OPTION` menu or `F1`.

- **Twin-Stick / Mouse Camera (`twin_stick_camera = 1`, default):** Right Stick or Mouse (`Alt+M` capture) orbits the camera around Guts during active 3D gameplay and automatically yields during menus, pause, and cutscenes. **Vertical camera (`vertical_camera = false`, default):** Off locks look to horizontal orbit; enable it to allow bounded pitch look and reveal **Invert Y-axis**.
- **Classic Camera Mode:** Set `twin_stick_camera = 0` in `settings.ini` (or select **Classic** in RecompLauncher) to keep original Dreamcast camera behavior.
- **Camera Zoom (`camera_zoom = default`):** Select **Close** (`0.72x`), **Default** (`1.00x`), **Far** (`1.32x`), or **Wide** (`1.65x`), or press **`V`** / **`R3`** in game to cycle live. Wide zoom and large yaw angles can clip narrow Stage 1 canyon walls.
- **Frame Rate Default:** Defaults to **60 FPS** (native Dreamcast cadence: locked 30 FPS gameplay / 60 Hz FMVs, no frame interpolation). Switch to **Auto** or **120** under **General -> Frame rate** to opt into frame interpolation (verified at 72 Hz: `90.9%` verts paired, `0` cuts, `0.07 ms/blend`; takes effect on next start).

---

## Clean-Room Policy & Verification

This repository enforces strict clean-room hygiene:
- `.gitignore` blocks all disc images (`*.cue`, `*.gdi`, `*.chd`, `*.iso`, `*.bin`), extracted binaries (`game/extracted/`), local builds (`build/`), and VMU dumps (`*.vmu`, `*.vms`, `*.vmi`).
- A Git `pre-commit` hook runs `dreamcomp/tools/audit.py` to reject any staged copyrighted assets or disc signatures.
- GitHub Actions CI (`.github/workflows/build-windows.yml`) runs clean-room asset/doc audits, `recomplauncher.json` schema validation, and `dreamcomp` engine unit tests without any copyrighted game files.

---

## Documentation

- [docs/PLAN.md](docs/PLAN.md) — Porting phases, constraints, and verified checkpoints
- [docs/GAME-INTERNALS.md](docs/GAME-INTERNALS.md) — Measured disc identity, memory map, camera, input, and widescreen addresses
- [docs/findings/phase-00.md](docs/findings/phase-00.md) — Phase 00 disc overlay audit, SDK banners, and initial RE
- [docs/findings/phase-04-camera.md](docs/findings/phase-04-camera.md) — Phase 04 deep camera engine, button table, and frustum-cull RE

---

## License

Licensed under the **GNU General Public License v2.0** — see [LICENSE](LICENSE).
