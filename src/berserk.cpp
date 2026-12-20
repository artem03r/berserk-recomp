// Sword of the Berserk: Guts' Rage (USA, T-36805N V1.000): initial port registration
// and minimal stubs for dreamcomp.
#include "dreamcomp/port.h"

namespace {

void on_port_start(dream::System& /*sys*/, dreamcomp::Settings& /*settings*/) {}

void on_port_vblank(dream::System& /*sys*/, dreamcomp::Settings& /*settings*/) {}

const dreamcomp::PortInfo kInfo = [] {
    dreamcomp::PortInfo p;
    p.id = "berserk";
    p.title = "Sword of the Berserk: Guts' Rage";
    p.players = 1;
    p.show_mods = false;

    p.widescreen_anamorphic = true;
    p.max_aspect = 32.0f / 9.0f;

    p.hud.enabled = true;
    p.hud.allow_edges = false;

    p.on_start = &on_port_start;
    p.on_vblank = &on_port_vblank;
    return p;
}();

dreamcomp::RegisterPort g_register(kInfo);

}  // namespace
