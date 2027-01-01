// This fork's first changes (1.1.0): the levels to 16 and the skills to 10
// come a quarter sooner, everybody of the party gets the defeating player's
// EXP, a second Save Keeper and a Shop Keeper stand beside the Outside World Gate, and the
// picture shows hurt enemies' HP and a pistol's line of fire.
#include "combat_marks.hpp"
#include "comfort_rig.hpp"
#include "pad_helper.hpp"

#include "dw4/engine/gate_keeper.hpp"
#include "dw4/engine/play_rule.hpp"
#include "dw4/engine/security_hole.hpp"
#include "dw4/engine/shop_keeper.hpp"

#include <set>

using namespace comfort;
using dw4::engine::GameSystem;
using dw4::engine::Vec3f;
namespace keeper = dw4::engine::gate_keeper;
namespace shops = dw4::engine::shop_keeper;
namespace travel = dw4::engine::travel;

namespace {

void curve() {
    const auto original = [](int l) { return (l + 140) * l * l + l * 200; };
    for (int l = 1; l <= 15; ++l) check(GameSystem::level_end_exp(l) == original(l) * 3 / 4, "level " + std::to_string(l) + ": a quarter less");
    check(GameSystem::level_end_exp(0) == 0 && GameSystem::level_start_exp(1) == 0, "level 1 starts at 0");
    check(GameSystem::level_start_exp(16) == 28406, "28406 EXP to level 16");
    for (int l = 16; l < 999; ++l)
        check(GameSystem::level_end_exp(l) - GameSystem::level_end_exp(l - 1) == original(l) - original(l - 1),
              "level " + std::to_string(l) + ": the original's step");
}

void segments() {
    using dw4::game::segment_enters_box;
    const Vec3f low{-1, -1, 4}, high{1, 1, 6};
    const auto hit = segment_enters_box({0, 0, 0}, {0, 0, 10}, low, high);
    check(hit && std::fabs(*hit - 0.4f) < 1e-5f, "it enters at the near side");
    check(!segment_enters_box({0, 0, 0}, {0, 0, 3}, low, high) && !segment_enters_box({0, 0, 0}, {0, 0, -10}, low, high), "too short, or away");
    check(!segment_enters_box({1.5f, 0, 0}, {1.5f, 0, 10}, low, high) && segment_enters_box({1.5f, 0, 0}, {1.5f, 0, 10}, low, high, 1.0f),
          "beside it only with the shot's width");
    check(segment_enters_box({0, 0, 5}, {0, 0, 10}, low, high) == 0.0f, "from inside");
}

void shares(const std::filesystem::path& data) {
    Rig rig(data, "first_shares", 4);
    if (!check(rig.enter("stagml11", 1), "shares: the stage")) return;
    auto& sys = rig.sys();
    for (int members = 1; members <= 4; ++members) {
        for (int s = 0; s < 4; ++s) {
            auto& p = sys.players[std::size_t(s)];
            p.joined = s < members;
            p.stats.level = 1;
            p.stats.exp = 0;
            p.stats.next_exp = 1 << 30;
        }
        const int gain = sys.experience_up(*rig.engine, members - 1, 0);
        check(gain > 0, "a K.O. gives EXP");
        for (int s = 0; s < members; ++s) check(sys.players[std::size_t(s)].stats.exp == gain, std::to_string(members) + " players: the same for everybody");
    }
    // The skills: a third more often below 10, the table's own chance from there.
    auto& stats = sys.players[0].stats;
    sys.players[0].joined = true;
    const auto chance = [&](int type, int skill) {
        stats.level = 30;
        stats.skill[std::size_t(type)] = skill;
        return dw4::engine::fight::skill_up_chance(*rig.engine, 0, type, false);
    };
    check(chance(6, 1) == 1000 * 4 / 3 && chance(6, 9) == 8100 * 4 / 3 && chance(6, 10) == 10600, "techniques to 10");
    for (int type = 0; type < 9; ++type) check(chance(type, 9) > chance(type, 10), "skill " + std::to_string(type) + " is eased");
}

void tell(Rig& rig) {
    auto& flags = rig.engine->flags();
    flags.clear();
    flags[4] = flags[501] = flags[502] = 1;
}

void gate(const std::filesystem::path& data) {
    Rig rig(data, "first_gate");
    tell(rig);
    if (!check(rig.enter("stagml11", travel::kFirstPoint + keeper::kPlace), "gate: the stage")) return;
    check(keeper::stands(*rig.engine), "he stands beside the gate");
    const auto facing = [&] { return flat(rig.position(), keeper::kPosition) < 14; };
    check(facing(), "his fast travel place is in front of him");
    // Exit: the talk ends and gives control back.
    rig.press(b::a, 80);
    check(rig.engine->demo().running() && !rig.model()->control_enabled, "A talks to him");
    rig.press(b::a, 60);
    rig.press(b::down, 20);
    rig.press(b::a, 60);
    rig.press(b::a, 60);
    check(rig.settle(600) && lower(rig.engine->stage_name()) == "stagml11", "Exit ends the talk");
    // View: the save room, and the way back to him.
    rig.press(b::a, 80);
    rig.press(b::a, 60);
    rig.press(b::a, 0);
    for (int i = 0; i < 900 && lower(rig.engine->stage_name()) != "stagis12"; ++i) rig.step();
    if (!check(lower(rig.engine->stage_name()) == "stagis12", "View opens the save room")) return;
    // "Do not save.", then "Return to the lobby?" yes and START.
    rig.idle(200);
    rig.press(b::down, 30);
    for (int i = 0; i < 6000 && lower(rig.engine->stage_name()) == "stagis12"; ++i)
        rig.step(i % 80 < 3 ? b::a : i % 80 >= 40 && i % 80 < 43 ? b::start : 0u);
    check(rig.settle() && lower(rig.engine->stage_name()) == "stagml11" && facing(), "leaving it comes back to him");

    Rig central(data, "first_central");
    tell(central);
    check(central.enter("stagml12", 0) && !keeper::stands(*central.engine), "only the Terminal Area has him");
}

// The open window's title, "" without one.
std::string title(Rig& rig) {
    dw4::engine::FrameCamera camera;
    dw4::engine::Vec4f clear;
    dw4::engine::ShadowFrame shadow;
    std::vector<dw4::engine::DrawItem> items;
    rig.engine->render(items, camera, clear, &shadow);
    const auto* text = rig.engine->get<dw4::engine::TextCtlManager>();
    for (const auto& item : items) {
        if (!item.geometry) continue;
        const auto line = text->line_of(item.geometry);
        if (!line || line->layer != "STWINFONT12" || !line->text) continue;
        std::string out;
        for (const auto c : *line->text) out += char(c);
        if (!out.empty() && out != " ") return out;
    }
    return "";
}

// The words shown on the layers whose name starts so.
std::vector<std::string> lines(Rig& rig, std::string_view layer) {
    dw4::engine::FrameCamera camera;
    dw4::engine::Vec4f clear;
    dw4::engine::ShadowFrame shadow;
    std::vector<dw4::engine::DrawItem> items;
    rig.engine->render(items, camera, clear, &shadow);
    const auto* text = rig.engine->get<dw4::engine::TextCtlManager>();
    std::vector<std::string> out;
    for (const auto& item : items) {
        if (!item.geometry) continue;
        const auto line = text->line_of(item.geometry);
        if (!line || !line->layer.starts_with(layer) || !line->text) continue;
        std::string words(std::string(line->layer) + "/" + std::string(line->name) + ": ");
        for (const auto c : *line->text) words += char(c);
        out.push_back(words);
    }
    return out;
}

void shop(const std::filesystem::path& data) {
    Rig rig(data, "first_shop");
    tell(rig);
    rig.engine->flags()[321] = 1; // the Junk Shop's barrier is open
    if (!check(rig.enter("stagml11", travel::kFirstPoint + shops::kPlace), "shop: the stage")) return;
    check(shops::stands(*rig.engine) && keeper::stands(*rig.engine), "both keepers stand at the gate");
    const auto facing = [&] { return flat(rig.position(), shops::kPosition) < 14; };
    check(facing(), "his fast travel place is in front of him");
    const auto talk = [&] {
        rig.press(b::a, 80);
        rig.press(b::a, 60);
        rig.press(b::a, 0);
        for (int i = 0; i < 400 && title(rig) != "Shops"; ++i) rig.step();
        rig.idle(60);
        return title(rig) == "Shops";
    };
    if (!check(talk(), "A opens his list")) return;
    // Every shop with a window of its own: it opens, B leads back to the list
    // on the same row.
    std::set<std::string> titles;
    const auto list = shops::shops();
    for (std::size_t row = 0; row + 1 < list.size(); ++row) {
        const std::string name = list[row].name;
        check(list[row].open(*rig.engine), name + ": open");
        rig.press(b::a, 0);
        for (int i = 0; i < 400 && (title(rig) == "Shops" || title(rig).empty()); ++i) rig.step();
        rig.idle(90);
        const auto shown = title(rig);
        std::cout << "shop: " << name << ": " << shown << '\n';
        check(rig.window() && !shown.empty() && titles.insert(shown).second, name + ": its own window");
        for (int i = 0; i < 12 && title(rig) != "Shops"; ++i) rig.press(b::b, 70);
        if (!check(title(rig) == "Shops", name + ": back to the list")) return;
        rig.idle(60);
        rig.press(b::down, 30);
    }
    // The tables that came from the two other parts.
    auto* windows = rig.engine->get<dw4::engine::SubWindowManager>();
    for (const int program : {6, 7, 8}) {
        const auto* stock = windows->shop_stock(program);
        std::set<int> different;
        for (const auto& entry : *stock)
            if (entry) different.insert(int(entry->pack()));
        check(different.size() > 1, "stock " + std::to_string(program) + ": more than one ware");
    }
    // The cards: their own stage, and back to him.
    rig.press(b::a, 0);
    for (int i = 0; i < 1200 && lower(rig.engine->stage_name()) != "stagis11"; ++i) rig.step();
    if (!check(lower(rig.engine->stage_name()) == "stagis11", "Card Keeper: the cards' stage")) return;
    rig.idle(400);
    rig.press(b::down, 30); // Exit
    rig.press(b::a, 0);
    for (int i = 0; i < 1200 && lower(rig.engine->stage_name()) == "stagis11"; ++i) rig.step();
    check(rig.settle() && lower(rig.engine->stage_name()) == "stagml11" && facing(), "leaving it comes back to him");
    // B on the list ends it; the player walks again.
    if (!check(talk(), "he opens it again")) return;
    rig.press(b::b, 0);
    check(rig.settle(900) && !rig.window() && rig.model()->control_enabled, "B leaves");
    // A shop the story shuts cannot be picked.
    rig.engine->flags()[573] = 1;
    if (!check(talk(), "and with a shop shut")) return;
    rig.press(b::a, 120);
    check(title(rig) == "Shops", "a shut shop does not open");
    rig.press(b::b, 0);
    check(rig.settle(900), "and B leaves");

    // The Digi-Lab from level 16 on: the Rookie its own keeper gives, once.
    rig.engine->flags()[573] = 0;
    rig.player().stats.level = 16;
    const int gift = 3 - rig.player().stats.species; // (Agumon's is Dorumon)
    check(rig.player().stats.species == 0 && !rig.player().base_isuse[std::size_t(gift)], "Agumon without Dorumon");
    if (!check(talk(), "the list at level 16")) return;
    for (int i = 0; i < 8; ++i) rig.press(b::down, 20);
    rig.press(b::a, 0);
    for (int i = 0; i < 1500 && !(rig.player().base_isuse[std::size_t(gift)] && rig.model()->control_enabled && !rig.window()); ++i)
        rig.step(i % 60 < 3 && rig.engine->demo().running() ? b::a : 0u);
    check(rig.player().base_isuse[std::size_t(gift)] && rig.settle(900) && !rig.window(), "it is told and given");

    // A digivolution there: the film, or without it, and back to him.
    for (const bool film : {false, true}) {
        auto& counters = rig.engine->counters();
        for (int slot = 0; slot < 4; ++slot) counters[slot + 8] = rig.sys().players[std::size_t(slot)].stats.species;
        counters[8] = 2; // (another form on entry)
        std::set<std::string> seen;
        shops::leave_lab(*rig.engine, film);
        for (int i = 0; i < 9000 && !(seen.size() > (film ? 1u : 0u) && lower(rig.engine->stage_name()) == "stagml11"); ++i) {
            rig.step();
            if (i > 60 || lower(rig.engine->stage_name()) != "stagml11") seen.insert(lower(rig.engine->stage_name()));
        }
        check(seen.count("stagml14") == (film ? 1u : 0u) && !seen.count("stagml12"), film ? "the film plays" : "no film");
        check(rig.settle(9000) && lower(rig.engine->stage_name()) == "stagml11" && facing() && !rig.engine->flag_on(364),
              "back in front of him from the Digi-Lab");
    }

    Rig central(data, "first_shop2");
    tell(central);
    check(central.enter("stagml12", 0) && !shops::stands(*central.engine), "only the Terminal Area has him");
}

// Heal & Save: one Gate Disk, everybody full, the save room, back to the pad.
void heal_save(const std::filesystem::path& data) {
    namespace hole = dw4::engine::hole;
    Rig rig(data, "first_heal_save", 2);
    tell(rig);
    rig.engine->flags()[117] = 1; // (the pad has power)
    rig.engine->cheats().play_rules = dw4::engine::play_rule::kHoleServices | dw4::engine::play_rule::kQuickMenus;
    if (!check(rig.enter("dng102b2", 2), "heal: a dungeon at its Security Hole")) return;
    auto& e = *rig.engine;
    const dw4::engine::ModelCtrlManager::ModelRam* pad = nullptr;
    for (const auto& m : e.get<dw4::engine::ModelCtrlManager>()->rams())
        if (m->info_name == "g_security" && m->generated && m->node) pad = m.get();
    if (!check(pad != nullptr, "heal: the pad")) return;
    const auto stand = [&](int slot) {
        auto& matrix = rig.model(slot)->node->matrix;
        for (int j = 0; j < 3; ++j) matrix(3, j) = pad->node->matrix(3, j);
    };
    stand(0);
    rig.idle(90);
    if (!check(hole::offered(e, 0), "heal: one player on the pad is enough")) return;
    const auto place = rig.position();
    const auto way = e.gate_way_back();
    check(way && lower(way->first) == "dng102b2" && way->second == 2, "the pad's script names the way back");
    for (int slot = 0; slot < 2; ++slot) {
        rig.player(slot).hp = 1;
        rig.player(slot).mp = 1;
        rig.player(slot).disk_count(hole::kGateDisk) = 0;
    }
    check(!hole::can_save(e, 0), "not without a Gate Disk");
    rig.player(0).disk_count(hole::kGateDisk) = 2;
    check(hole::can_save(e, 0) && !hole::can_save(e, 1), "the asking player's own disk counts");
    const auto ask = [&] {
        rig.press(b::down, 100);
        for (int i = 0; i < 3; ++i) rig.press(b::down);
        rig.press(b::a, 70);
    };
    ask();
    rig.press(b::down); // No
    rig.press(b::a, 70);
    check(rig.window() && rig.player().disk_count(hole::kGateDisk) == 2, "No goes back and costs nothing");
    for (int i = 0; i < 4 && rig.window(); ++i) rig.press(b::b, 70);
    rig.idle(30);
    ask();
    rig.press(b::a, 0);
    for (int i = 0; i < 1500 && lower(e.stage_name()) != "stagis12"; ++i) rig.step();
    if (!check(lower(e.stage_name()) == "stagis12", "Yes opens the save room")) return;
    check(rig.player(0).disk_count(hole::kGateDisk) == 1 && rig.player(1).disk_count(hole::kGateDisk) == 0, "one Gate Disk is gone");
    rig.idle(60);
    for (int slot = 0; slot < 2; ++slot)
        check(rig.player(slot).hp == rig.player(slot).max_hp && rig.player(slot).mp == rig.player(slot).max_mp && rig.player(slot).hp > 1,
              "player " + std::to_string(slot + 1) + " is healed");
    rig.idle(200);
    // Both: "Do not save.", the way back, START.
    const auto both = [&](std::uint32_t button) {
        auto pads = rig.pads();
        pads[0].buttons = pads[1].buttons = button;
        rig.step(pads);
    };
    for (int i = 0; i < 33; ++i) both(i < 3 ? b::down : 0u);
    std::set<std::string> said;
    for (int i = 0; i < 6000 && lower(e.stage_name()) == "stagis12"; ++i) {
        both(i % 80 < 3 ? b::a : i % 80 >= 40 && i % 80 < 43 ? b::start : 0u);
        if (i % 80 == 39) for (const auto& line : lines(rig, "CHRSELFONT")) said.insert(line);
    }
    const auto told = [&](std::string_view words) {
        return std::any_of(said.begin(), said.end(), [&](const std::string& line) { return line.find(words) != line.npos; });
    };
    for (const auto& line : said)
        if (line.find("eturn") != line.npos) std::cout << "save room: " << line << '\n';
    check(told("Return to the field?") && told("Return to the field.") && !told("lobby"), "the question names the field");
    check(rig.settle() && lower(e.stage_name()) == "dng102b2", "leaving it comes back to the dungeon");
    std::cout << "pad " << place.x << ' ' << place.z << " back at " << rig.position().x << ' ' << rig.position().z << '\n';
    check(flat(rig.position(), place) < 60, "at the pad");
    check(!hole::saving(e) && *rig.sys().gate_stage_name == "GateOff", "the way back is used up");
}

// One player picks something up: everybody gets the same.
void shared(const std::filesystem::path& data) {
    Rig rig(data, "first_shared", 3);
    tell(rig);
    if (!check(rig.enter("dng102b1", 0), "shared: a field")) return;
    rig.idle(60);
    auto& e = *rig.engine;
    const auto drop = [&](const char* model, int table, int record) {
        dw4::engine::Packet space;
        e.messenger().send(e, "MODELCTRL", model, -1, "FIND_SPACE", space);
        dw4::engine::Packet p;
        p.ints = {record, table};
        const auto at = rig.position(0);
        p.vectors = {at};
        e.messenger().send(e, "MODELCTRL", model, space.integer(0, 0), "GENERATE", p);
    };
    const auto take = [&] {
        rig.idle(120);
        rig.press(b::a, 60);
    };
    for (int slot = 0; slot < 3; ++slot) rig.player(slot).bits = rig.player(slot).xdata = 0;
    rig.player(2).hp = 0; // (fallen: he gets his share too)
    const auto* db = e.get<dw4::engine::DatabaseManager>();
    drop(db->text("insItem", 0, "MODEL").c_str(), 1, 0);
    rig.idle(200);
    check(rig.player(0).bits > 0 && rig.player(1).bits == rig.player(0).bits && rig.player(2).bits == rig.player(0).bits, "Bits: the same for all three");
    drop(db->text("insItem", 2, "MODEL").c_str(), 1, 2);
    rig.idle(200);
    check(rig.player(0).xdata == 20 && rig.player(1).xdata == 20 && rig.player(2).xdata == 20, "X-Data: the same for all three");
    std::array<std::size_t, 3> had{};
    for (int slot = 0; slot < 3; ++slot) had[std::size_t(slot)] = rig.player(slot).devices.size();
    rig.player(1).devices.resize(36);
    drop("g_000weapon", 3, 25);
    take();
    check(rig.player(0).devices.size() == had[0] + 1 && rig.player(2).devices.size() == had[2] + 1, "a weapon for the others");
    if (rig.player(0).devices.size() > had[0] && !rig.player(1).bank_devices.empty()) {
        const auto &own = rig.player(0).devices.back(), &banked = rig.player(1).bank_devices.back(), &third = rig.player(2).devices.back();
        check(banked.type == own.type && banked.record == own.record, "the same item, in the bank of the one with a full folder");
        // Since 1.3.0 everybody's own roll of +N and Mods, the original's (at
        // level 300 one in four has a +N; at level 1 next to none).
        rig.player(0).stats.level = 300;
        rig.player(0).stats.exp = GameSystem::level_start_exp(300);
        std::set<std::uint32_t> words{own.pack(), banked.pack(), third.pack()};
        for (int i = 0; i < 8 && words.size() < 2; ++i) {
            drop("g_000weapon", 3, 25);
            take();
            words.insert(rig.player(0).devices.back().pack());
            words.insert(rig.player(2).devices.back().pack());
        }
        check(words.size() > 1, "each with attributes of its own");
    }
    else check(false, "the full folder's copy is in the bank");
}

// The C-stick turns a standing player without a step.
void turning(const std::filesystem::path& data) {
    Rig rig(data, "first_turn");
    tell(rig);
    if (!check(rig.enter("dng102b1", 0), "turn: a field")) return;
    rig.idle(60);
    const auto at = rig.position();
    const auto hold = [&](float x, float y, int steps) {
        for (int i = 0; i < steps; ++i) {
            auto pads = rig.pads();
            pads[0].right = {x, y};
            rig.step(pads);
        }
    };
    const auto apart = [](float a, float b) { return std::fabs(std::remainder(a - b, 360.0f)); };
    hold(1, 0, 80);
    const float right = rig.yaw();
    hold(-1, 0, 80);
    const float left = rig.yaw();
    check(apart(right, left) > 175, "from the right to the left");
    check(flat(rig.position(), at) < 0.01f && rig.model()->seq_name == "SQ_WAIT", "without a step");
    // Let go halfway: it stays between the eight directions.
    hold(1, 0, 10);
    rig.idle(2);
    const float half = rig.yaw();
    rig.idle(60);
    check(apart(half, left) > 20 && apart(half, left) < 60 && apart(half, rig.yaw()) < 0.01f, "letting go stops it there");
    // The button: the walking stick becomes the C-stick, but not in a window.
    dw4::PadSample pad;
    pad.left = {1, 0};
    dw4::game::turn_in_place(pad, *rig.engine, 0);
    check(pad.left == dw4::PadStick{} && pad.right == dw4::PadStick{1, 0}, "the button lends the walking keys");
    rig.press(b::start, 60);
    pad = {};
    pad.left = {1, 0};
    dw4::game::turn_in_place(pad, *rig.engine, 0);
    check(rig.window() && pad.left == dw4::PadStick{1, 0}, "a window keeps them");
    for (int i = 0; i < 5 && rig.window(); ++i) rig.press(b::b, 60);
    // Walking wins, at its own speed.
    for (int i = 0; i < 30; ++i) {
        auto pads = rig.pads();
        pads[0].left.y = 1;
        pads[0].right.x = 1;
        rig.step(pads);
    }
    check(flat(rig.position(), at) > 1 && rig.model()->turn_rate_y == 7.0f, "the walking stick walks as before");
}

// Two players: START opens each his own window while the stage is paused.
void party(const std::filesystem::path& data) {
    Rig rig(data, "first_party", 2);
    tell(rig);
    if (!check(rig.enter("dng102b1", 0), "party: a field")) return;
    rig.idle(60);
    auto* windows = rig.engine->get<dw4::engine::SubWindowManager>();
    const auto model = [&] { return rig.engine->get<dw4::engine::ModelCtrlManager>(); };
    const auto both = [&](std::uint32_t one, std::uint32_t two, int wait) {
        for (int i = 0; i < 3 + wait; ++i) {
            auto pads = rig.pads();
            if (i < 3) {
                pads[0].buttons = one;
                pads[1].buttons = two;
            }
            rig.step(pads);
        }
    };
    both(0, b::start, 80);
    check(windows->party_open() && windows->own_window_open(1) && !windows->own_window_open(0) && !windows->shared_window_open(),
          "START of player 2 opens his alone");
    check(model()->player(0)->frozen && model()->player(1)->frozen, "the stage is paused");
    both(b::start, 0, 80);
    check(windows->own_window_open(0) && windows->own_window_open(1), "player 1 joins with his");
    // Each picture has its own window, with its own page.
    std::set<const dw4::engine::Node*> nodes[2];
    const auto pictures = [&] {
        for (int slot = 0; slot < 2; ++slot) {
            rig.engine->set_view_slot(slot);
            std::vector<dw4::engine::DrawItem> items;
            dw4::engine::FrameCamera camera;
            dw4::engine::Vec4f clear;
            dw4::engine::ShadowFrame shadow;
            rig.engine->render(items, camera, clear, &shadow);
            nodes[slot].clear();
            for (const auto& item : items) nodes[slot].insert(item.node);
        }
        rig.engine->set_view_slot(0);
    };
    const auto print = rig.engine->net_fingerprint();
    pictures();
    std::size_t common = 0;
    for (const auto* node : nodes[0]) common += nodes[1].count(node);
    check(nodes[0].size() > 20 && nodes[1].size() > 20 && common * 4 < nodes[0].size(), "two windows, two pictures");
    check(rig.engine->net_fingerprint() == print, "looking at both changes nothing");
    // Both pads at once: player 1 opens a page while player 2 closes.
    const auto before = rig.sys().players[1].hp;
    both(b::a, b::b, 90);
    check(windows->own_window_open(0) && !windows->own_window_open(1), "player 2 closes, player 1 goes on");
    check(model()->player(1)->frozen, "still paused");
    both(0, b::start, 80);
    check(windows->own_window_open(1), "and opens it again");
    for (int i = 0; i < 8 && windows->window_open(); ++i) both(b::b, b::b, 70);
    check(!windows->party_open() && !windows->window_open() && !model()->player(0)->frozen && !model()->player(1)->frozen, "the last one ends the pause");
    check(rig.sys().players[1].hp == before, "nothing happened meanwhile");
    const auto at = rig.position(1);
    for (int i = 0; i < 40; ++i) {
        auto pads = rig.pads();
        pads[1].left.y = -1;
        rig.step(pads);
    }
    check(flat(rig.position(1), at) > 1, "player 2 walks again");
    // A save state after it, into a stage that never had the windows.
    const auto snapshot = rig.engine->stage_name();
    check(rig.settle(600) && lower(snapshot) == "dng102b1", "and the stage goes on");
}

void marks(const std::filesystem::path& data) {
    Rig rig(data, "first_marks");
    if (!check(rig.enter("dng102b1", 0), "marks: a field")) return;
    auto* models = rig.engine->get<dw4::engine::ModelCtrlManager>();
    dw4::engine::ModelCtrlManager::ModelRam* enemy = nullptr;
    // An enemy of the stage's, set in front of the player.
    for (int i = 0; i < 1200 && !enemy; ++i) {
        auto pads = rig.pads();
        pads[0].left.y = 1;
        rig.step(pads);
        for (const auto& ram : models->rams())
            if (ram->category == "ENEMY" && ram->generated && ram->node && ram->hp > 0 && ram->hit && !ram->hit->boxes.empty()) enemy = ram.get();
    }
    rig.idle(30);
    if (!check(enemy && enemy->node, "an enemy came")) return;
    const dw4::game::LocalSlots slots;
    rig.player().stats.weapon_skill_no = 4;
    const auto print = rig.engine->net_fingerprint();
    dw4::game::CombatMarks marks;
    enemy->hp = enemy->max_hp;
    marks.capture(*rig.engine, slots, true, true);
    check(marks.bars(1).empty(), "an unhurt enemy has no bar");
    check(marks.beams(1).size() == 1, "a pistol has its line");
    enemy->hp = std::max(1, enemy->max_hp / 2);
    marks.capture(*rig.engine, slots, true, true);
    const auto bars = marks.bars(1);
    check(bars.size() == 1 && std::fabs(bars[0].ratio - float(enemy->hp) / float(enemy->max_hp)) < 1e-4f, "a hurt one has");
    check(!bars.empty() && bars[0].at.y > enemy->node->matrix(3, 1), "over it");
    enemy->hp = enemy->max_hp;
    check(rig.engine->net_fingerprint() == print, "reading them changes nothing of the game");
    const auto at = rig.position();
    const float yaw = rig.yaw() * 3.14159265f / 180.0f;
    enemy->node->matrix = dw4::engine::translation(at.x + std::sin(yaw) * 25, at.y, at.z + std::cos(yaw) * 25);
    marks.capture(*rig.engine, slots, true, true);
    const auto beams = marks.beams(1);
    check(beams.size() == 1 && beams[0].on_enemy && dw4::engine::length(beams[0].to - beams[0].from) < 30, "the line ends at the enemy in its way");
    rig.player().stats.weapon_skill_no = 0;
    marks.capture(*rig.engine, slots, true, true);
    check(marks.beams(1).empty(), "no line for another weapon");
    marks.capture(*rig.engine, slots, false, false);
    check(marks.empty(), "both off");
}

} // namespace

int main(int argc, char** argv) {
    curve();
    segments();
    if (const auto data = test_data(argc, argv); !data.empty()) {
        shared(data);
        heal_save(data);
        shares(data);
        gate(data);
        shop(data);
        turning(data);
        party(data);
        marks(data);
    } else {
        std::cout << "first_changes: no game data, the data parts are left out\n";
    }
    return finish("first_changes");
}
