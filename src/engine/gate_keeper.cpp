#include "dw4/engine/gate_keeper.hpp"

#include "keeper_talk.hpp"
#include "dw4/engine/engine.hpp"
#include "dw4/engine/lobby_travel.hpp"
#include "dw4/engine/managers.hpp"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace dw4::engine::gate_keeper {
namespace {
using keeper::living;

bool here(const Engine& engine) { return !engine.online().enabled && travel::part_of(engine.stage_name()) == travel::Part::terminal; }

} // namespace

bool stands(const Engine& engine) {
    return here(engine) && living(engine, kModel, kIndex);
}

void place(Engine& engine) {
    if (!here(engine) || stands(engine)) return;
    Packet packet;
    packet.vectors = {kPosition, Vec3f{0, kYaw, 0}};
    engine.messenger().send(engine, "MODELCTRL", kModel, kIndex, "GENERATE", packet);
}

bool talk(Engine& engine, std::string_view script, int player) {
    if (script != std::string(kModel) + "_" + std::to_string(kIndex) + ".lua" || !stands(engine)) return false;
    keeper::Talk t{kModel, kIndex, std::clamp(player, 0, 3)};
    t.open(living(engine, "i_bgclear", 0));
    if (!engine.party_together(t.player)) {
        engine.report_party_apart(t.player);
        t.say(keeper::kApart);
        t.close();
        engine.demo().start(std::move(t.work));
        return true;
    }
    // The Save Keeper's own words of the Central Area, which this stage's
    // text does not hold.
    t.say("Good work. Will you save your\nGame Data up to this point?");
    t.choose("View Save Keeper Menu.", "Exit Save Keeper.");
    t.when(0);
    t.put_away();
    t.to_stage("stagIS12", travel::kFirstPoint + kPlace);
    t.when(1);
    t.say("I see. See me again if you want\nto save your data.");
    t.close();
    t.end_choice();
    engine.demo().start(std::move(t.work));
    return true;
}

bool came_from(Engine& engine) {
    if (engine.online().enabled) return false;
    const auto* points = engine.get<PlayerPointManager>();
    return points && points->point_no() == travel::kFirstPoint + kPlace;
}

} // namespace dw4::engine::gate_keeper
