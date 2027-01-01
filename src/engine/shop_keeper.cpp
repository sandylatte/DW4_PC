#include "dw4/engine/shop_keeper.hpp"

#include "keeper_talk.hpp"
#include "playable_forms.hpp"
#include "dw4/engine/lobby_travel.hpp"
#include "dw4/packages.hpp"

#include <algorithm>
#include <array>

namespace dw4::engine {

// The infos of the Central Area and the Shop Area their windows need.
void Engine::load_shop_parts() {
    struct Donor {
        const char* stage;
        std::span<const std::string_view> names;
        bool scenes;
    };
    static constexpr std::string_view central[] = {"coweapon", "coarmor1", "coarmor2", "j_shback", "j_shbase", "j_shwin"};
    static constexpr std::string_view shops[] = {"shopWeapon", "shopArmor", "shopChip", "shopDisk", "shopJunk"};
    // (attach_scene_root: into the layer groups that are there, not beside them.)
    struct Joining {
        bool& on;
        ~Joining() { on = false; }
    } joining{spawn_registering_};
    spawn_registering_ = true;
    for (const Donor& donor : {Donor{"stagml12", central, true}, Donor{"stagml13", shops, false}}) {
        try {
            const auto package = load_package_descriptor(resources_, std::string(donor.stage) + ".igb");
            for (const auto& part : package.members) {
                if (part.suffix == "/s") continue; // the sounds
                const auto document = std::make_shared<const IgbDocument>(read_package_member(resources_, part));
                if (!document->info_list_reference) continue;
                std::vector<ObjectView> found;
                for (const auto& element : document->object_list(*document->info_list_reference)) {
                    if (!element) continue;
                    const ObjectView info(document.get(), *element);
                    const auto type = info.type();
                    // The two layer groups the window models hang in. (Every
                    // model there lies behind a switch only its ACTIONs open.)
                    if (type == "igSceneInfo" && donor.scenes)
                        if (const auto root = info.ref(5); root && (root.str(2) == "WN02" || root.str(2) == "WN03")) found.push_back(info);
                    if (type != "beDBManagerInfo" && type != "beModelCtrlInfo" && type != "beAction2Info" && type != "beTextureCtrlInfo") continue;
                    if (std::find(donor.names.begin(), donor.names.end(), info.str(2)) != donor.names.end()) found.push_back(info);
                }
                if (found.empty()) continue;
                files_.push_back({std::string(donor.stage) + part.specifier, document, true}); // (the views' owner)
                for (const auto& info : found) register_info(info);
            }
        } catch (const std::exception& error) {
            log(std::string("shop keeper: ") + donor.stage + ": " + error.what());
        }
    }
}

namespace shop_keeper {
namespace {
using keeper::living;
using travel::kFirstPoint;

// The flags the keepers' own scripts of stagML12 and stagML13 ask.
bool day(const Engine& e) { return !e.flag_on(1); } // flag 1: the first visit, everything under maintenance
bool bank(const Engine& e) { return e.flag_on(1) || !e.flag_on(572); }

// (The original programs' numbers.)
constexpr std::array<Shop, 12> kShops{{
    {"Weapon Shop", 6, [](const Engine& e) { return day(e) && !e.flag_on(573); }},
    {"Armor Shop", 7, [](const Engine& e) { return day(e) && !e.flag_on(574); }},
    {"Chip Shop", 8, day},
    {"Disk Shop", 5, day},
    {"Junk Shop", kJunk, [](const Engine& e) { return e.flag_on(321) && !e.flag_on(575) && !e.flag_on(594); }},
    {"Bank Keeper", 3, bank},
    // (The bank's two halves at once, by the Security Holes' window; the story
    // does not shut those either.)
    {"Item Storage", kItemBank, [](const Engine&) { return true; }},
    {"Bit Bank", kBitBank, [](const Engine&) { return true; }},
    {"Digi-Lab", kLab, [](const Engine& e) { return day(e) && !e.flag_on(409); }},
    {"X-Data Keeper", 1, day},
    {"Appraisal Keeper", 4, day},
    {"Card Keeper", kCards, day},
}};

bool here(const Engine& engine) { return !engine.online().enabled && travel::part_of(engine.stage_name()) == travel::Part::terminal; }

// sin_digi.lua: from level 16 on the Digi-Lab gives each Rookie a second one.
int gift_of(int species) {
    static constexpr int gifts[] = {3, 2, 0, 1}; // Agumon, Veemon, Guilmon, Dorumon
    return species >= 0 && species < 4 ? gifts[species] : -1;
}
bool give_rookie(Engine& engine, int player) {
    auto* sys = engine.get<GameSystem>();
    if (!sys) return false;
    auto& p = sys->players[std::size_t(player)];
    const int gift = p.stats.level >= 16 ? gift_of(p.stats.species) : -1;
    if (gift < 0 || playable_forms::reached(engine, player, p, gift)) return false;
    p.base_isuse[std::size_t(gift)] = 1;
    if (engine.port_events_enabled()) engine.port_event({PortEvent::Kind::form_reached, player, gift, 0, {}});
    static constexpr const char* names[] = {"Agumon", "Veemon", "Guilmon", "Dorumon"};
    keeper::Talk t{kModel, kIndex, player};
    t.set("PLAYER", std::nullopt, -1, "OFCTRL");
    t.open(living(engine, "i_bgclear", 0));
    t.say("No! Hold on. Your digital DNA\nis Digivolve positive. . .");
    t.say("It's confirmed. Congratulations.\nYour DNA has learned a new\nDigivolve Technique.");
    t.say(std::string("Obtained the Digivolve Technique\n") + names[gift] + "!");
    t.say("Good job. Keep up the good work.\nWe'll be cheering you on.");
    t.close();
    engine.demo().start(std::move(t.work));
    return true;
}

} // namespace

std::span<const Shop> shops() { return kShops; }

bool stands(const Engine& engine) { return here(engine) && living(engine, kModel, kIndex); }

void place(Engine& engine) {
    if (!here(engine) || stands(engine)) return;
    engine.load_shop_parts();
    Packet packet;
    packet.vectors = {kPosition, Vec3f{0, kYaw, 0}};
    engine.messenger().send(engine, "MODELCTRL", kModel, kIndex, "GENERATE", packet);
}

bool talk(Engine& engine, std::string_view script, int player) {
    if (script != std::string(kModel) + "_" + std::to_string(kIndex) + ".lua" || !stands(engine)) return false;
    keeper::Talk t{kModel, kIndex, std::clamp(player, 0, 3)};
    t.open(living(engine, "i_bgclear", 0));
    t.say("Welcome! I can connect you to\nevery shop of the lobby from here.");
    t.put_away(); // (then as weaponshop.lua)
    t.set("PLAYER", std::nullopt, -1, "ONCTRL");
    t.set("ENEMY", std::nullopt, -1, "ONCTRL");
    t.set("SUBWND", std::nullopt, 0, "GENERATE", std::string(kProgramName) + "/I<" + std::to_string(t.player) + ">");
    engine.demo().start(std::move(t.work));
    return true;
}

void enter(Engine& engine, int player, int row) {
    if (row < 0 || row >= int(kShops.size()) || !stands(engine) || !kShops[std::size_t(row)].open(engine)) return leave(engine);
    const int program = kShops[std::size_t(row)].program;
    // (These two lead into another stage and back: everybody goes, LAN.)
    if ((program == kCards || program == kLab) && !engine.party_together(player)) {
        engine.report_party_apart(player);
        return leave(engine);
    }
    if (program == kCards) { // cardshop.lua
        keeper::Talk t{kModel, kIndex, player};
        t.to_stage("stagIS11", kFirstPoint + kPlace);
        engine.demo().start(std::move(t.work));
        return;
    }
    if (program == kLab) {
        if (give_rookie(engine, player)) return leave(engine);
        // digilabshop.lua: the forms the film compares with.
        if (const auto* sys = engine.get<GameSystem>())
            for (int slot = 0; slot < 4; ++slot)
                if (sys->players[std::size_t(slot)].joined) engine.counters()[slot + 8] = sys->players[std::size_t(slot)].stats.species;
    }
    static constexpr const char* names[] = {"", "XDATA", "LABO", "BANK", "CNOS", "DISK", "WPU", "APU", "CHIP", "JUNK", "CARD", "TRAVEL", "HOLE", "LOBBY_DIGIVOLVE", "SHOPS",
                                         "ITEM_BANK", "BIT_BANK"}; // (subwnd.cpp's programs)
    Packet window;
    window.ints.push_back(player);
    window.strings.emplace_back(names[program]);
    engine.messenger().send(engine, "SUBWND", std::nullopt, 0, "GENERATE", window);
}

void leave(Engine& engine) {
    // (Both parts' shopexit.lua; flag 364 is the film's, flag 3 the alarm.)
    if (engine.flag_on(364)) return;
    for (const char* name : engine.flag_on(3) ? std::array{"AM_OFNI2", "QS_HURRY"} : std::array{"AM_LOBBY", "ST_LOBBY"}) {
        Packet sound;
        sound.strings.emplace_back(name);
        engine.messenger().send(engine, "SOUND", std::nullopt, -1, "PLAY", sound);
    }
}

void leave_lab(Engine& engine, bool film) {
    auto* sys = engine.get<GameSystem>();
    bool digivolved = false;
    for (int slot = 0; slot < 4 && sys; ++slot) {
        const auto& p = sys->players[std::size_t(slot)];
        digivolved = digivolved || (p.joined && p.stats.species != engine.counters()[slot + 8]);
    }
    if (!film || !digivolved) {
        engine.flags()[364] = 0;
        engine.lobby_depart(travel::part_stage(travel::Part::terminal), kFirstPoint + kPlace);
        return;
    }
    // demo_digilab.lua: HP and MP full, then the film's stage.
    engine.flags()[364] = 1;
    for (int slot = 0; slot < 4; ++slot) {
        const auto& p = sys->players[std::size_t(slot)];
        if (!p.joined) continue;
        sys->change_hp(engine, slot, p.max_hp);
        sys->change_mp(engine, slot, p.max_mp);
    }
    keeper::Talk t{kModel, kIndex, 0};
    t.set("PLAYER", std::nullopt, -1, "OFCTRL");
    t.set("MODELCTRL", "i_fadewn01", 0, "GENERATE", "SQ_BLOUT00");
    t.set("PLAYERPOINT", std::nullopt, -1, "SETGENERATEPOS", "I<" + std::to_string(kFirstPoint + kPlace) + ">", 30);
    t.set("STAGECTL", std::nullopt, -1, "NEXTSTAGE", "stagML14", 30);
    engine.demo().start(std::move(t.work));
}

bool came_from(const Engine& engine) {
    if (engine.online().enabled) return false;
    const auto* points = engine.get<PlayerPointManager>();
    return points && points->point_no() == kFirstPoint + kPlace;
}

} // namespace shop_keeper
} // namespace dw4::engine
