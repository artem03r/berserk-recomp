# Phase 4: Camera, Controls & Widescreen RE (`Sword of the Berserk: Guts' Rage`, USA)

Clean-room static reverse engineering of `1ST_READ.BIN` (`SHA-1: 39624191cecc5ca225ad68c010062284e91e33a1`) to prepare Phase 04 hooks (independent camera/mouselook, zoom, WASD+mouse preset, and Hor+ widescreen). Zero copyrighted binaries or local user paths are stored in this repository.

## 1. 3D Camera Engine (`cam_mgr = *(u32*)0x8C11E89C`)

The active gameplay camera system is owned by **`cam_mgr = *(u32*)0x8C11E89C`** (heap allocation size **`0x000180BC`** bytes), NOT just the thin Ninja `NJS_CAMERA` wrapper at `app_ctx + 0x04` (`*(0x8C1A8EA0)`).

### Verified `cam_mgr` Field Map (`base = *(u32*)0x8C11E89C`)

| Offset | Type | Role | Evidence |
|---|---|---|---|
| `+0x10` | `void *` | Stage collision mesh / world pointer | Queried by `0x8C01F072` -> `0x8C0111A8` (floor/wall ray check) |
| `+0x18` | `float[3] *` | Active look-at `vec3` pointer | Written by `0x8C01F464` (`+0x180B0..B8` copy) & `0x8C020F68` (shake/offset Y add) |
| `+0x2E` | `s16` | Camera shake phase angle (deg) | `0x8C020F84..0x8C020FBC` (`sin(deg -> 65536/360) * amp`) |
| `+0x30` | `u8` | Camera shake amplitude | `0x8C020FA0..0x8C020FB0` |
| `+0x34` | `u16` | Camera shake remaining frames | Decremented in `0x8C020FBE..0x8C020FC6` |
| `+0x36` | `s16` | Camera shake phase step | Added to `+0x2E` in `0x8C020FAA..0x8C020FBC` |
| `+0x3C` | `float` | Current computed shake Y offset | Added to `(*(cam_mgr+0x18))[1]` in `0x8C020FCE..0x8C020FDC` |
| `+0x18048` | `u32` | Camera mode / state flags (`112` refs) | `0x8C01AF74..` |
| `+0x1804C` | `u32` | Transition / blend timer (`38` refs) | `0x8C01BABE..` |
| `+0x18054` | `u32` | Sub-mode / lock flag (`11` refs) | `0x8C01C094..` |
| `+0x1805C` | `s8` | Active camera collision/node index | Used by `0x8C01EDEA`, `0x8C01F086..0x8C01F236` |
| `+0x18060` | `float` | **`cam_pos.x`** (smoothed, carried across frames) | `0x8C01EA8C`, `0x8C01EE08`, `0x8C01F0AC`, `0x8C01F4FA` |
| `+0x18064` | `float` | **`cam_pos.y`** (smoothed, carried across frames) | `0x8C01EABE`, `0x8C01EE10`, `0x8C01F4FE` |
| `+0x18068` | `float` | **`cam_pos.z`** (smoothed, carried across frames) | `0x8C01EA42`, `0x8C01EE0C`, `0x8C01F4FA` |
| `+0x1806C..+0x18074` | `float[3]` | Target offset added to player world pos | `0x8C01E9FA..0x8C01EA26` (`player_pos + offset`) |
| `+0x18078..+0x18080` | `float[3]` | Dynamic camera clampable coords | Clamped in `0x8C020FDE..0x8C021046` |
| `+0x18084..+0x1808C` | `float[3]` | Clamp min bounds | `0x8C021000..0x8C021030` |
| `+0x18090..+0x18098` | `float[3]` | Clamp max bounds | `0x8C020FEA..0x8C021044` |
| `+0x1809C..+0x180A4` | `float[3]` | Fixed / cutscene override offset | When non-zero, `0x8C01F464` skips follow/collision and uses `target + override` |
| `+0x180A8` | `s32` | **`cam_yaw`** (Ninja angle, `0x00010000` = 360°) | `43` refs! Read by player movement (`0x8C02E3AC`, `0x8C02E552`) for camera-relative stick input |
| `+0x180AC` | `s32` | **`cam_pitch`** (Ninja angle, `0x00010000` = 360°) | Written by `0x8C01EB50` via `0x8C01F6F0` (`atan2(dy, dz)`) |
| `+0x180B0..+0x180B8` | `float[3]` | **`target_pos`** (look-at XYZ, carried across frames) | `0x8C01F0E2`, `0x8C01F4AA`, `0x8C0347A4..0x8C0347BA` |

### Verified Camera Update Functions & `[hooks]` Candidates

| Address | Role | Details |
|---|---|---|
| `0x8C01E6B8` | `cam_mgr` Init | Allocates `0x000180BC` B and calls `njSetPerspective(60)` (`0x8C01E70C`). |
| `0x8C01E9A0` | Follow & Smooth Update | Computes `target = *(player+0x58)+{0xE0..0xE8} + cam_mgr->{0x1806C..74}`. Smooths **`cam_pos` (`+0x18060..68`)**: XZ deadzone `10.0` (`sqrt(100)`) with `/4.0f` lerp; Y deadzone `25.0` (`sqrt(625)`) with `/8.0f` lerp. Recomputes `cam_yaw` (`+0x180A8`) via `0x8C01F67C` and `cam_pitch` (`+0x180AC`) via `0x8C01F6F0`. |
| `0x8C01F072` | Wall / Floor Collision | Queries `*(cam_mgr + 0x10)` via `0x8C0111A8` to select valid camera node / clamp camera against stage geometry. |
| `0x8C01F464` | **Primary Camera Update (`[hooks]` candidate #1)** | If override `{0x1809C..A4} == (0,0,0)`: runs `0x8C01E9A0` + `0x8C01F072` + copies `target_pos` to `*(cam_mgr+0x18)`. Otherwise applies `target + override`. Submits camera transform via **`0x8C0B4314`**. Called from `0x8C0347DE` (when `*0x8C11E75C != 0`) and `0x8C0208BA` / `0x8C0203CE`. |
| `0x8C020770` | Alternate Camera Update (`[hooks]` candidate #2) | Called from `0x8C034762` (when `*0x8C11E75C == 0`), passing `(cam_mgr, &cam_mgr->cam_pos, player_obj)`. |
| `0x8C01ED20` | Secondary Yaw-Smooth Mode | Calls `0x8C01E9A0`, then lerps `cam_yaw` (`+0x180A8`) by `(delta >> 2)` per frame (`0x8C01EDB2..0x8C01EDE8`). |
| `0x8C020F68` | **Post-Update Shake & Bounds Commit (`[hooks]` candidate #3)** | Called unconditionally at `0x8C0347E4` right after `0x8C020770` or `0x8C01F464` (gated by `*(app_ctx+0xCD0) == 0`). Adds shake Y to `*(cam_mgr+0x18)[1]` and clamps `+0x18078..80`. |
| `0x8C01F67C` / `0x8C01F6F0` | Angle Helpers | `atan2` (`0x8C07ECD0`) -> Ninja angle (`* 65536 / 6.283184f`) for yaw (XZ) and pitch (YZ). |
| `0x8C0AF668` | View Matrix Commit | Copies `0x8C1128E0` into Ninja stack top (`0x8C13F1A4`), applies `(-1, -1, 1)` scale via `0x8C0B06F4`, multiplies `*(0x8C1A8EA0)` (`app_ctx + 0x04`) via `0x8C0B0024`, stores into `0x8C1A8EC0`. |

> [!WARNING]
> **Compounding Risk (Snapshot + Restore Required):** `cam_pos` (`+0x18060..68`) and `target_pos` (`+0x180B0..B8`) are **persistent across frames** and incrementally smoothed inside `0x8C01E9A0` (`dx/4`, `dy/8`). Any mouse/right-stick yaw, pitch, or zoom hook MUST **snapshot** `cam_pos` / `target_pos` / `cam_yaw` / `cam_pitch` before applying user orbit offset prior to `0x8C0B4314` / `0x8C0AF668`, and **restore** the stock values on exit — otherwise the smoothing loop will fight/compound the offset every frame.

### Camera-Relative Movement & Cutscene/QTE Integration
- Player movement (`0x8C02E3AC`, `0x8C02E552`, `0x8C02E6EC`, `0x8C02F158`, `0x8C02F35A`, `0x8C02F80C`, `0x8C02F8E4`) reads **`*(s32*)(cam_mgr + 0x180A8)`** (`cam_yaw`) to orient analog movement relative to camera facing.
- Therefore, when a user-controlled orbit yaw is active during gameplay, updating `*(cam_mgr + 0x180A8)` cleanly during the **player input step** (or leaving stock yaw intact when `override != (0,0,0)` / cutscenes / QTEs) gives true twin-stick movement without drifting stock camera smoothing.
- Always guard custom camera hooks with:
  - `*(s16*)(app_ctx + 0xCF4) == 0` (gameplay)
  - `*(u32*)(app_ctx + 0xCC4) == 2 && *(u32*)(app_ctx + 0xCE8) == 0`
  - `*(u32*)0x8C11EA90 == 0 && *(u32*)0x8C11E774 == 0` (not paused)
  - `*(u32*)0x8C11E778 == 0 && *(u32*)0x8C12EFF4 == 0` (input not locked by cutscene/script)
  - `cam_mgr->override (+0x1809C..A4) == (0,0,0)` (not a fixed/override cutscene camera)

### Unresolved (Verify Dynamically in Stage 2B / Phase 04)
- Exact behavior of `0x8C020770` vs `0x8C01F464` during Stage 1 free combat (i.e. whether `*0x8C11E75C` is `0` or `1` in normal play).
- Whether `0x8C020FDE..0x8C021046` bounds clamp interferes with wide zoom offsets.

## 2. Combat Button Mapping (`0x8C11E9D8` Default 6-Slot Table)

`0x8C03C014..0x8C03C03C` initializes the 6-entry remappable combat action table at **`0x8C11E9D8..0x8C11E9EC`** (copied into `player + 0x114..0x128` at `0x8C02C746..0x8C02C76C`, and persisted to VMU save block offset `+0x774` at `0x8C03BCAE` / `0x8C03BDF2`):

| Slot | Global Addr | Player Struct | Default Mask | Dreamcast Input | Static Code Evidence |
|---|---|---|---|---|---|
| `[0]` | `0x8C11E9D8` | `player + 0x114` | `0x0400` | **`X`** | Tested with `[1]` at `0x8C02E0EC..0x8C02E100` & `0x8C02E486..0x8C02E496` (attack/combo trigger pair) |
| `[1]` | `0x8C11E9DC` | `player + 0x118` | `0x0004` | **`A`** | Paired with `[0]` (`0x8C02E0F4`, `0x8C02E48C`) |
| `[2]` | `0x8C11E9E0` | `player + 0x11C` | `0x0200` | **`Y`** | Held toggle in `0x8C02E444..0x8C02E482` (`32<->33`, `81<->82`) & `0x8C02E584` (guard / lock-on / strafe stance) |
| `[3]` | `0x8C11E9E4` | `player + 0x120` | `0x0002` | **`B`** | Secondary combat / action slot |
| `[4]` | `0x8C11E9E8` | `player + 0x124` | `0x00020000` | **`L Trigger`** | Virtual digital bit `PDD_DGT_TL` (also analog-tested at `0x8C020B26`) |
| `[5]` | `0x8C11E9EC` | `player + 0x128` | `0x00010000` | **`R Trigger`** | Virtual digital bit `PDD_DGT_TR` (also analog-tested at `0x8C020AF6`) |

- **`START`** (`0x0008`): Pause / title confirm (hardcoded outside the 6-slot table).
- **D-Pad** (`0x0010/20/40/80`): Menu navigation; built-in Analog -> D-Pad parity (`*(input_mgr+0xD4) = 1`, deadzone `±64`) is enabled by default in `0x8C04CF8A`.
- **Verification note**: Exact English action labels for slots `[0] (X)`, `[1] (A)`, `[3] (B)`, `[4] (L)`, `[5] (R)` (Horizontal Slash, Vertical Slash, Dash/Roll, Cannon/Sub-weapon, Camera L/R) are not embedded as strings in `1ST_READ.BIN`. Confirm each slot in 10 seconds during Stage 2B live play before locking `berserk_wasd_mouse_preset()`.

## 3. Widescreen Aspect & Frustum-Cull Verification

- **`njSetAspect(ax, ay)` (`0x8C0B6760`)**: Called **ONLY** at init / display-mode reset — **`0x8C03A0CE`** (`initGfx`, modes `0/1/2`) and **`0x8C03CE80`** (render init, `1.0f, 0.9f`) — **never per frame**.
- `_nj_screen_.ax` (`0x8C13F1C4`), `_nj_screen_.ay` (`0x8C13F1C8`), and `_nj_screen_.dist` (`0x8C13F190`) have **`0` direct game-code references** (SDK-only: `39`/`39`/`41` refs).
- **Clean Hor+ Hook**: Hook `njSetAspect` (`0x8C0B6760`) or scale `*(float*)0x8C13F1C4` by `(4.0f / 3.0f) / target_aspect` (`0.75f` at 16:9), leaving `0x8C13F1C8` (`ay`) untouched.
- **Frustum Cull Audit (all `7` refs to `560.0f` / `0x440C0000`)**:
  - **`0x8C014D1C` (`320.0f`)**: **Confirmed 3D bounding-sphere horizontal frustum cull** (`0x8C014C76..0x8C014CA8`: `|x * 560 / z| > 320.0 + |r * 560 / z|`). At 16:9+ widescreen, geometry near the left/right edges can pop out if left at `320.0f`. Safe optional Hor+ cull-expansion formula:
    - **`*(float*)0x8C014D1C = 320.0f * (target_aspect / (4.0f / 3.0f))`** (e.g., `426.6667f` at 16:9).
    - Leave **`0x8C014D20` (`240.0f`)** and **`0x8C014D18` (`560.0f`)** unchanged.
  - **`0x8C06559C` (`320.0f`)** (at `0x8C06539E`): **DO NOT PATCH** — this is a 3D billboard/particle screen-space projection center (`x * 560 / z + 320.0f`). Widening it shifts billboards right.
  - `0x8C02572C`: Billboard/flare perspective scale (`y * 560 / z`). **DO NOT PATCH**.
  - `0x8C03771A`, `0x8C0380E0`, `0x8C038BAA`: Literal `560.0f` coordinates inside 3D point arrays (`0x8C01E80C`). **DO NOT PATCH**.

## 4. Save / Extra Unlock Flags (Quick Check)

- Save/settings block offsets observed in `0x8C03BCAE` / `0x8C03BDF2`:
  - `+0x774`: 6-entry button mapping (`0x8C11E9D8`, copied bytewise to `0x8C11EB28`).
  - `+0x894`: Progress/flags byte array.
  - `+0x970`: Settings u32 array (`0x8C11EC90`).
- `EXTRA.BIN` is referenced only at `0x8C07695C` (deferred; no extra time spent hunting unlock bitfields in Stage 2A).

## 5. Option 1: Modern 360° Camera-Relative Movement & D-Pad Support (Verified)

Dynamic Stage 1 verification caught a **180° formula inversion** in the initial assumption for `cam_yaw` and an inverted horizontal orbit sign in `consume_aim_for_tick`:

- **Exact `cam_yaw` Convention (`cam_mgr + 0x180A8`):**
  - Inside `nj_cam_lookat` (`0x8C0B4314`), `r4` (`*(cam_mgr + 0x18)`) is the camera **eye** `(nx, ny, nz)` and `fr4..fr6` is the **look-at target** `(lx, ly, lz)` (tracking player world pos).
  - Stock `cam_yaw` matches **`atan2(lx - nx, lz - nz) * 65536 / 6.28318357f`** (`lookat - eye`, **NOT** `eye - lookat`) to `0` BAMS on live Stage 1 frames (`vb=3052: -25804`, `vb=3600: -25853`, `vb=3700: -25984`).
  - `nj_cam_lookat@entry` computes `render_yaw_bams` directly from final `(lx - nx, lz - nz)` and snapshots/restores `cam_mgr + 0x180A8` around `cam_post_clamp` (`0x8C020F68`), replacing the old inverted `stock_yaw + delta_bams` write in `end_cam_tick()`.
  - Confirmed pixel-by-pixel (`0°` vs `+55°` vs `-35°`): positive `eff_yaw` swings the eye **left** (turns view **right**). Flipped `consume_aim_for_tick` to `yaw_delta += ...` so Mouse Right and Right-Stick Right turn the camera view right.
- **D-Pad → Analog Injection (`input_poll@exit` at `0x8C04CF8A`):**
  - Verified Maple bitmasks in `fn_0c04cf8a` (`per->on` at `+0x08`, `s16 x1` at `+0x1C`, `s16 y1` at `+0x1E`): Up=`0x10`, Down=`0x20`, Left=`0x40`, Right=`0x80`.
  - When `is_gameplay_active(m)` and Port A stick is centered (`|x1| <= 16 && |y1| <= 16`), writes `±127` cardinal or `±90` diagonal (`sqrt(90^2+90^2) ≈ 127.3`) into `per->x1`/`per->y1`, leaving `per->on` untouched so Title and Pause menu D-Pad navigation remains stock.
- **Responsive Run Threshold (`98.0f` → `55.0f`):**
  - Full `.text` (`0x8C010000..0x8C082000`) scan found **three** `98.0f` (`0x42C40000`) stick-magnitude run thresholds: **`0x8C02E398`**, **`0x8C02E818`**, and **`0x8C02F898`**.
  - Guarded RAM patch replaces `0x42C40000` with `0x425C0000` (`55.0f`). Verified `mag=70` enters run state (`15`) immediately.
- **Fluid 360° Turning / Anti-Skid (`player_move_tick@entry` at `0x8C02E64C`):**
  - Guarded by `g_cam.enabled && is_gameplay_active(m)`, state in `{1, 15, 51, 65}`, `Y` lock-on/strafe (`player + 0x11C`, default `0x0200`) not held, and stick magnitude `> 20`.
  - Uses exact game heading formula from `0x8C02E6E0..0x8C02E6FE`: `desired_yaw = ftrc(atan2(x1, y1) * 65536 / 6.28318357f) + cam_yaw + 0x8000`.
  - When `8192 <= |diff| < 24576` (`45°..135°`), advances `player + 12` (`player->yaw`) to `desired_yaw` while leaving `player + 316` (`run_timer`) untouched so running attacks still fire and `0x8C02E764` never triggers the `45°` skid-stop freeze (`state 16/66`). Hard `>= 135°` reversals retain the authentic brake-skid.

### Verified Stage 1 Numerical Results

| Test Case | Displacement / Alignment | `|cyaw - ryaw|` | Skid / Turn-Assist |
|---|---|---|---|
| `0°` Stick Up / Left / Down | `dotF=+1.000` (`0.8°`), `dotR=-1.000` (`0.3°`), `dotF=-1.000` (`0.7°`) | `1` BAMS | `skid=0` |
| `+60°` Orbit Stick Up / Right | `dotF=+1.000` (`0.6°`), `dotR=+0.999` (`2.4°`) | `0` BAMS | `skid=0` |
| `0°` `90°` Run-Turn (`40f Left → 40f Down`) | continuous run `rt=19→38`, `pyaw -7665 → +8885` | `1` BAMS | **`skid=0`, `ta=1`** |
| `+60°` `90°` Run-Turn (`40f Up → 40f Right`) | `dist=778.1`, `dotF=+0.004`, `dotR=+1.000`, `rt=20→38` | `0` BAMS | **`skid=0`, `ta=1`** |
| `0°` `180°` Hard Reversal (`40f Left → 35f Right`) | natural brake-skid preserved (`state 16`) | `1` BAMS | `skid=14`, `ta=0` |
| D-Pad Up / Right / Left / Down / Up+Right | `0.5°`, `0.0°`, `0.1°`, `0.0°`, `0.5°` (`±127` / `±90`) | `1` BAMS | `dp=75` |
| `mag=70` Stick Up | enters run `state 15` (`dist=229.2`, `err=0.8°`) | `1` BAMS | `skid=0` |

### `v0.1.2` Fix: Cross-Frame Spin Loop & Aim Multi-Consume Guard
- **Root cause:** Boss/later-stage camera solvers (`0x8C020198`, `0x8C01ED20`, `0x8C020EAC`) and the mid-frame angle recompute helper (`0x8C01FFF0`) were unhooked and ran before `cam_post_clamp` (`0x8C020F68`), reading the rotated `cam_ptr->eye` / `cam_mgr + 0x180A8` left behind from the previous frame and compounding `+eff_yaw` per tick (continuous runaway spin once any non-zero yaw offset existed). Additionally, chained camera hooks (`cam_update_alt` -> `cam_update_primary` -> `cam_post_clamp`) called `consume_aim_for_tick()` multiple times per vblank, multiplying right-stick delta.
- **Fix (`game/berserk.toml`, `src/berserk.cpp`):**
  - Hooked `0x8C020198` (`cam_update_stage`), `0x8C01ED20` (`cam_update_smooth`), `0x8C020EAC` (`cam_update_direct`), and `0x8C01FFF0` (`cam_recompute_angles@entry`) to restore stock `eye`/`yaw` before any solver reads them.
  - Added unconditional `restore_stock_eye(sys.memory)` at the start of every `on_port_vblank()` (keeping `cam_yaw` intact until `active_ttl == 0` or the next camera solver entrypoint so player movement stays camera-relative).
  - Deduplicated `consume_aim_for_tick()` to at most once per vblank via `g_cam.aim_consumed_vb`.

### `v0.1.3` Fix: `/BGVIEW/` PVS Wall-Culling Bypass & Late-Game Call Targets
- **Root cause:** In tight multi-room interiors (e.g., jail corridors), Guts, enemies, iron gates, and torches rendered while static room walls vanished to grey void across all zoom levels. Disassembly of `fn_0c010ab4` (`0x8C010AB4`) confirmed the game's `/BGVIEW/BG_xx.BIN` (`0xA200` B = `24×24×72` B) PVS bitmask (`bg_mgr + 24`, enabled by `*(u32*)(bg_mgr + 28) = 1` in `fn_0c0105c0`) hides static tiles pre-baked for the unrotated 4:3 camera grid.
- **Fix (`game/berserk.toml`, `src/berserk.cpp`):**
  - Hooked `0x8C010AB4` (`bg_render@entry`) to clear `bg_mgr + 28` while free camera orbit or Hor+ widescreen is active (falling back cleanly to `fn_0c014bf8`'s real 3D frustum sphere cull over the `r=5` tile grid at `bg_mgr + 20`), restoring the stock flag if the user switches back to Classic + 4:3.
  - Added 5 late-game indirect call targets (`0x0C05648A`, `0x0C056576`, `0x0C0565A4`, `0x0C0565BA`, `0x0C056884`) to `[functions] extra` in `game/berserk.toml` from a 67-minute player log.
