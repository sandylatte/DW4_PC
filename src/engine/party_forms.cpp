#include "dw4/engine/party_forms.hpp"

#include "dw4/engine/engine.hpp"
#include "dw4/engine/managers.hpp"
#include "dw4/engine/port_events.hpp"
#include "playable_forms.hpp"

#include <array>
#include <string>

namespace dw4::engine {
namespace {

struct Reward {
    std::string_view script;
    int difficulty;
    std::array<int, 4> forms; // for Agumon, Veemon, Guilmon, Dorumon
};

// As the scripts' own branches have them (shinka rows; treasureNN is quest NN).
constexpr Reward kRewards[] = {
    {"treasure02.lua", 0, {6, 7, 5, 4}},
    {"treasure02.lua", 1, {7, 6, 4, 5}},
    {"treasure03.lua", 1, {4, 5, 7, 6}},
    {"treasure03.lua", 2, {15, 11, 15, 11}},
    {"treasure04.lua", 1, {9, 8, 8, 13}},
    {"treasure04.lua", 2, {11, 15, 11, 15}},
    {"treasure06.lua", 1, {13, 9, 13, 9}},
    {"treasure06.lua", 2, {14, 14, 14, 14}},
    {"treasure07.lua", 0, {5, 4, 6, 7}},
    {"treasure07.lua", 1, {8, 13, 9, 8}},
    {"treasure08.lua", 1, {10, 10, 10, 10}},
    {"treasure08.lua", 2, {12, 12, 12, 12}},
};

} // namespace

int party_reward_form(std::string_view script, int difficulty, int rookie) {
    if (rookie < 0 || rookie > 3) return -1;
    for (const auto& reward : kRewards)
        if (reward.script == script && reward.difficulty == difficulty) return reward.forms[std::size_t(rookie)];
    return -1;
}

int leading_rookie(Engine& engine, int slot) {
    const auto* sys = engine.get<GameSystem>();
    if (!sys || slot < 0 || slot > 3) return 0;
    const auto& player = sys->players[std::size_t(slot)];
    int rookie = 0, most = 0;
    for (int i = 0; i < 4; ++i) {
        if (!playable_forms::reached(engine, slot, player, i)) continue;
        if (const int exp = player.base_exp[std::size_t(i)]; exp > most) {
            rookie = i;
            most = exp;
        }
    }
    return rookie;
}

void grant_party_forms(Engine& engine, std::string_view script, int species) {
    auto* sys = engine.get<GameSystem>();
    if (!sys || !engine.cheats().party_forms || engine.online().enabled) return;
    // (A mod's script may give other forms: then the table does not speak for it.)
    if (party_reward_form(script, sys->difficulty, leading_rookie(engine, 0)) != species) return;
    for (int slot = 1; slot < 4; ++slot) {
        auto& player = sys->players[std::size_t(slot)];
        if (!player.joined) continue;
        const int form = party_reward_form(script, sys->difficulty, leading_rookie(engine, slot));
        if (form < 0 || playable_forms::reached(engine, slot, player, form)) continue;
        player.base_isuse[form] = 1;
        engine.log("party forms: player " + std::to_string(slot + 1) + " reached form " + std::to_string(form));
        if (engine.port_events_enabled()) engine.port_event({PortEvent::Kind::form_reached, slot, form, 1, {}});
    }
}

} // namespace dw4::engine
