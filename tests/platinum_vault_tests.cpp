// This fork's 1.3.0: the Platinum Vault from the talk in the lobby to the
// reward, on all difficulties, the original's attributes of a find, and the rule that a
// dungeon has no map before its recorder was read.
#include "comfort_rig.hpp"
#include "map_placement.hpp"

#include "dw4/engine/platinum_vault.hpp"

#include <map>
#include <set>

using namespace comfort;
using namespace dw4::engine;
namespace vault = dw4::engine::platinum_vault;

namespace {

// Drops are the original's: its item word, its own +N and Mods, their odds untouched.
void attributes() {
    const ItemDevice best{0, 249, true, 5, 1000, true};
    const auto back = ItemDevice::unpack(best.pack());
    check(best.pack() == (249u | 0x400u | 0x800u | (5u << 16) | (1000u << 20)) && back.pack() == best.pack(), "the original's item word");
    constexpr int draws = 60000;
    int plus = 0, mods = 0, three = 0;
    std::set<std::uint32_t> words;
    bool in_range = true;
    for (int i = 0; i < draws; ++i) {
        const auto d = roll_item_device(3, 25, 100);
        in_range = in_range && d.type == 0 && d.record == 25 && d.value >= 0 && d.value <= 101 && d.rank >= 0 && d.rank <= 5;
        plus += d.value > 0;
        mods += d.rank > 0;
        three += d.rank >= 3;
        words.insert(d.pack());
    }
    check(in_range, "+N and Mods within the original's limits");
    check(std::abs(plus * 1000 / draws - 84) <= 8, "+N in 8.4 % of the finds at level 100");
    check(std::abs(mods * 1000 / draws - 54) <= 7 && std::abs(three * 1000 / draws - 15) <= 4, "Mods in 5.4 %, three or more in 1.5 %");
    check(words.size() > 50, "one item, many attributes");
}

void set_level(Rig& rig, int slot, int level) {
    auto& p = rig.player(slot);
    p.stats.level = level;
    p.stats.exp = GameSystem::level_start_exp(level);
    p.stats.next_exp = GameSystem::level_end_exp(level);
    rig.sys().prepare_player(*rig.engine, slot);
}

// Many victories: always one for each, never two alike, always usable, the best grade of its line.
void many_rewards(Rig& rig, const std::string& who) {
    auto& e = *rig.engine;
    const auto* db = e.get<DatabaseManager>();
    std::set<int> types;
    bool good = true;
    for (int i = 0; i < 400; ++i) {
        const auto items = vault::rewards(e);
        std::set<std::pair<int, int>> seen;
        for (int slot = 0; slot < 4; ++slot) {
            const auto& item = items[std::size_t(slot)];
            if (item.has_value() != rig.player(slot).joined) good = false;
            if (!item) continue;
            types.insert(item->type);
            const auto& p = rig.player(slot);
            good = good && seen.insert({item->type, item->record}).second && item->value > p.stats.fight_level() && (item->type == 2 ? item->rank == 0 : item->rank >= 3 && item->rank <= 5);
            if (item->type == 0) {
                good = good && item->record < 250 && rig.sys().device_equippable(e, slot, *item);
                const ItemDevice next{0, item->record + 1};
                good = good && (item->record % 25 == 24 || !rig.sys().device_equippable(e, slot, next));
            } else good = good && db->number(item->type == 1 ? "armor1" : "armor2", item->record, "LVPOINT").value_or(999) <= p.stats.level;
        }
    }
    check(good && types.size() == 3, who + "400 victories: usable, better than a find, all different");
}

// Everybody to a place of the floor.
void go(Rig& rig, float x, float z, float y = 12) {
    for (int slot = 0; slot < rig.players; ++slot) {
        Packet p;
        p.vectors = {Vec3f{x + float(slot) * 3, y, z}, Vec3f{0, 0, 0}};
        rig.engine->messenger().send(*rig.engine, "PLAYER", rig.model(slot)->info_name, slot, "MOVETRANS", p);
    }
    rig.idle(20);
}

std::vector<const ModelCtrlManager::ModelRam*> enemies(Rig& rig) {
    std::vector<const ModelCtrlManager::ModelRam*> out;
    for (const auto& ram : rig.engine->get<ModelCtrlManager>()->rams())
        if (ram->generated && ram->category == "ENEMY" && ram->info_name.starts_with("e_") && ram->hp > 0) out.push_back(ram.get());
    return out;
}

// Defeats everything until `flag` is on.
bool clear(Rig& rig, int flag, std::map<int, int>& met) {
    std::set<std::pair<std::string, std::uint64_t>> counted;
    for (int i = 0; i < 4000 && !rig.engine->flag_on(flag); ++i) {
        rig.step();
        if (i % 60 != 59) continue;
        for (const auto& ram : rig.engine->get<ModelCtrlManager>()->rams()) {
            if (!ram->generated || ram->category != "ENEMY" || !ram->info_name.starts_with("e_") || ram->hp <= 0) continue;
            ++met[ram->record];
            ram->hp = 0;
            Packet p;
            rig.engine->messenger().send(*rig.engine, "MODELCTRL", ram->info_name, ram->index, "SQ_DDMG", p);
        }
    }
    return rig.engine->flag_on(flag);
}

bool talk(Rig& rig, bool agree) {
    rig.press(b::a, 80);
    if (!rig.engine->demo().running()) return false;
    for (int i = 0; i < 1600 && rig.engine->demo().running() && lower(rig.engine->stage_name()) == "stagml11"; ++i) rig.step(i % 50 < 3 ? b::a : 0u);
    (void)agree;
    return true;
}

void run(const std::filesystem::path& data, int difficulty, int players) {
    const std::string who = "difficulty " + std::to_string(difficulty) + ", " + std::to_string(players) + " players: ";
    Rig rig(data, "platinum_vault", players);
    auto& flags = rig.engine->flags();
    flags.clear();
    flags[4] = flags[501] = flags[502] = 1;
    // The story has been on this floor: its boss is beaten and its map read.
    flags[139] = flags[150] = flags[293] = flags[508] = 1;
    rig.sys().difficulty = difficulty;
    if (!check(rig.enter("stagml11", travel::kFirstPoint + vault::kPlace), who + "the lobby")) return;
    check(vault::stands(*rig.engine) && flat(rig.position(), vault::kPosition) < 14, who + "Agumon stands before the travel place");
    for (int slot = 0; slot < players; ++slot) set_level(rig, slot, vault::kLevel);
    set_level(rig, players - 1, vault::kLevel - 1);
    check(talk(rig, true) && rig.settle() && lower(rig.engine->stage_name()) == "stagml11", who + "one member at level 9 keeps the door shut");
    for (int slot = 0; slot < players; ++slot) set_level(rig, slot, difficulty == 0 ? vault::kLevel : difficulty == 1 ? 60 : 110);
    check(talk(rig, true), who + "he talks again");
    for (int i = 0; i < 900 && rig.engine->stage_name() != "dng102b3" && lower(rig.engine->stage_name()) != "dng102b3"; ++i) rig.step(i % 50 < 3 ? b::a : 0u);
    if (!check(lower(rig.engine->stage_name()) == "dng102b3" && rig.settle(), who + "at level 10 the vault opens")) return;
    auto& e = *rig.engine;
    check(vault::active(e) && !e.flag_on(139) && !e.flag_on(150) && !e.flag_on(293), who + "the story's progress is put aside");
    check(flat(rig.position(), {540, 35, -160}) < 60, who + "it starts at the floor's Security Hole");
    check(!dw4::game::map_found(e), who + "no map at the start");

    // The save state keeps the visit.
    const auto bytes = e.snapshot_bytes(SnapshotForm::raw);
    check(!bytes.empty(), who + "a snapshot of the visit");

    std::map<int, int> met;
    check(clear(rig, 140, met), who + "the arrival's wave, and two doors open");
    {
        // The floor's map recorder, talked to from a place in front of it.
        const ModelCtrlManager::ModelRam* recorder = nullptr;
        for (const auto& ram : e.get<ModelCtrlManager>()->rams())
            if (ram->generated && ram->node && ram->info_name.starts_with("n_recorderdng")) recorder = recorder ? recorder : ram.get();
        check(recorder != nullptr, who + "a recorder stands on the floor");
        for (const auto& [dx, dz] : {std::pair{0.0f, 1.0f}, std::pair{1.0f, 0.0f}, std::pair{-1.0f, 0.0f}, std::pair{0.0f, -1.0f}}) {
            if (!recorder || e.flag_on(293)) break;
            const auto& m = recorder->node->matrix;
            Packet p;
            p.vectors = {Vec3f{m(3, 0) + dx * 11, m(3, 1), m(3, 2) + dz * 11}, Vec3f{0, std::atan2(-dx, -dz) * 57.29578f, 0}};
            e.messenger().send(e, "PLAYER", rig.model()->info_name, 0, "MOVETRANS", p);
            rig.idle(20);
            rig.press(b::a, 60);
        }
        for (int i = 0; i < 900 && !rig.settled(); ++i) rig.step(i % 50 < 3 ? b::a : 0u);
        check(e.flag_on(293) && dw4::game::map_found(e), who + "the recorder brings the map");
    }
    go(rig, 360, 200);
    check(clear(rig, 141, met), who + "the room below");
    go(rig, 580, 340);
    check(clear(rig, 144, met), who + "the south-east hall");
    go(rig, 20, 80, 37);
    check(clear(rig, 147, met), who + "the hall before the boss");
    for (const auto& [generator, flag] : {std::pair{"GENE-10", 148}, std::pair{"GENE-11", 149}}) {
        go(rig, -260, flag == 148 ? 0.0f : 125.0f);
        Packet p;
        p.strings.emplace_back(generator);
        e.messenger().send(e, "GENERATER", std::nullopt, -1, "START", p);
        check(clear(rig, flag, met), who + generator);
    }
    check(met[vault::kPlatinum + difficulty] >= 3, who + "PlatinumSukamon guards him");
    const auto* db = e.get<DatabaseManager>();
    for (const auto& [record, count] : met) {
        const auto model = db->text("enemy", record, "MODEL");
        check(model == "e_nume" || model == "e_ogre" || model == "e_scum" || model == "e_mecha1", who + "only the first area's enemies: " + model);
    }

    // The King.
    std::array<std::size_t, 4> before{};
    for (int slot = 0; slot < players; ++slot) before[std::size_t(slot)] = rig.player(slot).devices.size() + rig.player(slot).bank_devices.size();
    go(rig, -600, 120);
    ModelCtrlManager::ModelRam* king = nullptr;
    for (int i = 0; i < 1500 && !king; ++i) {
        rig.step();
        for (const auto& ram : e.get<ModelCtrlManager>()->rams())
            if (ram->generated && vault::is_king(ram->record)) king = ram.get();
    }
    if (!check(king != nullptr, who + "the King enters")) return;
    for (int i = 0; i < 1500 && e.demo().running(); ++i) rig.step();
    rig.idle(30); // (the last commands are posted)
    check(!e.demo().running() && rig.model()->control_enabled && king->control_enabled, who + "the fight begins");
    check(king->hp == db->number("enemy", vault::kKing + difficulty, "HPMAX"), who + "with his own HP");
    check(king->node->runtime_matrix && std::fabs(std::hypot((*king->node->runtime_matrix)(0, 0), (*king->node->runtime_matrix)(0, 1), (*king->node->runtime_matrix)(0, 2)) - vault::kKingScale) < 0.05f,
          who + "he is larger");
    king->hp = king->max_hp / 2;
    rig.idle(90);
    int guard = 0;
    for (const auto* ram : enemies(rig)) guard += vault::is_platinum(ram->record);
    check(guard == std::min(4, 1 + players), who + "and calls his guard: " + std::to_string(guard));
    king->hp = 0;
    Packet fall;
    e.messenger().send(e, "MODELCTRL", king->info_name, king->index, "SQ_DDMG", fall);
    std::vector<std::string> told;
    for (int i = 0; i < 1200 && int(told.size()) < players; ++i) {
        rig.step();
        for (const auto& event : rig.events)
            if (event.kind == PortEvent::Kind::vault_reward) told.push_back(event.text);
    }
    check(int(told.size()) == players, who + "everybody's reward is told");
    std::set<std::pair<int, int>> kinds;
    for (int slot = 0; slot < players; ++slot) {
        const auto& p = rig.player(slot);
        if (!check(p.devices.size() + p.bank_devices.size() == before[std::size_t(slot)] + 1, who + "one reward each")) continue;
        const auto& item = p.bank_devices.empty() ? p.devices.back() : p.bank_devices.back();
        check(item.value > p.stats.level && (item.type == 2 ? item.rank == 0 : item.rank >= 3), who + "a +N above the level and three Mods or more");
        check(item.type != 0 || (item.record < 250 && rig.sys().device_equippable(e, slot, item)), who + "a weapon he can hold at once, none of the unique ones");
        if (item.type != 0) check(db->number(item.type == 1 ? "armor1" : "armor2", item.record, "LVPOINT").value_or(999) <= p.stats.level, who + "worn at once");
        kinds.insert({item.type, item.record});
        std::cout << who << told[std::size_t(slot)] << '\n';
    }
    check(int(kinds.size()) == players, who + "and no two are the same");
    check(rig.settle() && enemies(rig).empty(), who + "the guard is gone, control is back");

    many_rewards(rig, who);

    // Home: the story is as it was.
    check(rig.enter("stagml11", 0), who + "home");
    check(!vault::active(e) && e.flag_on(139) && e.flag_on(150) && e.flag_on(293) && e.flag_on(508) && !e.flag_on(140) && !e.flag_on(147),
          who + "the story's own progress is back, nothing of the vault stays");
}

// A save state taken in the vault: the visit again on a new engine, step for
// step, and the story's progress with it.
void state(const std::filesystem::path& data) {
    Rig rig(data, "platinum_state");
    rig.engine->flags().clear();
    for (const int flag : {4, 501, 502, 150}) rig.engine->flags()[flag] = 1;
    rig.keep_prints = true;
    if (!check(rig.enter(vault::kStage, vault::kEntry) && vault::active(*rig.engine), "state: the vault")) return;
    for (int i = 0; i < 900; ++i) rig.step(i % 30 < 3 ? b::a : 0u);
    const auto snapshot = *rig.engine->stage_snapshot();
    const auto steps = rig.log;
    const int different = rig.replay_differences(snapshot, steps, rig.load_drawn);
    check(different == 0, "state: a loaded state plays the same, " + std::to_string(different) + " steps differ");
    check(vault::active(*rig.engine) && !rig.engine->flag_on(150), "state: still the vault");
    check(rig.enter("stagml11", 0) && !vault::active(*rig.engine) && rig.engine->flag_on(150), "state: and the story's progress comes back");
    // The disc's own floor stays the disc's.
    check(rig.enter(vault::kStage, 0) && !vault::active(*rig.engine) && rig.engine->flag_on(150), "state: Cliff Dungeon B3 by the story's way");
}

// LAN: two machines with the same pads end every step of the King's fight alike.
void lockstep(const std::filesystem::path& data) {
    std::array<std::vector<std::uint64_t>, 2> prints;
    for (auto& own : prints) {
        Rig rig(data, "platinum_lockstep", 2);
        rig.engine->flags().clear();
        for (int slot = 0; slot < 2; ++slot) set_level(rig, slot, 20);
        if (!check(rig.enter(vault::kStage, vault::kEntry), "lockstep: the vault")) return;
        go(rig, -600, 120);
        int fought = 0;
        for (int i = 0; i < 2400; ++i) {
            rig.step(i % 24 < 3 ? b::a : 0u, false, i / 240 % 2);
            own.push_back(rig.engine->net_fingerprint());
            for (const auto* ram : enemies(rig))
                if (vault::is_king(ram->record) && i % 300 == 299 && ram->hp > ram->max_hp / 6) {
                    auto* king = rig.engine->get<ModelCtrlManager>()->find(ram->info_name, ram->index);
                    king->hp -= king->max_hp / 6;
                    ++fought;
                }
        }
        check(fought >= 3 && rig.engine->vault().calls == 2, "lockstep: the fight went on, both guards came");
    }
    check(prints[0] == prints[1], "lockstep: every step alike");
}

void maps(const std::filesystem::path& data) {
    Rig rig(data, "platinum_maps");
    rig.engine->flags().clear();
    check(rig.enter("dng101b1", 0) && !dw4::game::map_found(*rig.engine), "Humid Cave B1: nothing before the recorder");
    rig.engine->flags()[291] = 1;
    check(rig.enter("dng101b1", 0) && dw4::game::map_found(*rig.engine), "a map read before is still there");
    check(rig.enter("dngq1b1e", 0) && dw4::game::map_found(*rig.engine), "a dungeon without a recorder has its map");
    check(rig.enter("stag0101", 0) && dw4::game::map_found(*rig.engine), "so has a field");
}

} // namespace

int main(int argc, char** argv) {
    const auto data = test_data(argc, argv);
    const std::string part = argc > 2 ? argv[2] : "";
    if (part.empty() || part == "items") attributes();
    if (data.empty()) return finish("platinum_vault (items only, no game data)");
    if (part.empty() || part == "maps") maps(data);
    if (part.empty() || part == "state") state(data), lockstep(data);
    if (part.empty() || part == "normal") run(data, 0, 1);
    if (part.empty() || part == "hard") run(data, 1, 2);
    if (part.empty() || part == "veryhard") run(data, 2, 4);
    return finish("platinum_vault");
}
