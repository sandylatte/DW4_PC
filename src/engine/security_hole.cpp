#include "dw4/engine/security_hole.hpp"

#include "dw4/engine/managers.hpp"
#include "dw4/engine/lobby_travel.hpp"
#include "dw4/engine/play_rule.hpp"

#include <algorithm>

namespace dw4::engine::hole {
namespace {

bool inside(const MatCtrlManager::MatBox& box, const Mat4& m) {
    return m(3, 0) >= box.min.x && m(3, 0) <= box.max.x && m(3, 1) >= box.min.y &&
           m(3, 1) <= box.max.y && m(3, 2) >= box.min.z && m(3, 2) <= box.max.z;
}

} // namespace

bool lobby_available(Engine& engine) {
    return engine.lobby_rule(play_rule::kLobbyDigivolve) && travel::part_of(engine.stage_name()) &&
           !engine.online_shared() && !engine.loading() && !engine.pending_stage() &&
           !engine.flag_on(1) && !engine.flag_on(409);
}

bool on_pad(const Engine& engine, int slot) {
    if (engine.vault().active) return false; // (its way back would lead to the story's floor)
    if (!(engine.play_rules() & play_rule::kHoleServices) || slot < 0 || slot >= 4 || engine.loading() || engine.pending_stage()) return false;
    const auto* sys = engine.get<GameSystem>();
    const auto* models = engine.get<ModelCtrlManager>();
    const auto* mats = engine.get<MatCtrlManager>();
    if (!sys || !models || !mats) return false;
    const auto& p = sys->players[std::size_t(slot)];
    const auto* actor = models->player(slot);
    if (!p.joined || p.hp <= 0 || !actor || !actor->generated || !actor->node || !actor->on_ground) return false;
    if (engine.online().enabled && (!(engine.online().present & (1u << slot)) || (engine.online().leaving & (1u << slot)))) return false;
    for (const auto& box : mats->mat_boxes()) {
        if (!inside(box, actor->node->matrix)) continue;
        const auto script = box.name + ".lua";
        // The two tutorial fields inline the helper. Their gate and the
        // regular funcSecurityGate mats share the very same switch model.
        if (!engine.script_mentions(script, "funcSecurityGate") &&
            !(engine.script_mentions(script, "g_security") && engine.script_mentions(script, "SQ_SWON"))) continue;
        for (const auto& gate : models->rams()) {
            if (gate->info_name != "g_security" || !gate->generated || !gate->node || !inside(box, gate->node->matrix)) continue;
            // POWERON selects OFF (powered but empty) and the last member
            // stepping on selects ON. DEF is unpowered. The group-wide
            // Gate Disk flag would wrongly require the entire party here.
            const auto label = gate->labels.find("SQ_WAIT");
            if (gate->seq_name != "SQ_POWEROF" && label != gate->labels.end() &&
                (label->second == "OFF" || label->second == "ON")) return true;
        }
    }
    return false;
}

bool offered(Engine& engine, int slot) {
    if (!on_pad(engine, slot) || engine.demo().running_unscoped() || engine.own_scene_running(slot)) return false;
    const auto* windows = engine.get<SubWindowManager>();
    const auto* actor = engine.get<ModelCtrlManager>()->player(slot);
    if (!windows || windows->shared_window_open() || windows->own_window_open(slot) || !actor->control_enabled ||
        actor->panel_open || (actor->seq_name != "SQ_WAIT" && actor->seq_name != "SQ_WALK")) return false;
    if (!engine.scenes_scoped())
        for (const auto& other : engine.get<ModelCtrlManager>()->rams())
            if (other->is_player && other->generated && other->panel_open) return false;
    return engine.messenger().count("SUBWND", std::nullopt, -1) != 0;
}

bool press(Engine& engine, int slot) {
    if (!offered(engine, slot)) return false;
    Packet window;
    window.ints.push_back(slot);
    window.strings.emplace_back(kProgramName);
    engine.messenger().send(engine, "SUBWND", std::nullopt, 0, "GENERATE", window);
    const auto* windows = engine.get<SubWindowManager>();
    return windows->shared_window_open() || windows->own_window_open(slot);
}

bool can_save(const Engine& engine, int slot) {
    const auto* sys = engine.get<GameSystem>();
    if (!sys || slot < 0 || slot >= 4 || engine.online().enabled || !engine.gate_way_back()) return false;
    const auto& disks = sys->players[std::size_t(slot)].disks;
    return std::any_of(disks.begin(), disks.end(), [](const auto& disk) { return disk.record == kGateDisk && disk.count > 0; });
}

void heal_and_save(Engine& engine, int slot) {
    auto* sys = engine.get<GameSystem>();
    if (!sys || !on_pad(engine, slot) || !can_save(engine, slot) || engine.demo().running()) return;
    if (!engine.party_together(slot)) return engine.report_party_apart(slot);
    const auto back = *engine.gate_way_back();
    --sys->players[std::size_t(slot)].disk_count(kGateDisk);
    for (int s = 0; s < 4; ++s) {
        const auto& p = sys->players[std::size_t(s)];
        if (!p.joined) continue;
        sys->change_hp(engine, s, p.max_hp);
        sys->change_mp(engine, s, p.max_mp);
    }
    // The gate's own way back (SYSsetGateStage), as the Gate Disk sets it.
    sys->gate_stage_name = back.first;
    sys->gate_stage_no = back.second;
    Packet packet;
    for (const char* category : {"PLAYER", "ENEMY"}) engine.messenger().send(engine, category, std::nullopt, -1, "OFCTRL", packet);
    engine.messenger().send(engine, "PLAYER", std::nullopt, -1, "ALLCLEARSTATUS", packet);
    engine.lobby_depart("stagIS12", kSavePoint);
}

bool saving(const Engine& engine) {
    if (engine.online().enabled) return false;
    const auto* points = engine.get<PlayerPointManager>();
    const auto* sys = engine.get<GameSystem>();
    return points && points->point_no() == kSavePoint && sys && sys->gate_stage_name && !sys->gate_stage_name->empty() &&
           *sys->gate_stage_name != "GateOff";
}

void heal_all(Engine& engine) {
    if (auto* sys = engine.get<GameSystem>())
        for (auto& p : sys->players)
            if (p.joined) {
                p.hp = p.max_hp;
                p.mp = p.max_mp;
            }
}

std::string leave_save_room(Engine& engine) {
    auto* sys = engine.get<GameSystem>();
    const std::string stage = *sys->gate_stage_name;
    Packet point;
    point.ints.push_back(sys->gate_stage_no);
    engine.messenger().send(engine, "PLAYERPOINT", std::nullopt, -1, "SETGENERATEPOS", point);
    // Used up, as the lobby's gate does (gateclear.lua).
    sys->gate_stage_name = "GateOff";
    sys->gate_stage_no = -1;
    return stage;
}

} // namespace dw4::engine::hole
