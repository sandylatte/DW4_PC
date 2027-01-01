// The party forms option (party_forms.hpp): a quest reward gives a new form
// to every joined player, by each player's own leading Rookie. Without data:
// the table's shape, the option in a save state and off online. With the game
// data the disc's own treasure*.lua run on every difficulty with every leading
// Rookie: what they give player 1 is what the table says, and the others get theirs.
#include "comfort_rig.hpp"

#include "dw4/engine/online.hpp"
#include "dw4/engine/party_forms.hpp"
#include "dw4/save_data.hpp"

#include <set>

using namespace comfort;

namespace {

void rules() {
    // The first group's four forms, once each for any Rookie.
    for (int rookie = 0; rookie < 4; ++rookie) {
        std::set<int> group{eng::party_reward_form("treasure02.lua", 0, rookie), eng::party_reward_form("treasure07.lua", 0, rookie),
                            eng::party_reward_form("treasure02.lua", 1, rookie), eng::party_reward_form("treasure03.lua", 1, rookie)};
        check(group == std::set<int>{4, 5, 6, 7}, "the first four forms, none twice");
    }
    check(eng::party_reward_form("treasure02.lua", 2, 0) == -1 && eng::party_reward_form("treasure01.lua", 0, 0) == -1 &&
              eng::party_reward_form("sin_digi.lua", 0, 0) == -1 && eng::party_reward_form("treasure02.lua", 0, 4) == -1,
          "no form elsewhere");
    eng::Cheats cheats;
    check(!cheats.party_forms && cheats.original(), "off by default");
    cheats.party_forms = true;
    check(!cheats.original() && !eng::online_cheats(cheats).party_forms, "never online");
    eng::StageSnapshot snapshot;
    snapshot.stage = "stagml11";
    const auto off = eng::encode_snapshot(snapshot);
    snapshot.cheats.party_forms = true;
    const auto on = eng::encode_snapshot(snapshot);
    check(!eng::decode_snapshot(off).cheats.party_forms && eng::decode_snapshot(on).cheats.party_forms, "a save state keeps the option");
    check(on.size() == off.size() && std::equal(on.begin() + 4, on.end(), off.begin() + 4), "only the version's flag tells it");
}

struct Case {
    const char* script;
    int difficulty;
    int weapon = -1;            // the treasure to show (quest 6)
    std::vector<int> flags{};   // the quest's own result
    std::vector<std::pair<int, int>> counters{};
};

struct Town : Rig {
    Town(const std::filesystem::path& root) : Rig(root, "party_forms", 3) {}

    // The scripts' own SYSctlDeviceFolder("SET", ..).
    void give_weapon(int id) {
        std::vector<dw4::Lua4Value> out;
        const std::vector<dw4::Lua4Value> arguments{dw4::Lua4Value::string("SET"),    dw4::Lua4Value::number(0), dw4::Lua4Value::string("weapon"),
                                                    dw4::Lua4Value::number(id), dw4::Lua4Value::number(1), dw4::Lua4Value::number(1)};
        sys().script_call(*engine, "SYSctlDeviceFolder", arguments, out);
    }
    // Everybody owns only his leading Rookie and one with less EXP.
    void prepare(const Case& c, int leader, bool option) {
        engine->cheats().party_forms = option;
        sys().difficulty = c.difficulty;
        for (int flag = 540; flag <= 600; ++flag) engine->flags()[flag] = 0;
        for (const int flag : c.flags) engine->flags()[flag] = 1;
        for (const auto& [index, value] : c.counters) engine->counters()[index] = value;
        for (int slot = 0; slot < 4; ++slot) {
            auto& p = player(slot);
            p.base_isuse.clear();
            const int own = rookie(leader, slot);
            for (int i = 0; i < 4; ++i) p.base_exp[std::size_t(i)] = 0;
            p.base_isuse[own] = p.base_isuse[(own + 1) % 4] = 1;
            p.base_exp[std::size_t(own)] = 5000;
            p.base_exp[std::size_t((own + 1) % 4)] = 4000;
            p.base_exp[std::size_t((own + 2) % 4)] = 9000; // never reached: it does not count
        }
        if (c.weapon >= 0) give_weapon(c.weapon);
        (void)engine->take_port_events();
    }
    static int rookie(int leader, int slot) { return (leader + slot) % 4; }
    bool has(int slot, int form) {
        const auto& owned = player(slot).base_isuse;
        const auto found = owned.find(form);
        return found != owned.end() && found->second == 1;
    }
    int forms(int slot) {
        int count = 0;
        for (const auto& [form, owned] : player(slot).base_isuse) count += form > 3 && owned ? 1 : 0;
        return count;
    }
};

// Quest 7's hand-in as it is played: player 1 talks to the Digi-Elf and pages
// through with A. (It also leaves the talk's globals the scripts after it read.)
constexpr int kQuest7Done[] = {931, 95, 70, 469, 447}; // set before the town loads: the elf stands there then
bool hand_in(Town& town) {
    town.prepare({"treasure07.lua", 0}, 0, true);
    for (int distance = 8; distance <= 24 && !town.has(0, 5); distance += 4) {
        eng::Packet packet;
        eng::parse_packet_arguments("V<-240,45," + std::to_string(-310 - distance) + ">/V<0,0,0>", packet);
        {
            const eng::Messenger::PortOnly port(town.engine->messenger());
            town.engine->messenger().send(*town.engine, "PLAYER", std::nullopt, 0, "MOVETRANS", packet);
        }
        town.idle(20);
        town.press(b::a, 10);
        for (int i = 0; i < 2400 && town.engine->demo().running(); ++i) town.step(i % 40 < 3 ? b::a : 0u);
    }
    const bool rewarded = check(town.has(0, 5) && town.has(1, 4) && town.has(2, 6) && town.forms(0) == 1 && town.forms(1) == 1 && town.forms(2) == 1,
                                "played: the elf's reward for Agumon, Veemon and Guilmon");
    return check(town.settle(), "played: everybody goes on after it") && rewarded;
}

void rewards(const std::filesystem::path& data, const char* stage, const std::vector<Case>& cases) {
    Town town(data);
    for (const int flag : kQuest7Done) town.engine->flags()[flag] = 1;
    if (!check(town.enter(stage, 0), std::string(stage) + ": the town")) return;
    if (std::string_view(stage) == "stagml12" && !hand_in(town)) return;
    for (const auto& c : cases)
        for (int leader = 0; leader < 4; ++leader) {
            const std::string name = std::string(c.script) + " difficulty " + std::to_string(c.difficulty) + " Rookie " + std::to_string(leader);
            const auto form = [&](int slot) { return eng::party_reward_form(c.script, c.difficulty, Town::rookie(leader, slot)); };
            // The original: player 1 alone, and the table knows the form.
            town.prepare(c, leader, false);
            check(eng::leading_rookie(*town.engine, 1) == Town::rookie(leader, 1), name + ": the Rookie with the most EXP");
            check(town.engine->run_script(c.script), name + ": the script runs");
            check(town.has(0, form(0)) && town.forms(0) == 1, name + ": player 1's form is the table's");
            check(town.forms(1) == 0 && town.forms(2) == 0, name + ": off: nobody else");
            // The option.
            town.prepare(c, leader, true);
            const auto bits = town.player(1).bits;
            town.engine->run_script(c.script);
            int told = 0;
            for (const auto& e : town.engine->take_port_events())
                if (e.kind == eng::PortEvent::Kind::form_reached && e.extra == 1) ++told;
            check(town.has(0, form(0)) && town.forms(0) == 1, name + ": on: player 1 as before");
            for (int slot = 1; slot < 3; ++slot)
                check(town.has(slot, form(slot)) && town.forms(slot) == 1, name + ": player " + std::to_string(slot + 1) + " by the own Rookie");
            check(town.forms(3) == 0, name + ": nothing for a player who is not there");
            check(told == 2, name + ": one notice each");
            const auto gained = town.player(1).bits - bits;
            // Player 1 has his form already: the others still get theirs, and one
            // who has it too no second one.
            town.prepare(c, leader, true);
            town.player(0).base_isuse[form(0)] = 1;
            town.player(2).base_isuse[form(2)] = 1;
            const auto before = town.player(1).bits;
            town.engine->run_script(c.script);
            told = 0;
            for (const auto& e : town.engine->take_port_events())
                if (e.kind == eng::PortEvent::Kind::form_reached && e.extra == 1) ++told;
            check(town.forms(0) == 1 && town.has(1, form(1)) && town.forms(1) == 1 && town.forms(2) == 1 && told == 1,
                  name + ": also when player 1 has his already");
            check(town.player(1).bits - before == gained, name + ": the members' Bits are the script's own");
        }
    // Nothing without a reward: quest 2 not done well enough.
    if (std::string_view(stage) == "stagml11") {
        town.prepare({"treasure02.lua", 0, -1, {}, {{3, 100}, {4, 0}, {5, 0}}}, 0, true);
        town.engine->run_script("treasure02.lua");
        check(town.forms(0) == 0 && town.forms(1) == 0, "a poor result gives nobody a form");
        town.prepare({"treasure02.lua", 0, -1, {554}, {{3, 279}, {4, 0}, {5, 0}}}, 0, true);
        town.engine->run_script("treasure02.lua");
        check(town.forms(0) == 0 && town.forms(1) == 0, "nor does the second time");
        // A member's save record holds the form.
        town.prepare(cases.front(), 0, true);
        town.engine->run_script(cases.front().script);
        const auto record = town.sys().make_record(*town.engine, 1);
        const int form = eng::party_reward_form(cases.front().script, cases.front().difficulty, 1);
        town.player(1).base_isuse.erase(form);
        town.sys().apply_record(*town.engine, 1, record, false);
        check(town.has(1, form), "the member's save keeps the form");
    }
}

} // namespace

int main(int argc, char** argv) {
    rules();
    if (const auto data = test_data(argc, argv); !data.empty()) {
        rewards(data, "stagml11", {{"treasure02.lua", 0, -1, {}, {{3, 279}, {4, 0}, {5, 0}}},
                                   {"treasure02.lua", 1, -1, {}, {{0, 600}, {3, 302}, {4, 0}, {5, 0}}},
                                   {"treasure03.lua", 1, -1, {}, {{0, 600}}},
                                   {"treasure03.lua", 2, -1, {562}, {{0, 600}}},
                                   {"treasure04.lua", 1, -1, {566}, {}},
                                   {"treasure04.lua", 1, -1, {565}, {}},
                                   {"treasure04.lua", 2, -1, {566}, {}}});
        rewards(data, "stagml12", {{"treasure06.lua", 1, 208},
                                   {"treasure06.lua", 2, 212},
                                   {"treasure07.lua", 0},
                                   {"treasure07.lua", 1},
                                   {"treasure08.lua", 1},
                                   {"treasure08.lua", 2}});
    } else {
        std::cout << "party_forms: no game data, the reward scripts are skipped\n";
    }
    return finish("party_forms");
}
