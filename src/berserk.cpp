// Sword of the Berserk: Guts' Rage (USA, T-36805N V1.000): port registration,
// guarded Hor+ widescreen + frustum cull expansion, 4:3-safe HUD rule, modern camera
// (Right-Stick / Mouse yaw & pitch + live Invert Y + zoom presets), camera-relative
// 360-degree movement with D-Pad analog parity, responsive run threshold, anti-skid
// turning, and WASD+Mouse preset.
// Verified addresses and RE notes: docs/GAME-INTERNALS.md, docs/findings/phase-04-camera.md.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "dream/render/input.h"
#include "dream/runtime/host_ext.h"
#include "dream/runtime/system.h"
#include "dreamcomp/hook.h"
#include "dreamcomp/port.h"
#include "dreamcomp/settings.h"

namespace {

// --- Widescreen & frustum cull constants (1ST_READ.BIN, docs/findings/phase-04-camera.md) ---
// _nj_screen_.ax (0x8C13F1C4) is set by njSetAspect (0x8C0B6760) to 1.0f (or 2.0f in low-res)
// at init/mode reset only. _nj_screen_.ay (0x8C13F1C8) stays untouched for clean Hor+ scaling.
constexpr std::uint32_t kNjScreenAxAddr = 0x8C13F1C4u;
constexpr std::uint32_t kFrustumHalfWAddr = 0x8C014D1Cu;  // 320.0f in 3D sphere horizontal cull
constexpr float kAspect4x3 = 4.0f / 3.0f;
constexpr float kMaxAspect = 32.0f / 9.0f;
constexpr float kFrustumHalfW4x3 = 320.0f;
constexpr std::uint32_t kBits1f = 0x3F800000u;    // 1.0f
constexpr std::uint32_t kBits2f = 0x40000000u;    // 2.0f
constexpr std::uint32_t kBits320f = 0x43A00000u;  // 320.0f

// --- Game state & camera globals (1ST_READ.BIN) ---
constexpr std::uint32_t kAppCtxPtrAddr = 0x8C11E8A0u;
constexpr std::uint32_t kCamMgrPtrAddr = 0x8C11E89Cu;
constexpr std::uint32_t kCamPathFlagAddr = 0x8C11E75Cu;   // 0=alt (0x8C020770), !=0=primary
constexpr std::uint32_t kPauseFlagAddr = 0x8C11EA90u;
constexpr std::uint32_t kSubPauseFlagAddr = 0x8C11E774u;
constexpr std::uint32_t kInputLock1Addr = 0x8C11E778u;
constexpr std::uint32_t kInputLock2Addr = 0x8C12EFF4u;

// app_ctx offsets
constexpr std::uint32_t kAppModeOff = 0x0CF4u;       // s16: 0 = gameplay
constexpr std::uint32_t kAppLiveGateOff = 0x0CC4u;   // u32: 2 = live gameplay
constexpr std::uint32_t kAppSubGateOff = 0x0CE8u;    // u32: 0 = active

// cam_mgr offsets (base = *(u32*)0x8C11E89C, size 0x180BC)
constexpr std::uint32_t kCamMgrNjsCamOff = 0x0018u;    // NJS_CAMERA* (eye px,py,pz)
constexpr std::uint32_t kCamMgrOverrideOff = 0x1809Cu; // float[3] non-zero in cutscene/fixed cam
constexpr std::uint32_t kCamMgrYawOff = 0x180A8u;      // s32 Ninja angle (65536 = 360 deg)

// Input manager & Maple peripheral constants (fn_0c04cf8a, 0x8C13E5A4)
constexpr std::uint32_t kInputMgrPtrAddr = 0x8C11E898u;
constexpr std::uint32_t kInputMgrPer0Off = 0x00B4u;
constexpr std::uint32_t kInputMgrDummyOff = 0x0080u;
constexpr std::uint32_t kPadPortAAddr = 0x8C13E5A4u;
constexpr std::uint32_t kPerOnOff = 0x08u;
constexpr std::uint32_t kPerX1Off = 0x1Cu;  // s16
constexpr std::uint32_t kPerY1Off = 0x1Eu;  // s16
constexpr std::uint32_t kDpadUp = 0x10u;
constexpr std::uint32_t kDpadDown = 0x20u;
constexpr std::uint32_t kDpadLeft = 0x40u;
constexpr std::uint32_t kDpadRight = 0x80u;
constexpr std::int16_t kDpadStickDeadzone = 16;
constexpr std::int16_t kDpadCardinal = 127;
constexpr std::int16_t kDpadDiagonal = 90;  // sqrt(90^2 + 90^2) ~= 127.3

// Player struct offsets (r4 = *(u32*)(app_ctx + 0xCB4))
constexpr std::uint32_t kAppPlayerPtrOff = 0x0CB4u;
constexpr std::uint32_t kPlayerYawOff = 12u;
constexpr std::uint32_t kPlayerModelOff = 0x58u;
constexpr std::uint32_t kPlayerLockMaskOff = 0x11Cu;  // Y lock-on/strafe (default 0x0200)
constexpr std::uint32_t kPlayerRunTimerOff = 316u;
constexpr std::uint32_t kModelPosOff = 0xE0u;

// Responsive run threshold pool constants: 98.0f (0x42C40000) -> 55.0f (0x425C0000)
constexpr std::uint32_t kRunThreshAddrs[3] = {0x8C02E398u, 0x8C02E818u, 0x8C02F898u};
constexpr std::uint32_t kBits98f = 0x42C40000u;
constexpr std::uint32_t kBits55f = 0x425C0000u;

// Stage background tile manager PVS flag (fn_0c0105c0 / fn_0c010ab4):
// *(u32*)(bg_mgr + 28) gates the pre-baked /BGVIEW/BG_xx.BIN occlusion bitmask (1 = cull).
// With free camera orbit or Hor+ widescreen, pre-baked cells hide visible walls/corridors;
// setting this flag to 0 falls back to fn_0c014bf8's real 3D frustum sphere cull.
constexpr std::uint32_t kBgMgrPvsFlagOff = 28u;

// Exact float constants from 1ST_READ.BIN (0x8C01F850/54, 0x8C02E5F4/F8, 0x8C02E730/34)
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kGameTwoPi = 6.283183574676514f;
constexpr float kRadToBams = 65536.0f / kGameTwoPi;
constexpr std::int32_t kTurnSkidBypassLimit = 24576;  // 135 deg in BAMS (keep >=135 deg brake-skid)
constexpr std::int32_t kStickTurnMinSq = 20 * 20;

// Persistent widescreen tracking so dynamic resizes and 4:3 toggles stay clean.
float g_target_aspect = kAspect4x3;
bool g_ax_wrote = false;
std::uint32_t g_ax_base_bits = kBits1f;
std::uint32_t g_ax_last_written_bits = 0u;
bool g_cull_wrote = false;
std::uint32_t g_cull_last_written_bits = 0u;

struct CameraState {
    bool enabled = true;
    bool vertical_camera = false;
    bool invert_y = false;
    float zoom_scale = 1.0f;
    bool synced_mouse_to_stick = false;
    bool last_mouse_to_stick = true;

    std::uint32_t vblank_counter = 0u;
    std::uint32_t aim_consumed_vb = 0u;
    std::uint32_t active_ttl = 0u;
    bool in_gameplay_tick = false;
    std::uint32_t last_cam_path = 0u;  // 1=primary, 2=alt, 3=stage, 4=smooth, 5=direct
    std::uint32_t last_cam_vb = 0u;
    std::uint32_t lookat_hits = 0u;
    std::uint32_t clamp_hits = 0u;

    // Accumulated user orbit offsets (reset when leaving gameplay).
    float yaw_offset_rad = 0.0f;
    float pitch_offset_rad = 0.0f;

    // Non-compounding snapshot/restore state for cam_mgr->cam_yaw (player-relative movement)
    // and NJS_CAMERA eye position (fn_0c0b4314).
    bool yaw_dirty = false;
    std::uint32_t yaw_cam_mgr = 0u;
    std::uint32_t saved_stock_yaw = 0u;

    bool eye_dirty = false;
    std::uint32_t eye_frame = 0u;
    std::uint32_t eye_cam_ptr = 0u;
    float saved_eye[3] = {0.0f, 0.0f, 0.0f};

    // Optional debug/automation env knobs (off by default).
    bool debug_log = false;
    bool test_overrides_loaded = false;
    float test_yaw_deg = 0.0f;
    float test_pitch_deg = 0.0f;
    float test_zoom = 0.0f;

    // Debug/verification telemetry & deterministic input script (only active via env vars).
    float last_eye[3] = {0.0f, 0.0f, 0.0f};
    float last_lookat[3] = {0.0f, 0.0f, 0.0f};
    float last_orig_eye[3] = {0.0f, 0.0f, 0.0f};
    std::int32_t last_render_yaw_bams = 0;
    std::uint32_t last_stock_yaw_bams = 0u;
    std::uint32_t last_player_state = 0u;
    std::uint32_t skid_state_hits = 0u;
    std::uint32_t turn_assist_hits = 0u;
    std::uint32_t dpad_inject_hits = 0u;
    std::uint32_t run_thresh_patched = 0u;
    std::uint32_t pvs_mgr = 0u;
    std::uint32_t saved_pvs_flag = 0u;
    std::uint32_t pvs_bypass_hits = 0u;
    struct TestInputSeg {
        std::uint32_t vb_start;
        std::uint32_t vb_end;
        std::int16_t sx;
        std::int16_t sy;
        std::uint32_t dpad;
    };
    std::vector<TestInputSeg> test_script;
};

CameraState g_cam;

std::uint32_t float_bits(float v) noexcept {
    std::uint32_t u = 0u;
    std::memcpy(&u, &v, sizeof(u));
    return u;
}

float bits_float(std::uint32_t u) noexcept {
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

bool is_valid_ram_ptr(std::uint32_t addr) noexcept {
    const std::uint32_t masked = addr & 0x1FFFFFFFu;
    return masked >= 0x0C000000u && masked <= 0x0CFFFF00u;
}

float parse_camera_zoom(const std::string& preset) noexcept {
    if (preset == "close")
        return 0.72f;
    if (preset == "far")
        return 1.32f;
    if (preset == "wide")
        return 1.65f;
    return 1.00f;
}

void sync_mouse_to_stick(bool independent_active) noexcept {
    auto& hc = dream::host::host_controls();
    if (!hc.set_mouse_to_stick)
        return;
    const bool want_stick = !independent_active;
    if (!g_cam.synced_mouse_to_stick || g_cam.last_mouse_to_stick != want_stick) {
        hc.set_mouse_to_stick(want_stick);
        g_cam.synced_mouse_to_stick = true;
        g_cam.last_mouse_to_stick = want_stick;
    }
}

void load_env_knobs() noexcept {
    if (g_cam.test_overrides_loaded)
        return;
    g_cam.test_overrides_loaded = true;
    const char* dbg = std::getenv("BERSERK_DEBUG_CAM");
    g_cam.debug_log = dbg != nullptr && dbg[0] != '\0' && dbg[0] != '0';
    if (const char* ty = std::getenv("BERSERK_TEST_YAW_DEG"))
        g_cam.test_yaw_deg = static_cast<float>(std::atof(ty));
    if (const char* tp = std::getenv("BERSERK_TEST_PITCH_DEG"))
        g_cam.test_pitch_deg = static_cast<float>(std::atof(tp));
    if (const char* tz = std::getenv("BERSERK_TEST_ZOOM"))
        g_cam.test_zoom = static_cast<float>(std::atof(tz));
    // Optional deterministic input script: "vb0:vb1:sx:sy:dpad_hex,..." (off by default).
    if (const char* sc = std::getenv("BERSERK_TEST_SCRIPT")) {
        const char* p = sc;
        while (*p != '\0') {
            unsigned long vb0 = 0, vb1 = 0, dpad = 0;
            long sx = 0, sy = 0;
            int consumed = 0;
            if (std::sscanf(p, "%lu:%lu:%ld:%ld:%lx%n", &vb0, &vb1, &sx, &sy, &dpad, &consumed) == 5 &&
                consumed > 0) {
                g_cam.test_script.push_back(CameraState::TestInputSeg{
                    static_cast<std::uint32_t>(vb0),
                    static_cast<std::uint32_t>(vb1),
                    static_cast<std::int16_t>(sx),
                    static_cast<std::int16_t>(sy),
                    static_cast<std::uint32_t>(dpad),
                });
                p += consumed;
            }
            while (*p != '\0' && *p != ',')
                ++p;
            if (*p == ',')
                ++p;
        }
    }
}

std::uint32_t resolve_port_a_per(dream::Memory& m) noexcept {
    const std::uint32_t input_mgr = m.read32(kInputMgrPtrAddr);
    if (is_valid_ram_ptr(input_mgr)) {
        if (m.read32(kInputLock1Addr) != 0u || m.read32(kInputLock2Addr) != 0u)
            return input_mgr + kInputMgrDummyOff;
        const std::uint32_t per0 = m.read32(input_mgr + kInputMgrPer0Off);
        if (is_valid_ram_ptr(per0))
            return per0;
    }
    return kPadPortAAddr;
}

void apply_run_threshold_patch(dream::Memory& m) noexcept {
    for (std::uint32_t addr : kRunThreshAddrs) {
        if (m.read32(addr) == kBits98f) {
            m.write32(addr, kBits55f);
            ++g_cam.run_thresh_patched;
        }
    }
}

bool is_gameplay_active(dream::Memory& m) noexcept {
    const std::uint32_t app = m.read32(kAppCtxPtrAddr);
    const std::uint32_t mgr = m.read32(kCamMgrPtrAddr);
    if (!is_valid_ram_ptr(app) || !is_valid_ram_ptr(mgr))
        return false;
    const std::int16_t mode = static_cast<std::int16_t>(m.read16(app + kAppModeOff));
    if (mode != 0)
        return false;
    if (m.read32(app + kAppLiveGateOff) != 2u || m.read32(app + kAppSubGateOff) != 0u)
        return false;
    if (m.read32(kPauseFlagAddr) != 0u || m.read32(kSubPauseFlagAddr) != 0u)
        return false;
    if (m.read32(kInputLock1Addr) != 0u || m.read32(kInputLock2Addr) != 0u)
        return false;
    const float ox = dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x00u);
    const float oy = dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x04u);
    const float oz = dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x08u);
    if (ox != 0.0f || oy != 0.0f || oz != 0.0f)
        return false;
    return true;
}

void restore_stock_yaw(dream::Memory& m) noexcept {
    if (!g_cam.yaw_dirty)
        return;
    if (is_valid_ram_ptr(g_cam.yaw_cam_mgr))
        m.write32(g_cam.yaw_cam_mgr + kCamMgrYawOff, g_cam.saved_stock_yaw);
    g_cam.yaw_dirty = false;
    g_cam.yaw_cam_mgr = 0u;
}

void restore_stock_eye(dream::Memory& m) noexcept {
    if (!g_cam.eye_dirty)
        return;
    if (is_valid_ram_ptr(g_cam.eye_cam_ptr)) {
        dreamcomp::write_f32(m, g_cam.eye_cam_ptr + 0x00u, g_cam.saved_eye[0]);
        dreamcomp::write_f32(m, g_cam.eye_cam_ptr + 0x04u, g_cam.saved_eye[1]);
        dreamcomp::write_f32(m, g_cam.eye_cam_ptr + 0x08u, g_cam.saved_eye[2]);
    }
    g_cam.eye_dirty = false;
}

void apply_ax_and_cull(dream::Memory& m, float aspect) noexcept {
    const float clamped = std::clamp(aspect, kAspect4x3, kMaxAspect);
    g_target_aspect = clamped;

    // 1. Guarded Hor+ scaling on _nj_screen_.ax (0x8C13F1C4).
    //    3-way guard accepts stock 1.0f, low-res 2.0f, or our own previous write.
    const std::uint32_t cur_ax = m.read32(kNjScreenAxAddr);
    if (cur_ax == kBits1f || cur_ax == kBits2f || (g_ax_wrote && cur_ax == g_ax_last_written_bits)) {
        if (cur_ax == kBits1f || cur_ax == kBits2f)
            g_ax_base_bits = cur_ax;
        const float base_ax = bits_float(g_ax_base_bits);
        const float want_ax = base_ax * (kAspect4x3 / clamped);
        const std::uint32_t want_bits = float_bits(want_ax);
        if (cur_ax != want_bits)
            m.write32(kNjScreenAxAddr, want_bits);
        g_ax_wrote = true;
        g_ax_last_written_bits = want_bits;
    }

    // 2. Guarded horizontal frustum cull expansion at 0x8C014D1C (320.0f at 4:3).
    //    Restores exactly 320.0f when aspect == 4:3; leaves 0x8C014D20 (240.0f) and
    //    0x8C014D18 (560.0f) untouched.
    const std::uint32_t cur_cull = m.read32(kFrustumHalfWAddr);
    if (cur_cull == kBits320f || (g_cull_wrote && cur_cull == g_cull_last_written_bits)) {
        const float want_cull = (clamped > kAspect4x3 + 0.001f)
                                    ? (kFrustumHalfW4x3 * (clamped / kAspect4x3))
                                    : kFrustumHalfW4x3;
        const std::uint32_t want_cull_bits = float_bits(want_cull);
        if (cur_cull != want_cull_bits)
            m.write32(kFrustumHalfWAddr, want_cull_bits);
        g_cull_wrote = true;
        g_cull_last_written_bits = want_cull_bits;
    }
}

void apply_widescreen(dream::System& sys, float aspect) {
    apply_ax_and_cull(sys.memory, aspect);
}

void consume_aim_for_tick(bool was_active) noexcept {
    if (g_cam.aim_consumed_vb == g_cam.vblank_counter)
        return;
    g_cam.aim_consumed_vb = g_cam.vblank_counter;
    auto& hc = dream::host::host_controls();
    if (!hc.consume_aim)
        return;
    const dream::host::AimInput aim = hc.consume_aim();
    if (!was_active)
        return;

    const float sens_norm =
        static_cast<float>(std::clamp(aim.mouse_sensitivity, 1, 100)) / 100.0f;
    float yaw_delta = 0.0f;
    float pitch_delta = 0.0f;

    // Verified visually on Stage 1 (widescreen_combat_blood vs cam_orbit_4000 vs cam_close_3800):
    // positive eff_yaw swings eye left around target (view turns right); negative swings eye right
    // (view turns left). So Mouse Right / Right-Stick Right must increase yaw_delta.
    if (aim.mouse_aim_active) {
        if (aim.mouse_dx != 0.0f)
            yaw_delta += aim.mouse_dx * (0.0012f + sens_norm * 0.0068f);
        if (aim.mouse_dy != 0.0f)
            pitch_delta += aim.mouse_dy * (0.0010f + sens_norm * 0.0055f);
    }
    if (aim.rstick_x != 0.0f) {
        const float rx = std::clamp(aim.rstick_x, -1.0f, 1.0f);
        yaw_delta += rx * (0.4f + 0.6f * std::fabs(rx)) * 0.055f;
    }
    if (aim.rstick_y != 0.0f) {
        const float ry = std::clamp(aim.rstick_y, -1.0f, 1.0f);
        pitch_delta += ry * (0.4f + 0.6f * std::fabs(ry)) * 0.045f;
    }

    if (yaw_delta != 0.0f) {
        g_cam.yaw_offset_rad += yaw_delta;
        while (g_cam.yaw_offset_rad > kTwoPi * 0.5f)
            g_cam.yaw_offset_rad -= kTwoPi;
        while (g_cam.yaw_offset_rad < -kTwoPi * 0.5f)
            g_cam.yaw_offset_rad += kTwoPi;
    }

    if (!g_cam.vertical_camera) {
        g_cam.pitch_offset_rad = 0.0f;
    } else if (pitch_delta != 0.0f) {
        if (g_cam.invert_y)
            pitch_delta = -pitch_delta;
        g_cam.pitch_offset_rad = std::clamp(g_cam.pitch_offset_rad + pitch_delta, -0.35f, 1.00f);
    }
}

void begin_cam_tick(dream::Memory& m, std::uint32_t path_id) noexcept {
    restore_stock_yaw(m);
    restore_stock_eye(m);
    g_cam.last_cam_path = path_id;
    g_cam.last_cam_vb = g_cam.vblank_counter;
    g_cam.in_gameplay_tick = g_cam.enabled && is_gameplay_active(m);
    if (g_cam.in_gameplay_tick) {
        const bool was_active = g_cam.active_ttl > 0u;
        g_cam.active_ttl = 4u;
        sync_mouse_to_stick(true);
        consume_aim_for_tick(was_active);
    }
}

void end_cam_tick(dream::Memory&) noexcept {
    // cam_mgr->cam_yaw (+0x180A8) is synced directly inside nj_cam_lookat from the exact
    // rendered (lookat - eye) vector, matching fn_0c01f67c's convention with zero sign inversion.
}

void on_port_start(dream::System& sys, dreamcomp::Settings& settings) {
    g_cam = CameraState{};
    g_ax_wrote = false;
    g_ax_base_bits = kBits1f;
    g_ax_last_written_bits = 0u;
    g_cull_wrote = false;
    g_cull_last_written_bits = 0u;
    load_env_knobs();
    apply_run_threshold_patch(sys.memory);
    g_cam.enabled = settings.get_bool("twin_stick_camera", true);
    g_cam.vertical_camera = settings.get_bool("vertical_camera", false);
    g_cam.invert_y = settings.get_bool("invert_y", false);
    g_cam.zoom_scale =
        (g_cam.test_zoom > 0.1f) ? g_cam.test_zoom : parse_camera_zoom(settings.get("camera_zoom", "default"));
    sync_mouse_to_stick(false);
}

void on_port_vblank(dream::System& sys, dreamcomp::Settings& settings) {
    ++g_cam.vblank_counter;
    // Unconditionally restore stock eye at the start of every vblank so no camera helper
    // can ever read a rotated eye across frame boundaries. Keep cam_yaw intact for player
    // movement until either active_ttl expires or a camera solver entrypoint restores it.
    restore_stock_eye(sys.memory);
    if (g_cam.run_thresh_patched < 3u)
        apply_run_threshold_patch(sys.memory);
    g_cam.enabled = settings.get_bool("twin_stick_camera", true);
    g_cam.vertical_camera = settings.get_bool("vertical_camera", false);
    if (!g_cam.vertical_camera && g_cam.test_pitch_deg == 0.0f)
        g_cam.pitch_offset_rad = 0.0f;
    g_cam.invert_y = settings.get_bool("invert_y", false);
    g_cam.zoom_scale =
        (g_cam.test_zoom > 0.1f) ? g_cam.test_zoom : parse_camera_zoom(settings.get("camera_zoom", "default"));

    if (g_cam.active_ttl > 0u) {
        --g_cam.active_ttl;
        if (g_cam.active_ttl == 0u) {
            restore_stock_yaw(sys.memory);
            restore_stock_eye(sys.memory);
            g_cam.yaw_offset_rad = 0.0f;
            g_cam.pitch_offset_rad = 0.0f;
        }
    }
    sync_mouse_to_stick(g_cam.enabled && g_cam.active_ttl > 0u);

    // Optional per-frame telemetry strictly gated behind BERSERK_DEBUG_CAM.
    if (g_cam.debug_log) {
        auto& m = sys.memory;
        const std::uint32_t mgr = m.read32(kCamMgrPtrAddr);
        const std::uint32_t app = m.read32(kAppCtxPtrAddr);
        const std::uint32_t per = resolve_port_a_per(m);
        bool in_test_win = false;
        for (const auto& seg : g_cam.test_script) {
            if (g_cam.vblank_counter + 2u >= seg.vb_start && g_cam.vblank_counter <= seg.vb_end + 4u)
                in_test_win = true;
        }

        if (is_gameplay_active(m) && g_cam.vblank_counter >= 2700u &&
            (in_test_win || (g_cam.vblank_counter % 60u == 0u))) {
            const std::uint32_t player = is_valid_ram_ptr(app) ? m.read32(app + kAppPlayerPtrOff) : 0u;
            const std::uint32_t pmodel =
                is_valid_ram_ptr(player) ? m.read32(player + kPlayerModelOff) : 0u;
            const float px = is_valid_ram_ptr(pmodel) ? dreamcomp::read_f32(m, pmodel + kModelPosOff) : 0.0f;
            const float py =
                is_valid_ram_ptr(pmodel) ? dreamcomp::read_f32(m, pmodel + kModelPosOff + 4u) : 0.0f;
            const float pz =
                is_valid_ram_ptr(pmodel) ? dreamcomp::read_f32(m, pmodel + kModelPosOff + 8u) : 0.0f;
            const std::int32_t pyaw =
                is_valid_ram_ptr(player) ? static_cast<std::int32_t>(m.read32(player + kPlayerYawOff)) : 0;
            const std::uint32_t run_t =
                is_valid_ram_ptr(player) ? m.read32(player + kPlayerRunTimerOff) : 0u;
            const std::int32_t cyaw =
                is_valid_ram_ptr(mgr) ? static_cast<std::int32_t>(m.read32(mgr + kCamMgrYawOff)) : 0;
            const std::int16_t x1 =
                is_valid_ram_ptr(per) ? static_cast<std::int16_t>(m.read16(per + kPerX1Off)) : 0;
            const std::int16_t y1 =
                is_valid_ram_ptr(per) ? static_cast<std::int16_t>(m.read16(per + kPerY1Off)) : 0;
            const std::uint32_t on = is_valid_ram_ptr(per) ? m.read32(per + kPerOnOff) : 0u;
            std::fprintf(
                stderr,
                "[dir-diag] vb=%u st=%u skid=%u ta=%u dp=%u on=%05x x1=%d y1=%d "
                "eye=(%.1f,%.1f,%.1f) look=(%.1f,%.1f,%.1f) ryaw=%d syaw=%d cyaw=%d "
                "ppos=(%.2f,%.2f,%.2f) pyaw=%d rt=%u\n",
                g_cam.vblank_counter, g_cam.last_player_state, g_cam.skid_state_hits,
                g_cam.turn_assist_hits, g_cam.dpad_inject_hits, on, static_cast<int>(x1),
                static_cast<int>(y1), g_cam.last_eye[0], g_cam.last_eye[1], g_cam.last_eye[2],
                g_cam.last_lookat[0], g_cam.last_lookat[1], g_cam.last_lookat[2],
                g_cam.last_render_yaw_bams, static_cast<std::int32_t>(g_cam.last_stock_yaw_bams),
                cyaw, px, py, pz, pyaw, run_t);
        }
    }

    if (g_cam.debug_log && (g_cam.vblank_counter % 120u) == 0u) {
        auto& m = sys.memory;
        const std::uint32_t app = m.read32(kAppCtxPtrAddr);
        const std::uint32_t mgr = m.read32(kCamMgrPtrAddr);
        const std::uint32_t path_flag = m.read32(kCamPathFlagAddr);
        const std::int32_t mode =
            is_valid_ram_ptr(app) ? static_cast<std::int16_t>(m.read16(app + kAppModeOff)) : -1;
        const std::uint32_t gate = is_valid_ram_ptr(app) ? m.read32(app + kAppLiveGateOff) : 0u;
        const std::uint32_t sub = is_valid_ram_ptr(app) ? m.read32(app + kAppSubGateOff) : 0u;
        const std::uint32_t pause = m.read32(kPauseFlagAddr);
        const std::uint32_t spause = m.read32(kSubPauseFlagAddr);
        const std::uint32_t lk1 = m.read32(kInputLock1Addr);
        const std::uint32_t lk2 = m.read32(kInputLock2Addr);
        const float ox = is_valid_ram_ptr(mgr) ? dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x00u) : 0.0f;
        const float oy = is_valid_ram_ptr(mgr) ? dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x04u) : 0.0f;
        const float oz = is_valid_ram_ptr(mgr) ? dreamcomp::read_f32(m, mgr + kCamMgrOverrideOff + 0x08u) : 0.0f;
        const float ax = dreamcomp::read_f32(m, kNjScreenAxAddr);
        const float cull = dreamcomp::read_f32(m, kFrustumHalfWAddr);
        std::fprintf(stderr,
                     "[berserk-dbg] vb=%u en=%u gp=%u mode=%d gate=%u/%u p=%u sp=%u lk=%u/%u "
                     "ov=%.1f,%.1f,%.1f e75c=%u path=%u@%u act=%u ch=%u lh=%u pvs=%u "
                     "ax=%.4f cull=%.2f\n",
                     g_cam.vblank_counter, g_cam.enabled ? 1u : 0u,
                     is_gameplay_active(m) ? 1u : 0u, mode, gate, sub, pause, spause, lk1, lk2,
                     ox, oy, oz, path_flag, g_cam.last_cam_path, g_cam.last_cam_vb,
                     g_cam.active_ttl > 0u ? 1u : 0u, g_cam.clamp_hits, g_cam.lookat_hits,
                     g_cam.pvs_bypass_hits, ax, cull);
    }
}

dream::render::DeviceBindings berserk_wasd_mouse_preset() {
    using dream::render::BindSource;
    using dream::render::Binding;
    using dream::render::PadControl;

    dream::render::DeviceBindings d;
    auto key = [](const char* name) { return Binding{BindSource::Key, name, 1}; };
    auto mouse = [](const char* name) { return Binding{BindSource::MouseButton, name, 1}; };

    d[PadControl::StickUp] = key("W");
    d.slot(PadControl::StickUp, 1) = key("Up");
    d[PadControl::StickDown] = key("S");
    d.slot(PadControl::StickDown, 1) = key("Down");
    d[PadControl::StickLeft] = key("A");
    d.slot(PadControl::StickLeft, 1) = key("Left");
    d[PadControl::StickRight] = key("D");
    d.slot(PadControl::StickRight, 1) = key("Right");

    d[PadControl::Up] = key("Up");
    d[PadControl::Down] = key("Down");
    d[PadControl::Left] = key("Left");
    d[PadControl::Right] = key("Right");

    // Default 6-slot table (0x8C11E9D8..0x8C11E9EC): X/A attack pair, Y guard/lock toggle,
    // B secondary, L/R triggers. Each mouse button maps to exactly one Dreamcast control.
    d[PadControl::X] = mouse("left");
    d[PadControl::A] = mouse("right");
    d[PadControl::B] = key("Space");
    d[PadControl::Y] = key("Left Shift");
    d[PadControl::LeftTrigger] = key("Q");
    d[PadControl::RightTrigger] = key("E");
    d[PadControl::Start] = key("Return");
    return d;
}

const dreamcomp::PortInfo kInfo = [] {
    dreamcomp::PortInfo p;
    p.id = "berserk";
    p.title = "Sword of the Berserk: Guts' Rage";
    p.players = 1;
    p.show_mods = false;
    p.independent_aim = true;
    p.vertical_camera_option = true;
    p.camera_zoom = true;
    p.unlock_all_characters = false;
    p.default_fps = "60";  // Locked native 30 FPS gameplay / 60 Hz FMV (no forced interpolation)
    p.wasd_mouse_preset = &berserk_wasd_mouse_preset;

    p.widescreen = &apply_widescreen;
    p.widescreen_anamorphic = true;
    p.max_aspect = kMaxAspect;

    // Measured from Stage 2A TA dumps (combat_4134.000, pause_3134, combat_blood_6634):
    // - 3D world + blood particles sit at 1/w <= 0.0005.
    // - 2D HUD HP/Rage bar fills sit at z = 0.9091 (col_type = 0, single quad each).
    // - 2D HUD frame & sub-weapon icons sit at z = 0.9174 (col_type = 2 intensity).
    // - Pause dim quad sits at z = 0.9804 (width = 640, left full-width by full_width = 600).
    // - Pause text sits at z = 0.9901 (col_type = 2); ammo digits sit at z = 1.0000.
    // packed_polygons_only MUST be false so col_type == 2 HUD frame & pause text stay centred.
    p.hud.enabled = true;
    p.hud.min_shared = 2;
    p.hud.overlay_z = 0.5f;
    p.hud.full_width = 600.0f;
    p.hud.polygons = true;
    p.hud.polygon_min_z = 0.5f;
    p.hud.packed_polygons_only = false;
    p.hud.backdrop_cover = 0.6f;
    p.hud.allow_edges = false;

    p.on_start = &on_port_start;
    p.on_vblank = &on_port_vblank;
    return p;
}();

dreamcomp::RegisterPort g_register(kInfo);

}  // namespace

DC_HOOK_ENTRY(bg_render) {
    // fn_0c010ab4(bg_mgr [r4]): stage static background tile renderer.
    // Bypass pre-baked /BGVIEW/BG_xx.BIN PVS bitmask when free camera orbit or Hor+ widescreen
    // is active; restore the stock flag cleanly if the player returns to Classic + 4:3.
    const std::uint32_t bg_mgr = c.r[4];
    if (!is_valid_ram_ptr(bg_mgr))
        return false;
    if (g_cam.enabled || g_target_aspect > kAspect4x3 + 0.001f) {
        const std::uint32_t cur = m.read32(bg_mgr + kBgMgrPvsFlagOff);
        if (cur != 0u) {
            g_cam.pvs_mgr = bg_mgr;
            g_cam.saved_pvs_flag = cur;
            m.write32(bg_mgr + kBgMgrPvsFlagOff, 0u);
        }
        ++g_cam.pvs_bypass_hits;
    } else if (g_cam.pvs_mgr == bg_mgr && g_cam.saved_pvs_flag != 0u) {
        m.write32(bg_mgr + kBgMgrPvsFlagOff, g_cam.saved_pvs_flag);
        g_cam.saved_pvs_flag = 0u;
    }
    return false;
}

DC_HOOK_EXIT(nj_set_aspect) {
    apply_ax_and_cull(m, g_target_aspect);
}

DC_HOOK_ENTRY(cam_update_primary) {
    begin_cam_tick(m, 1u);
    return false;
}

DC_HOOK_EXIT(cam_update_primary) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(cam_update_alt) {
    begin_cam_tick(m, 2u);
    return false;
}

DC_HOOK_EXIT(cam_update_alt) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(cam_update_stage) {
    begin_cam_tick(m, 3u);
    return false;
}

DC_HOOK_EXIT(cam_update_stage) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(cam_update_smooth) {
    begin_cam_tick(m, 4u);
    return false;
}

DC_HOOK_EXIT(cam_update_smooth) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(cam_update_direct) {
    begin_cam_tick(m, 5u);
    return false;
}

DC_HOOK_EXIT(cam_update_direct) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(cam_recompute_angles) {
    restore_stock_yaw(m);
    restore_stock_eye(m);
    return false;
}

DC_HOOK_ENTRY(cam_post_clamp) {
    // 0x8C020F68 runs unconditionally after cam_update_primary/alt on every gameplay frame
    // and may add shake Y to *(cam_mgr + 0x18)[1] before re-submitting via fn_0c0b4314.
    // Drive aim consumption & stock-eye restore here so alternate camera paths (where
    // cam_update_alt runs infrequently) still update mouse/rstick aim every frame.
    ++g_cam.clamp_hits;
    restore_stock_yaw(m);
    restore_stock_eye(m);
    g_cam.in_gameplay_tick = g_cam.enabled && is_gameplay_active(m);
    if (g_cam.in_gameplay_tick) {
        const bool was_active = g_cam.active_ttl > 0u;
        g_cam.active_ttl = 4u;
        sync_mouse_to_stick(true);
        consume_aim_for_tick(was_active);
    }
    return false;
}

DC_HOOK_EXIT(cam_post_clamp) {
    end_cam_tick(m);
}

DC_HOOK_ENTRY(nj_cam_lookat) {
    // fn_0c0b4314(NJS_CAMERA* cam [r4], float tx [fr4], float ty [fr5], float tz [fr6])
    if (!g_cam.enabled || !is_gameplay_active(m))
        return false;

    const std::uint32_t cam_ptr = c.r[4];
    const std::uint32_t mgr = m.read32(kCamMgrPtrAddr);
    if (!is_valid_ram_ptr(cam_ptr) || !is_valid_ram_ptr(mgr))
        return false;
    const std::uint32_t mgr_cam = m.read32(mgr + kCamMgrNjsCamOff);
    if ((cam_ptr & 0x1FFFFFFFu) != (mgr_cam & 0x1FFFFFFFu))
        return false;

    const float eff_yaw = g_cam.yaw_offset_rad + (g_cam.test_yaw_deg * (kTwoPi / 360.0f));
    const float eff_pitch =
        std::clamp(g_cam.pitch_offset_rad + (g_cam.test_pitch_deg * (kTwoPi / 360.0f)), -0.35f, 1.00f);
    const float eff_zoom = g_cam.zoom_scale;

    if (g_cam.debug_log) {
        const float ex0 = dreamcomp::read_f32(m, cam_ptr + 0x00u);
        const float ey0 = dreamcomp::read_f32(m, cam_ptr + 0x04u);
        const float ez0 = dreamcomp::read_f32(m, cam_ptr + 0x08u);
        g_cam.last_orig_eye[0] = ex0;
        g_cam.last_orig_eye[1] = ey0;
        g_cam.last_orig_eye[2] = ez0;
        g_cam.last_eye[0] = ex0;
        g_cam.last_eye[1] = ey0;
        g_cam.last_eye[2] = ez0;
        g_cam.last_lookat[0] = c.fr[4];
        g_cam.last_lookat[1] = c.fr[5];
        g_cam.last_lookat[2] = c.fr[6];
        g_cam.last_stock_yaw_bams = m.read32(mgr + kCamMgrYawOff);
        g_cam.last_render_yaw_bams = static_cast<std::int32_t>(
            std::lround(std::atan2(c.fr[4] - ex0, c.fr[6] - ez0) * kRadToBams));
    }

    if (std::fabs(eff_yaw) < 1e-5f && std::fabs(eff_pitch) < 1e-5f &&
        std::fabs(eff_zoom - 1.0f) < 1e-4f) {
        return false;
    }
    ++g_cam.lookat_hits;

    // Never double-transform if fn_0c0b4314 fires more than once on the same vblank.
    if (g_cam.eye_dirty && g_cam.eye_frame == g_cam.vblank_counter &&
        (g_cam.eye_cam_ptr & 0x1FFFFFFFu) == (cam_ptr & 0x1FFFFFFFu)) {
        restore_stock_eye(m);
    }

    const float ex = dreamcomp::read_f32(m, cam_ptr + 0x00u);
    const float ey = dreamcomp::read_f32(m, cam_ptr + 0x04u);
    const float ez = dreamcomp::read_f32(m, cam_ptr + 0x08u);
    const float lx = c.fr[4];
    const float ly = c.fr[5];
    const float lz = c.fr[6];

    const float dx = ex - lx;
    const float dy = ey - ly;
    const float dz = ez - lz;
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!(dist > 1.0f && dist < 50000.0f))
        return false;

    g_cam.eye_dirty = true;
    g_cam.eye_frame = g_cam.vblank_counter;
    g_cam.eye_cam_ptr = cam_ptr;
    g_cam.saved_eye[0] = ex;
    g_cam.saved_eye[1] = ey;
    g_cam.saved_eye[2] = ez;

    // 1. Horizontal orbit yaw around look-at target (Y-up).
    const float cy = std::cos(eff_yaw);
    const float sy = std::sin(eff_yaw);
    const float rx = dx * cy - dz * sy;
    const float rz = dx * sy + dz * cy;

    // 2. Elevation pitch around horizontal right axis + zoom scaling.
    const float horiz = std::sqrt(rx * rx + rz * rz);
    const float base_pitch = std::atan2(dy, std::max(horiz, 0.001f));
    const float new_pitch = std::clamp(base_pitch + eff_pitch, -0.20f, 1.25f);
    const float new_dist = dist * eff_zoom;
    const float new_horiz = new_dist * std::cos(new_pitch);
    const float scale_xz = (horiz > 0.001f) ? (new_horiz / horiz) : 1.0f;

    const float nx = lx + rx * scale_xz;
    const float ny = ly + new_dist * std::sin(new_pitch);
    const float nz = lz + rz * scale_xz;

    dreamcomp::write_f32(m, cam_ptr + 0x00u, nx);
    dreamcomp::write_f32(m, cam_ptr + 0x04u, ny);
    dreamcomp::write_f32(m, cam_ptr + 0x08u, nz);

    // Fix 1: Exact rendered cam_yaw sync using fn_0c01f67c's verified convention:
    //   cam_yaw = atan2(lookat.x - eye.x, lookat.z - eye.z) * 65536 / (2*pi).
    // Snapshot stock yaw once per camera tick; restore happens in begin_cam_tick /
    // cam_post_clamp@entry so stock smoothing never compounds or drifts.
    const std::int32_t render_yaw_bams =
        static_cast<std::int32_t>(std::lround(std::atan2(lx - nx, lz - nz) * kRadToBams));
    if (std::fabs(eff_yaw) > 1e-5f) {
        if (!g_cam.yaw_dirty) {
            g_cam.yaw_dirty = true;
            g_cam.yaw_cam_mgr = mgr;
            g_cam.saved_stock_yaw = m.read32(mgr + kCamMgrYawOff);
        }
        m.write32(mgr + kCamMgrYawOff, static_cast<std::uint32_t>(render_yaw_bams));
    }

    if (g_cam.debug_log) {
        g_cam.last_eye[0] = nx;
        g_cam.last_eye[1] = ny;
        g_cam.last_eye[2] = nz;
        g_cam.last_render_yaw_bams = render_yaw_bams;
    }
    return false;
}

DC_HOOK_ENTRY(cam_view_commit) {
    return false;
}

DC_HOOK_EXIT(cam_view_commit) {
    // Keep eye intact until next camera tick / vblank restore in case multiple render passes
    // call fn_0c0af668 on the same frame.
}

DC_HOOK_EXIT(input_poll) {
    // Optional deterministic test input script (strictly off unless BERSERK_TEST_SCRIPT is set).
    if (!g_cam.test_script.empty()) {
        const std::uint32_t per = resolve_port_a_per(m);
        if (is_valid_ram_ptr(per)) {
            for (const auto& seg : g_cam.test_script) {
                if (g_cam.vblank_counter >= seg.vb_start && g_cam.vblank_counter < seg.vb_end) {
                    if (seg.sx != 0 || seg.sy != 0) {
                        m.write16(per + kPerX1Off, static_cast<std::uint16_t>(seg.sx));
                        m.write16(per + kPerY1Off, static_cast<std::uint16_t>(seg.sy));
                    }
                    if (seg.dpad != 0u)
                        m.write32(per + kPerOnOff, m.read32(per + kPerOnOff) | seg.dpad);
                    break;
                }
            }
        }
    }

    // Fix 2: D-Pad -> Analog injection during active gameplay only (menus keep raw D-Pad).
    // Verified Maple bitmasks from fn_0c04cf8a: Up=0x10, Down=0x20, Left=0x40, Right=0x80.
    if (!is_gameplay_active(m))
        return;

    const std::uint32_t per = resolve_port_a_per(m);
    if (!is_valid_ram_ptr(per))
        return;

    const std::int16_t x1 = static_cast<std::int16_t>(m.read16(per + kPerX1Off));
    const std::int16_t y1 = static_cast<std::int16_t>(m.read16(per + kPerY1Off));
    if (std::abs(static_cast<int>(x1)) > kDpadStickDeadzone ||
        std::abs(static_cast<int>(y1)) > kDpadStickDeadzone) {
        return;
    }

    const std::uint32_t on = m.read32(per + kPerOnOff);
    const int dx = ((on & kDpadRight) ? 1 : 0) - ((on & kDpadLeft) ? 1 : 0);
    const int dy = ((on & kDpadDown) ? 1 : 0) - ((on & kDpadUp) ? 1 : 0);
    if (dx == 0 && dy == 0)
        return;

    const std::int16_t mag = (dx != 0 && dy != 0) ? kDpadDiagonal : kDpadCardinal;
    m.write16(per + kPerX1Off, static_cast<std::uint16_t>(static_cast<std::int16_t>(dx * mag)));
    m.write16(per + kPerY1Off, static_cast<std::uint16_t>(static_cast<std::int16_t>(dy * mag)));
    ++g_cam.dpad_inject_hits;
}

DC_HOOK_ENTRY(player_move_tick) {
    // fn_0c02e64c(player [r4], state [r5])
    const std::uint32_t state = c.r[5];
    g_cam.last_player_state = state;
    if (state == 16u || state == 66u)
        ++g_cam.skid_state_hits;

    // Fix 4: Fluid 360-degree turning without 45-degree skid-stop freeze (states 1, 15, 51, 65).
    // Preserves player+316 (run_timer) for running attacks and keeps >=135 deg brake-skid.
    if (!g_cam.enabled || !is_gameplay_active(m))
        return false;
    if (state != 1u && state != 15u && state != 51u && state != 65u)
        return false;

    const std::uint32_t player = c.r[4];
    const std::uint32_t mgr = m.read32(kCamMgrPtrAddr);
    if (!is_valid_ram_ptr(player) || !is_valid_ram_ptr(mgr))
        return false;

    const std::uint32_t per = resolve_port_a_per(m);
    if (!is_valid_ram_ptr(per))
        return false;

    // Do not bypass turning rules while holding Y lock-on / strafe stance (player + 0x11C).
    const std::uint32_t on = m.read32(per + kPerOnOff);
    const std::uint32_t lock_mask = m.read32(player + kPlayerLockMaskOff);
    if ((on & lock_mask) != 0u)
        return false;

    const std::int32_t x1 = static_cast<std::int16_t>(m.read16(per + kPerX1Off));
    const std::int32_t y1 = static_cast<std::int16_t>(m.read16(per + kPerY1Off));
    if (x1 * x1 + y1 * y1 <= kStickTurnMinSq)
        return false;

    // Exact heading formula from 0x8C02E6E0..0x8C02E6FE:
    //   desired_yaw = ftrc(atan2(x1, y1) * 65536 / 6.28318357f) + cam_yaw + 0x8000.
    const std::int32_t cam_yaw = static_cast<std::int32_t>(m.read32(mgr + kCamMgrYawOff));
    const float stick_rad = std::atan2(static_cast<float>(x1), static_cast<float>(y1));
    const std::int32_t stick_bams = static_cast<std::int32_t>(stick_rad * kRadToBams);
    const std::int32_t desired_yaw = stick_bams + cam_yaw + 0x8000;
    const std::int32_t cur_yaw = static_cast<std::int32_t>(m.read32(player + kPlayerYawOff));
    const std::int32_t diff =
        static_cast<std::int32_t>(static_cast<std::int16_t>(desired_yaw - cur_yaw));
    const std::int32_t abs_diff = (diff < 0) ? -diff : diff;

    if (abs_diff >= 8192 && abs_diff < kTurnSkidBypassLimit) {
        m.write32(player + kPlayerYawOff, static_cast<std::uint32_t>(desired_yaw));
        ++g_cam.turn_assist_hits;
    }
    return false;
}
