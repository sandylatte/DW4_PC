#include "dw4/engine/platinum_vault.hpp"

#include "keeper_talk.hpp"
#include "subwnd_windows.hpp"
#include "dw4/engine/engine.hpp"
#include "dw4/engine/lobby_travel.hpp"
#include "dw4/sim_math.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace dw4::engine::platinum_vault {
namespace {
using keeper::living;

constexpr const char* kSukamon = "e_scum";

bool lobby(const Engine& e) { return !e.online().enabled && travel::part_of(e.stage_name()) == travel::Part::terminal; }

// The story flags the floor's scripts read and write: the dungeon's own block,
// what its boss's defeat sets, and nothing else.
bool floor_flag(std::int32_t flag) { return (flag >= 100 && flag < 300) || flag == 508 || flag == 599; }

int difficulty(const Engine& e) {
    const auto* sys = e.get<GameSystem>();
    return sys ? std::clamp(sys->difficulty, 0, 2) : 0;
}

// The table's columns with a value of their own, by difficulty; the rest is
// the strongest Sukamon's of that difficulty.
struct Row {
    std::string_view column;
    std::array<int, 3> platinum, king;
};
constexpr std::array<int, 3> kBase{26, 29, 32};
constexpr Row kRows[] = {
    {"HPMAX", {170, 1300, 4900}, {1300, 7200, 27000}},
    {"EXP", {90, 420, 1200}, {700, 3000, 8000}},
    {"TSUYOSA", {66, 1820, 22300}, {120, 2500, 22900}},
    {"MAMORI", {96, 142, 208}, {98, 150, 214}},
    {"KASHIKOSA", {46, 1270, 15600}, {84, 1750, 16000}},
    {"SEISHIN", {96, 165, 240}, {120, 195, 275}},
    {"SUBAYASA", {140, 350, 640}, {150, 370, 655}},
    // Polished metal: thunder goes through it.
    {"RES_FIRE", {600, 650, 700}, {550, 600, 700}},
    {"RES_ICE", {500, 550, 650}, {500, 550, 650}},
    {"RES_THUNDER", {50, 150, 250}, {100, 200, 300}},
    {"RES_DARK", {400, 450, 550}, {450, 500, 600}},
    {"RES_STUN", {25, 30, 40}, {60, 70, 80}},
    {"RES_POISON", {500, 550, 600}, {700, 750, 800}},
};

// The area's own enemies, the strongest row of each difficulty.
constexpr std::array<int, 3> kNume{15, 19, 23}, kOgre{35, 38, 41}, kSuka{26, 29, 32}, kMecha{43, 48, 53};

// The waves in the order the party meets them. `more`: for each further player.
struct Plan {
    std::string_view generator;
    const std::array<int, 3>* records; // null: PlatinumSukamon
    int total, more, together;
};
constexpr Plan kPlans[] = {
    {"GENE-02", &kNume, 7, 3, 5},   // around the arrival; opens the west and the north door
    {"GENE-01", &kOgre, 2, 0, 2},   // the crossing of the east passage
    {"GENE-04", nullptr, 1, 0, 1},  // two dead ends
    {"GENE-05", nullptr, 1, 0, 1},
    {"GENE-03", &kSuka, 4, 2, 4},   // the room below; opens the south door
    {"GENE-06", &kOgre, 5, 2, 4},   // the south-east hall
    {"GENE-07", nullptr, 1, 0, 1},  // out of the bushes
    {"GENE-08", nullptr, 1, 0, 1},
    {"GENE-09", &kMecha, 7, 3, 5},  // the hall before the last two rooms
    {"GENE-10", &kSuka, 4, 2, 4},   // the first button
    {"GENE-11", nullptr, 3, 1, 4},  // the second button: the King's guard
};

DemoRecord& boss_position(keeper::Talk& t, int slot, std::int64_t delay = 0) {
    static constexpr const char* places[4] = {"V<-590,10,130>/V<0,-90,0>", "V<-590,10,110>/V<0,-90,0>", "V<-600,10,150>/V<0,-90,0>",
                                              "V<-600,10,90>/V<0,-90,0>"};
    return t.set("PLAYER", std::nullopt, slot, "MOVETRANS", places[slot], delay);
}

bool anybody_lives(const Engine& e) {
    const auto* sys = e.get<GameSystem>();
    return sys && std::any_of(sys->players.begin(), sys->players.end(), [](const auto& p) { return p.joined && p.hp > 0; });
}

void command(Engine& e, const char* category, std::optional<std::string> name, int index, const char* what, std::vector<std::string> strings = {}) {
    Packet p;
    for (const auto& s : strings) parse_packet_arguments(s, p);
    e.messenger().send(e, category, std::move(name), index, what, p);
}

ModelCtrlManager::ModelRam* king(Engine& e) {
    auto* models = e.get<ModelCtrlManager>();
    if (!models) return nullptr;
    for (const auto& ram : models->rams())
        if (ram->generated && is_king(ram->record)) return ram.get();
    return nullptr;
}

// The floor's matg11.lua with the King in Mammothmon's place.
void meet_the_king(Engine& e) {
    keeper::Talk t{kSukamon, 0, 0};
    command(e, "PLAYER", std::nullopt, -1, "OFCTRL");
    t.set("SOUND", std::nullopt, -1, "VOLUMECTL2", "DG_CAVE1/F<1.0>/F<0.0>/F<30>");
    t.set("SOUND", std::nullopt, -1, "BGMSTOP", "DG_CAVE1", 31);
    t.set("SOUND", std::nullopt, -1, "PLAYatPAUSE", "BT_SBOSS", 32);
    t.until_true("SOUND", "", -1, "ISREADY", "BT_SBOSS");
    t.work->records.back().name.reset();
    t.set("CAMERA", std::nullopt, -1, "SETDEMOCAMERA", "sbossbefore", 30);
    t.until_true("CAMERA", "", -1, "ISDEMOCAMERA");
    t.work->records.back().name.reset();
    for (int slot = 0; slot < 4; ++slot) boss_position(t, slot);
    for (const char* generator : {"GENE-09", "GENE-10", "GENE-11"}) t.set("GENERATER", std::nullopt, -1, "STOPREVERS", generator);
    t.set("HITLANDMODEL", "doorwall09", 0, "ONHIT");
    t.set("MODELCTRL", "g_d1door", 8, "SQ_SWOF");
    t.set("SOUND", std::nullopt, -1, "PAUSEOFF", "BT_SBOSS", 60);
    t.set("GENERATER", std::nullopt, -1, "START", "GENE-12", 90);
    t.until_true("MODELCTRL", kSukamon, -1, "ISRUN");
    t.set("ENEMY", kSukamon, -1, "OFCTRL");
    // funcOpenDigimonInfoWin
    constexpr int at = 60;
    t.set("LAYERCTL", std::nullopt, -1, "SWITCH", "WN00/CLR", 10);
    const std::pair<const char*, const char*> lines[4] = {{"DMINFOFONT01/font00", "KingSukamon"},
                                                          {"DMINFOFONT02/font00", "Mutant King Digimon"},
                                                          {"DMINFOFONT02/font01", "Royal Dump"},
                                                          {"DMINFOFONT02/font02", "He broke free of his irons."}};
    for (const auto& [line, words] : lines) {
        t.set("TEXTCTL", std::nullopt, -1, "ALIGN", std::string(line) + "/CENTER");
        t.set("TEXTCTL", std::nullopt, -1, "TEXTSET", std::string(line) + "/" + words);
    }
    t.set("MODELCTRL", "i_dminfown", 0, "GENERATE", "SQ_OPEN", at);
    for (int i = 0; i < 4; ++i) t.set("TEXTCTL", std::nullopt, -1, "SWITCH", std::string(lines[i].first) + "/SET", at + 10 * (i + 1));
    t.set("MODELCTRL", "i_dminfown", 0, "SQ_CLOSE", std::nullopt, at + 210);
    for (const auto& [line, words] : lines) t.set("TEXTCTL", std::nullopt, -1, "SWITCH", std::string(line) + "/CLR", at + 210);
    t.until_true("MODELCTRL", "i_dminfown", 0, "ISRUN");
    t.while_true("MODELCTRL", "i_dminfown", 0, "ISRUN");
    t.set("LAYERCTL", std::nullopt, -1, "SWITCH", "WN00/SET");
    t.set("LAYERCTL", std::nullopt, -1, "SWITCH", "WN01/SET");
    t.set("CAMERA", std::nullopt, -1, "SETBOXCAMERA");
    t.set("ENEMY", kSukamon, -1, "ONCTRL", std::nullopt, 20);
    t.set("MODELCTRL", "i_bosshp11", 0, "GENERATE", "V<0,205,0>/SQ_OPEN", 20);
    t.set("PLAYER", std::nullopt, -1, "ONCTRL", std::nullopt, 20);
    e.demo().start(std::move(t.work));
}

// The floor's ded_e_mammos.lua, and the reward.
void king_falls(Engine& e) {
    auto& state = e.vault();
    if (auto* models = e.get<ModelCtrlManager>())
        for (const auto& ram : models->rams())
            if (ram->generated && ram->info_name == kSukamon) command(e, "MODELCTRL", kSukamon, ram->index, "SQ_ERAS");
    if (living(e, "i_bosshp11", 0)) command(e, "MODELCTRL", "i_bosshp11", 0, "SQ_CLOSE");
    if (!anybody_lives(e) || state.wins++ != 0) return;
    std::vector<std::string> told;
    auto* sys = e.get<GameSystem>();
    const auto* db = e.get<DatabaseManager>();
    const auto items = rewards(e);
    for (int slot = 0; slot < 4; ++slot) {
        const auto& item = items[std::size_t(slot)];
        if (!item || !sys || !db) continue;
        auto& player = sys->players[std::size_t(slot)];
        std::string name = game_text_utf8(db->text(device_table(*item), item->record, "NAME"));
        if (name.size() > 3 && static_cast<unsigned char>(name[0]) == 0xE2) name.erase(0, 3); // (the kind's sign)
        if (item->value > 0) name += " +" + std::to_string(item->value);
        const int where = GameSystem::store_device(player, *item, true);
        if (!where) e.port_event({PortEvent::Kind::pickup_refused, slot, 1, item->record, device_table(*item)});
        e.log("vault: player " + std::to_string(slot) + " is given " + name);
        told.push_back("P" + std::to_string(slot + 1) + ": " + name + (where == 2 ? "\n(in the bank)" : where ? "" : "\n(folder and bank are full)"));
    }
    keeper::Talk t{kSukamon, 0, 0};
    command(e, "MODELCTRL", std::nullopt, -1, "OFCTRL");
    t.set("CAMERA", std::nullopt, -1, "SETDEMOCAMERA", "sbossafter");
    t.until_true("CAMERA", "", -1, "ISDEMOCAMERA");
    t.work->records.back().name.reset();
    for (int slot = 0; slot < 4; ++slot) boss_position(t, slot);
    t.set("SOUND", std::nullopt, -1, "PLAY", "BT_WIN03", 200);
    t.set("PLAYER", std::nullopt, -1, "SQ_ENJOY", std::nullopt, 240);
    for (const auto& [door, wall] : {std::pair{8, "doorwall09"}, std::pair{9, "doorwall10"}}) {
        t.set("MODELCTRL", "g_d1door", door, "SQ_SWON", std::nullopt, 370);
        t.set("HITLANDMODEL", wall, 0, "OFFHIT", std::nullopt, 385);
    }
    t.while_true("CAMERA", "", -1, "ISDEMOCAMERA");
    t.work->records.back().name.reset();
    t.set("CAMERA", std::nullopt, -1, "SETBOXCAMERA");
    t.set("MODELCTRL", std::nullopt, -1, "ONCTRL");
    t.set("SOUND", std::nullopt, -1, "PLAY", "DG_CAVE1", 60);
    e.demo().start(std::move(t.work));
    for (std::size_t i = 0; i < told.size(); ++i) e.port_event({PortEvent::Kind::vault_reward, int(i), 0, 0, told[i]});
    e.flags()[150] = 1; // (the floor's own mark of a beaten boss: the visit's, not the story's)
}

// The King is hurt enough to call his guard out: at two thirds and at a third.
void call_guard(Engine& e, const ModelCtrlManager::ModelRam& boss) {
    auto& state = e.vault();
    if (state.calls >= 2 || boss.hp <= 0 || boss.hp * 3 > boss.max_hp * (2 - state.calls)) return;
    ++state.calls;
    const auto* sys = e.get<GameSystem>();
    const int joined = sys ? int(std::count_if(sys->players.begin(), sys->players.end(), [](const auto& p) { return p.joined; })) : 1;
    const int record = kPlatinum + difficulty(e);
    const auto* db = e.get<DatabaseManager>();
    static constexpr Vec3f doors[4] = {{-660, 10, 60}, {-660, 10, 180}, {-715, 10, 95}, {-715, 10, 145}};
    for (int i = 0; i < 1 + joined && i < int(std::size(doors)); ++i) {
        Packet find;
        e.messenger().send(e, "MODELCTRL", kSukamon, -1, "FIND_SPACE", find);
        if (find.ints.empty() || !db) return;
        Packet made;
        made.vectors = {doors[i], Vec3f{0, 90, 0}};
        made.strings.emplace_back("SQ_ENTR");
        made.ints = {record, db->number("enemy", record, "HPMAX").value_or(1)};
        e.messenger().send(e, "MODELCTRL", kSukamon, find.ints[0], "GENERATE", made);
    }
    e.log("vault: the King calls his guard");
}

bool guide(Engine& e, int player) {
    if (!stands(e)) return false;
    keeper::Talk t{kModel, kIndex, std::clamp(player, 0, 3), "Agumon"};
    t.open(living(e, "i_bgclear", 0));
    const auto end = [&] {
        t.close();
        e.demo().start(std::move(t.work));
        return true;
    };
    if (!e.party_together(t.player)) {
        e.report_party_apart(t.player);
        t.say(keeper::kApart);
        return end();
    }
    const auto* sys = e.get<GameSystem>();
    int low = 0;
    for (int slot = 0; sys && slot < 4; ++slot) {
        const auto& p = sys->players[std::size_t(slot)];
        if (p.joined && p.stats.level < kLevel && (low == 0 || p.stats.level < sys->players[std::size_t(low - 1)].stats.level)) low = slot + 1;
    }
    t.say("KingSukamon broke his irons and\nhides in the Platinum Vault with\nhis PlatinumSukamon.");
    if (low) {
        t.say("It is too dangerous for you.\nEverybody has to be level " + std::to_string(kLevel) + ".\nPlayer " + std::to_string(low) + " is level " +
              std::to_string(sys->players[std::size_t(low - 1)].stats.level) + ".");
        return end();
    }
    t.say("Requirement: level " + std::to_string(kLevel) + ". You pass!\nBeat the King, and each of you\ngets a rare item of your own.");
    t.choose("Enter the Platinum Vault.", "Not now.");
    t.when(0);
    t.put_away();
    t.to_stage("dng102b3", kEntry);
    t.when(1);
    t.say("Come back when you are ready!");
    t.close();
    t.end_choice();
    e.demo().start(std::move(t.work));
    return true;
}

} // namespace

std::optional<Cell> enemy_cell(int row, std::string_view column) {
    if (!is_platinum(row) && !is_king(row)) return std::nullopt;
    const auto at = std::size_t(is_king(row) ? row - kKing : row - kPlatinum);
    for (const auto& cell : kRows)
        if (cell.column == column) return Cell{kBase[at], is_king(row) ? cell.king[at] : cell.platinum[at]};
    return Cell{kBase[at], std::nullopt};
}

bool active(const Engine& e) { return e.vault().active; }

void stage_changes(Engine& e, std::string_view next) {
    auto& state = e.vault();
    const auto same = [](std::string_view a, std::string_view b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return (x | 0x20) == (y | 0x20); });
    };
    const auto* points = e.get<PlayerPointManager>();
    const bool enters = !e.online().enabled && same(next, kStage) && points && points->point_no() == kEntry;
    if (!enters && !state.active) return;
    // Out first: the story's own values come back (also before a second try).
    if (state.active) {
        std::erase_if(e.flags(), [](const auto& one) { return floor_flag(one.first); });
        for (const auto& [flag, value] : state.story) e.flags()[flag] = value;
        state = {};
        e.log("vault: left");
    }
    if (!enters) return;
    state.active = true;
    for (const auto& [flag, value] : e.flags())
        if (floor_flag(flag)) state.story[flag] = value;
    std::erase_if(e.flags(), [](const auto& one) { return floor_flag(one.first); });
    e.log("vault: entered");
}

bool stands(const Engine& e) { return lobby(e) && living(e, kModel, kIndex); }

void place(Engine& e) {
    if (active(e)) {
        // Cold silver light in place of the cave's green.
        const auto* sys = e.get<GameSystem>();
        if (sys && sys->light_mode != 0) {
            command(e, "LIGHTCTRL", std::nullopt, -1, "SETCOLOR",
                    {"Z0101Light0Shape1/V<0.0,0.0,0.0>/V<0.75,0.85,1.0>/V<0.9,0.95,1.0>"});
            command(e, "LIGHTCTRL", std::nullopt, -1, "SETCOLOR",
                    {"Z0101Light0Shape2/V<0.16,0.2,0.34>/V<0.0,0.0,0.0>/V<0.0,0.0,0.0>"});
        }
        return;
    }
    if (!lobby(e) || stands(e)) return;
    Packet packet;
    packet.vectors = {kPosition, Vec3f{0, kYaw, 0}};
    e.messenger().send(e, "MODELCTRL", kModel, kIndex, "GENERATE", packet);
}

bool script(Engine& e, std::string_view name, int player) {
    if (name == "n_agumon_02.lua") return guide(e, player);
    if (!active(e)) return false;
    if (name == "matg11.lua") {
        auto* mats = e.get<MatCtrlManager>();
        std::vector<Lua4Value> out;
        const bool all = mats && mats->script_call(e, "MATisAllPlayer", {}, out) && !out.empty() && out[0].type() == Lua4Type::Number && out[0].as_number() == 1;
        if (!all) return true;
        if (!anybody_lives(e) || e.flag_on(150)) return true;
        meet_the_king(e);
        const Lua4Value off = Lua4Value::number(0);
        out.clear();
        mats->script_call(e, "MATsetRun", std::span<const Lua4Value>(&off, 1), out);
        return true;
    }
    if (name == "gene12.lua") {
        king_falls(e);
        return true;
    }
    // The way back to the floor above leads home, and the Security Hole of the
    // arrival stays off: an Emergency Gate would lead to the story's floor.
    if (name == "matz01.lua") return e.run_script("matz02.lua");
    return name == "matc01.lua";
}

bool takes_sequence(Engine& e, std::string_view model, int index, std::string_view sequence) {
    if (!active(e) || model != kSukamon) return true;
    if (sequence != "SQ_SDMG" && sequence != "SQ_MDMG" && sequence != "SQ_LDMG" && sequence != "SQ_PCKDMG" && sequence != "SQ_GUARDR" && sequence != "SQ_PUSHED")
        return true;
    auto* models = e.get<ModelCtrlManager>();
    const auto* ram = models ? models->find(model, index) : nullptr;
    if (!ram || !is_king(ram->record)) return true;
    // Flinches at every tenth of his HP, and shrugs everything else off.
    auto& state = e.vault();
    if (state.flinch_hp <= 0 || state.flinch_hp > ram->max_hp) state.flinch_hp = ram->max_hp;
    if (state.flinch_hp - ram->hp < ram->max_hp / 10) return false;
    state.flinch_hp = ram->hp;
    return sequence == "SQ_SDMG" || sequence == "SQ_MDMG" || sequence == "SQ_LDMG";
}

float scale(const ModelCtrlManager::ModelRam& ram) { return is_king(ram.record) && ram.info_name == kSukamon ? kKingScale : 1.0f; }

void update(Engine& e) {
    if (!active(e)) return;
    auto* models = e.get<ModelCtrlManager>();
    if (!models) return;
    for (const auto& ram : models->rams()) {
        if (ram->info_name != kSukamon || !ram->node) continue;
        const float size = ram->generated ? scale(*ram) : 1.0f;
        if (size == 1.0f) {
            ram->node->runtime_matrix.reset();
            continue;
        }
        // The picture's matrix alone: the motion works on the node's own.
        Mat4 m = ram->node->matrix;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column) m(row, column) *= size;
        ram->node->runtime_matrix = m;
    }
    const auto* boss = king(e);
    if (!boss) return;
    if (living(e, "i_bosshp11", 0)) {
        const float percent = boss->max_hp > 0 ? float(std::max(boss->hp, 0)) * 100.0f / float(boss->max_hp) : 0.0f;
        Packet p;
        p.floats.push_back(percent);
        e.messenger().send(e, "METERCTRL", "bshp11", 0, "SETPERCENT", p);
    }
    if (!e.demo().running()) call_guard(e, *boss);
}

std::optional<Wave> wave(const Engine& e, std::string_view generator, int players) {
    if (!active(e)) return std::nullopt;
    const int grade = difficulty(e), extra = std::clamp(players, 1, 4) - 1;
    if (generator == "GENE-12") return Wave{kKing + grade, 1, 1};
    for (const auto& plan : kPlans)
        if (plan.generator == generator)
            return Wave{plan.records ? (*plan.records)[std::size_t(grade)] : kPlatinum + grade, plan.total + plan.more * extra, plan.together};
    return std::nullopt;
}

std::array<std::optional<ItemDevice>, 4> rewards(Engine& e) {
    std::array<std::optional<ItemDevice>, 4> out;
    const auto* sys = e.get<GameSystem>();
    const auto* db = e.get<DatabaseManager>();
    if (!sys || !db) return out;
    const auto draw = [](int low, int high) { return low + int(fight::random() % std::uint32_t(high - low + 1)); };
    for (int slot = 0; slot < 4; ++slot) {
        const auto& player = sys->players[std::size_t(slot)];
        if (!player.joined) continue;
        // Of every line the best grade this player can put on at once: ten
        // lines of 25 weapons (the unique ones behind them are the story's),
        // three of nine Cores, 14 of three Boards. Weapons only of the kinds
        // he has trained: at least half as well as his best one.
        std::array<std::vector<int>, 3> fits;
        const int best_skill = *std::max_element(player.stats.skill.begin(), player.stats.skill.end());
        static constexpr std::array<std::pair<int, int>, 3> kLines{{{10, 25}, {3, 9}, {14, 3}}};
        for (int type = 0; type < 3; ++type)
            for (int line = 0; line < kLines[std::size_t(type)].first; ++line)
                for (int grade = kLines[std::size_t(type)].second - 1; grade >= 0; --grade) {
                    const ItemDevice item{type, line * kLines[std::size_t(type)].second + grade};
                    if (!subwnd::meets_equipment_requirements(e, player, item)) continue;
                    const int skill = type == 0 ? db->number("weapon", item.record, "SKILL").value_or(-1) : -1;
                    if (type != 0 || (skill >= 0 && skill < int(player.stats.skill.size()) && player.stats.skill[std::size_t(skill)] * 2 >= best_skill))
                        fits[std::size_t(type)].push_back(item.record);
                    break;
                }
        // Nobody gets what another one was given.
        for (int type = 0; type < 3; ++type)
            std::erase_if(fits[std::size_t(type)], [&](int record) {
                return std::any_of(out.begin(), out.end(), [&](const auto& other) { return other && other->type == type && other->record == record; });
            });
        const int kind = draw(0, 3); // a weapon half of the time
        int type = std::max(kind - 1, 0);
        for (int i = 0; i < 3 && fits[std::size_t(type)].empty(); ++i) type = (type + 1) % 3;
        const auto& records = fits[std::size_t(type)];
        if (records.empty()) continue; // (never: every form wears the 14 first Boards)
        const int level = std::max(1, player.stats.fight_level());
        ItemDevice item{type, records[std::size_t(draw(0, int(records.size()) - 1))]};
        // Better than any find: a +N above the player's level, and three to
        // five Mods (a Board has none).
        item.value = std::min(level + draw(1, std::max(2, level / 2)), 1000);
        if (type <= 1) item.rank = draw(3, 5);
        out[std::size_t(slot)] = item;
    }
    return out;
}

} // namespace dw4::engine::platinum_vault
