# Sword of the Berserk: Guts' Rage Recompiled

[![Get it on RecompLauncher](docs/screenshots/recomplauncher-badge.svg)](https://recomplauncher.com/)

A native Windows x64 PC port of Yuke's Dreamcast action classic: play as Guts with true Hor+ widescreen, high-resolution Vulkan rendering with opt-in SMAA/SSAO/HD UI upscaling, optional casual RetroAchievements, modern twin-stick and mouse camera controls, live camera zoom, responsive 360° movement with anti-skid turning, full audio/FMV playback, and persistent VMU saves.

| | |
| --- | --- |
| ![Combat with blood effects](docs/screenshots/combat-blood.jpg) | ![Close-quarters Dragonslayer combat](docs/screenshots/close-combat.jpg) |
| ![Third-person orbit camera while sprinting](docs/screenshots/orbit-sprint.jpg) | ![Combat turning in widescreen](docs/screenshots/combat-turn.jpg) |
| ![Graphics tab with opt-in SMAA, SSAO, and HD UI upscaling](docs/screenshots/graphics-enhancements.jpg) | ![Achievements tab with casual RetroAchievements sign-in](docs/screenshots/retroachievements.jpg) |

> [!IMPORTANT]
> **No copyrighted game data is included in this repository or its releases.**
> Bring your own legally owned copy of **Sword of the Berserk: Guts' Rage** (USA, `T-36805N` V1.000) as a `.cue` + `.bin`, `.gdi`, or `.chd` disc image to play or build from source.

## Key features

- **True Hor+ widescreen (`16:9`+)** — Expands the 3D view and horizontal frustum culling while keeping the HUD cleanly proportioned and centered inside the 4:3 safe area.
- **High-resolution Vulkan rendering** — Scale internal resolution from `1x` (480p) up to `8x` (3840p) with hardware-accelerated PowerVR2 rendering.
- **Opt-in Graphics enhancements (default Off)** — Enable **SMAA 1x** anti-aliasing, depth-based **SSAO**, and clean-room **HD UI texture upscaling** live from the compact **Graphics** tab without changing stock rendering by default.
- **Crisp native pacing** — Runs at the original Dreamcast cadence (locked 30 FPS gameplay and 60 Hz FMVs with no forced frame blending), plus selectable **Match display** or **Exact 59.94 Hz** frame timing.
- **RetroAchievements (Casual / Softcore mode, opt-in)** — Connects directly to [RetroAchievements GameID 17366](https://retroachievements.org/game/17366) (`T-36805N` V1.000) via `elripalda/RecompAchievements` and `rcheevos`. Off by default (zero network traffic and zero frame overhead when disabled), token-only sign-in (never saves plaintext passwords to `settings.ini`), and non-blocking corner unlock toasts.
- **Modern twin-stick & mouse camera** — Orbit with Right Stick or Mouse during active 3D gameplay (automatically yields during menus, pause, and cutscenes). Switch back to **Classic** Dreamcast camera behavior at any time.
- **Horizontal-locked camera & optional vertical look** — Vertical camera look starts **Off** by default to prevent accidental drift; enable **Vertical Camera** to unlock bounded pitch look and **Invert Y-axis**.
- **Live camera zoom** — Switch between **Close** (`0.72x`), **Default** (`1.00x`), **Far** (`1.32x`), and **Wide** (`1.65x`) in settings or cycle mid-fight with `V` / `R3`. *(Note: aggressive wide zoom or yaw angles can clip tight canyon walls in narrow Stage 1 corridors.)*
- **Modernized 360° movement** — Adds D-Pad-to-analog parity, more responsive run thresholds, and anti-skid turning for fluid directional changes while preserving lock-on/strafe and intentional sharp-brake skids.
- **Authentic audio, FMVs & VMU saves** — Full sound effects, voice, music, FMV streaming (with optional softened loudness clipping), and automatic VMU save-file creation and persistence.
- **Built-in launcher & in-game overlay** — Configure graphics, sound, controls, and camera options from the custom launcher or live inside the game (`F1` / `Esc` / `Select`).

## Quick start

### Option 1: RecompLauncher (Recommended)

Install and manage updates automatically through [RecompLauncher](https://recomplauncher.com/). The repository includes a verified [recomplauncher.json](recomplauncher.json) manifest configured to launch straight into the game (`"opens": "game"`) with `"retroachievements": true` — point it at your USA `T-36805N` disc image and press Play.

### Option 2: Standalone release

1. Download the latest Windows x64 ZIP from [GitHub Releases](https://github.com/artem03r/berserk-recomp/releases/latest).
2. Extract the ZIP to a folder of your choice.
3. Run `berserk-recomp.exe` to open the built-in launcher.
4. Select your **Sword of the Berserk: Guts' Rage (USA, `T-36805N`)** `.cue`, `.gdi`, or `.chd` disc image and launch.

Standalone settings and VMU saves are stored in:

```text
%APPDATA%/dreamcomp/berserk/settings.ini
```

When launched through RecompLauncher, settings and saves stay inside the launcher-managed `{data}` folder.

## Controls & hotkeys

| Input | Action |
| --- | --- |
| `F1` / `Esc` / Gamepad `Select` | Open the in-game Options Menu (`General`, `Controls`, `Graphics`, `Sound`, `Achievements`) |
| `V` / Gamepad `R3` | Cycle **Camera zoom** live (`Default` -> `Far` -> `Wide` -> `Close`) |
| `Alt+M` | Toggle mouse capture in game when **Mouse aim** is enabled |
| `Alt+Enter` | Toggle borderless fullscreen |
| `F2` / `F3` | Open the in-game HUD anchor editor (`F2` outlines, `F3` list) |

In **Controls -> Edit Profile**, you can bind custom keyboard, mouse, or controller inputs, or pick the built-in **`WASD + Mouse`** preset:

- **Move:** `WASD` (or Left Analog Stick / D-Pad)
- **Camera orbit:** Mouse (or Right Stick)
- **Attack / Action (`X`):** Left Mouse Button
- **Confirm / Action (`A`):** Right Mouse Button
- **Action (`B`):** `Space`
- **Guard / Lock-on (`Y`):** `Left Shift`
- **Triggers (`L` / `R`):** `Q` / `E`
- **Start / Pause:** `Enter`

Exact combat action bindings can also be remapped inside the game's `OPTION` menu. To use original Dreamcast camera behavior instead of twin-stick/mouse orbit, switch **Twin-Stick / Mouse Camera** to **Classic** in RecompLauncher or set `twin_stick_camera = 0` in `settings.ini`.

## Project status

The game is playable on Windows x64 (Vulkan 1.3) with full static translation of the monolithic game executable, widescreen rendering, modernized camera and movement, audio/FMV playback, and verified VMU save persistence.

- See [docs/findings/soak-audit.md](docs/findings/soak-audit.md) for the automated soak audit, [docs/PLAN.md](docs/PLAN.md) for milestones, [docs/GAME-INTERNALS.md](docs/GAME-INTERNALS.md) for disc/memory layout notes, [docs/findings/phase-00.md](docs/findings/phase-00.md) for the initial binary survey, and [docs/findings/phase-04-camera.md](docs/findings/phase-04-camera.md) for camera reverse-engineering notes.

When reporting an issue, please include your release version, GPU and driver version, internal resolution scale, aspect ratio, and the stage or cutscene where the problem occurred.

## Build from source

Requirements on **Windows 10 / 11 (x64)**:
- Vulkan 1.3-capable GPU and driver
- Visual Studio 2022 (Desktop development with C++ + Clang/LLVM `clang-cl` component)
- Ninja (`winget install Ninja-build.Ninja`)
- Khronos Vulkan SDK (`winget install KhronosGroup.VulkanSDK`)
- Python 3.12+
- Your own **Sword of the Berserk: Guts' Rage (USA, `T-36805N`)** disc image

Run from the repository root in PowerShell:

```powershell
# 1. Fetch SDL3 dependencies into dreamcomp/.deps/
python dreamcomp/tools/dc.py deps

# 2. Verify your USA disc image (T-36805N) and extract local binaries (git-ignored)
python dreamcomp/tools/dc.py setup . --disc "C:/path/to/Sword of the Berserk - Guts' Rage (USA).cue"

# 3. Configure and build berserk-recomp.exe (clang-cl + Ninja)
python dreamcomp/tools/dc.py build .

# 4. Launch the game
python dreamcomp/tools/dc.py run . --window
```

This repository enforces strict clean-room hygiene via `.gitignore`, a local pre-commit hook (`dreamcomp/tools/audit.py`), and GitHub Actions CI (`.github/workflows/build-windows.yml`) so no disc images, extracted binaries, VMU dumps, or large binary assets are ever committed.

## Credits and license

Built on [dreamcomp](https://github.com/artem03r/dreamcomp) and the Dreamcast static recompilation ecosystem. Thanks to upstream contributors and testers for bug reports and gameplay feedback. RetroAchievements support powered by RetroAchievements (`retroachievements.org`) via `elripalda/RecompAchievements` and `rcheevos`.

AI-assisted coding tools were used during development. The project uses automated soak sweeps, audio analysis, unit tests, and gameplay captures to verify behavior.

Source code is licensed under the **GNU General Public License v2.0** — see [LICENSE](LICENSE). Third-party components retain their own licenses. This is an unofficial fan project and is unaffiliated with Yuke's, ASCII, Eidos, Hakusensha, or Kentaro Miura's estate.

## My other Dreamcast PC Recompilation projects

- **Spawn: In the Demon's Hand Recompiled** — https://github.com/artem03r/spawn-demon-recomp
- **Jet Grind Radio Recompiled** — https://github.com/artem03r/jgr-recomp
- **Sword of the Berserk: Guts' Rage Recompiled** — https://github.com/artem03r/berserk-recomp
- **Seaman Recompiled** — https://github.com/artem03r/seaman-recomp
- **Alien Front Online Recompiled** — https://github.com/artem03r/alien-front-recomp
- **Frame Gride Recompiled** — https://github.com/artem03r/frame-gride-recomp
- **dreamcomp (shared Dreamcast recompilation framework)** — https://github.com/artem03r/dreamcomp
