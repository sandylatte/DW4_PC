// The shared cards of a LAN session (save::CardStore::session, docs/SAVES.md):
// a card per player behind the menus' two slot lines. Without game data the
// store and its slot lines; with it (DW4_TEST_DATA) four players at the real
// title, each calling their own save, and all four saving in the save room.
#include "dw4/card_store.hpp"
#include "dw4/engine/engine.hpp"
#include "dw4/engine/managers.hpp"
#include "dw4/engine/save_menu.hpp"
#include "dw4/pad.hpp"
#include "dw4/save_data.hpp"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
namespace button = dw4::pad_button;
namespace fs = std::filesystem;
using dw4::save::CardStore;

int checks = 0;
void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}

std::vector<std::uint8_t> card(std::uint32_t unique, const std::string& name) {
    dw4::save::Record r;
    r.blank = false;
    r.used = true;
    r.unique = unique;
    r.digimon = "p_dorumon";
    r.name = dw4::save::name_to_card(name);
    r.level = 12;
    r.hp = r.max_hp = 160;
    r.devices.fill(-1);
    r.disks.fill(-1);
    r.bank.fill(-1);
    r.power_socket.fill(-1);
    r.power_pocket.fill(-1);
    r.main_slot = r.sub_slot = -1;
    r.main_pocket.fill(-1);
    r.base_level.fill(1);
    const auto file = dw4::save::write_file(std::vector<std::uint8_t>(dw4::save::kHeaderSize), std::span(&r, 1));
    const auto head = dw4::save::encode_gci_entry({});
    std::vector<std::uint8_t> gci(head.begin(), head.end());
    gci.insert(gci.end(), file.begin(), file.end());
    return gci;
}

std::array<dw4::save::Record, 4> boxes(const CardStore& store, int slot) {
    const auto gci = store.read(slot);
    check(gci.has_value(), "card " + std::to_string(slot) + " holds a save");
    const auto records = dw4::save::read_file(std::span(*gci).subspan(dw4::save::kGciEntrySize));
    check(records && records->size() == 4, "card " + std::to_string(slot) + " reads");
    return {(*records)[0], (*records)[1], (*records)[2], (*records)[3]};
}

void slot_lines(const fs::path& root) {
    const auto session = CardStore::session(root);
    check(session.cards() == 4 && session.kind() == CardStore::Kind::folder, "a session has four cards");
    const char* names[] = {"Card A", "Card B", "Card C", "Card D"};
    for (int slot = 0; slot < 4; ++slot) check(session.slot_folder(slot) == root / names[slot], names[slot]);
    const int own[] = {1, 1, 2, 3}; // slot B: player 2's card, then each player's own
    for (int player = 0; player < 4; ++player)
        check(session.player_card(player, 0) == 0 && session.player_card(player, 1) == own[player], "player " + std::to_string(player + 1) + "'s slot lines");
    check(session.first_line(0) == 0 && session.first_line(1) == 1 && session.first_line(3) == 1, "a guest's cursor starts on their own save");
    const auto offline = CardStore::folder(root);
    check(offline.cards() == 2 && offline.player_card(2, 1) == 1 && offline.player_card(3, 1) == 1, "offline: the original's two slots for everyone");
    check(offline.first_line(1) == 0 && offline.first_line(3) == 0, "offline: the cursor starts on slot A");
    check(offline.slot_folder(3) == root / "Card B", "offline: no card D");
}

// One button for a panel of the character select, `line` the slot to pick.
std::uint16_t call_button(const dw4::engine::LoadIntf2Manager::PanelView& v, int player, int line) {
    if (v.state == 3) return v.cursor == 1 ? button::a : button::down;
    if (v.state == 6 && v.slot_phase == 1) return v.slot_cursor == line ? button::a : v.slot_cursor < line ? button::down : button::up;
    return v.state == 8 && player == 0 ? button::start : button::a;
}

void four_players(const fs::path& data, const fs::path& root) {
    const auto store = CardStore::session(root);
    std::string error;
    for (int slot = 0; slot < 4; ++slot)
        check(store.write(slot, card(100u + unsigned(slot), std::string("Player") + char('A' + slot)), &error), "the test card: " + error);
    dw4::engine::Engine engine(data);
    engine.set_card_store(store);
    engine.request_stage("stagis10");
    auto* sys = engine.get<dw4::engine::GameSystem>();
    // Everyone confirms before player 1's START: player 1 plays the title.
    int calm = 0;
    for (int i = 0; i < 12000 && calm < 60; ++i) {
        std::array<dw4::PadSample, 4> pads{};
        const bool title = engine.stage_name() == "stagis10" || engine.stage_name() == "stagIS10";
        const auto* panels = engine.get<dw4::engine::LoadIntf2Manager>();
        int ready = 0;
        for (int p = 1; p < 4; ++p) {
            const auto v = panels ? panels->panel(p) : std::nullopt;
            if (v && v->state == 8 && v->sub == 1) ++ready;
        }
        for (int p = 0; p < 4; ++p) {
            auto& pad = pads[std::size_t(p)];
            pad.connected = true;
            if (!title || engine.loading() || i % 40 != p * 10) continue;
            const auto v = panels ? panels->panel(p) : std::nullopt;
            if (v) pad.buttons = p == 0 && v->state == 8 && ready < 3 ? std::uint16_t(0) : call_button(*v, p, p == 0 ? 0 : 1);
            else if (p == 0) pad.buttons = i % 80 == 0 ? button::start : button::a;
        }
        engine.step(pads);
        if (!engine.held()) engine.traverse_scene();
        if (!title && sys->game_started && !engine.loading()) ++calm;
    }
    std::string where;
    if (const auto* panels = engine.get<dw4::engine::LoadIntf2Manager>())
        for (int p = 0; p < 4; ++p)
            if (const auto v = panels->panel(p)) where += " " + std::to_string(v->state) + "/" + std::to_string(v->sub) + "/" + std::to_string(v->detail);
    check(calm >= 60, "the game started (stage " + engine.stage_name() + ", panels" + where + ")");
    for (int p = 0; p < 4; ++p) {
        const auto& player = sys->players[std::size_t(p)];
        check(player.joined && player.unique == 100u + unsigned(p),
              "player " + std::to_string(p + 1) + " called their own save (" + std::to_string(player.unique) + ")");
        sys->players[std::size_t(p)].bits = 5000 + p;
    }
    // Player 4 has no save file yet (a first LAN game): the save room makes it.
    fs::remove(store.save_path(3));
    engine.set_port_events(true);
    engine.request_stage("stagis12");
    std::array<bool, 4> wrote{};
    int saved = 0;
    for (int i = 0; i < 20000 && saved < 4; ++i) {
        std::array<dw4::PadSample, 4> pads{};
        const auto* panels = engine.get<dw4::engine::SaveIntfManager>();
        for (int p = 0; p < 4; ++p) {
            pads[std::size_t(p)].connected = true;
            if (engine.loading() || i % 40 != p * 10 || wrote[std::size_t(p)]) continue;
            const auto v = panels ? panels->panel(p) : std::nullopt;
            const int line = p == 0 ? 0 : 1;
            pads[std::size_t(p)].buttons = v && v->state == 4 && v->slot_phase == 1 && v->slot_cursor != line ? button::down : button::a;
        }
        engine.step(pads);
        if (!engine.held()) engine.traverse_scene();
        for (const auto& event : engine.take_port_events()) {
            if (event.kind != dw4::engine::PortEvent::Kind::card_written || event.extra < 0) continue;
            check(event.value == event.slot, "player " + std::to_string(event.slot + 1) + " wrote card " + std::to_string(event.value));
            if (!wrote[std::size_t(event.slot)]) ++saved;
            wrote[std::size_t(event.slot)] = true;
        }
    }
    check(saved == 4, "all four players saved (" + std::to_string(saved) + ")");
    for (int p = 0; p < 4; ++p) {
        const auto records = boxes(store, p);
        check(records[0].used && records[0].unique == 100u + unsigned(p) && records[0].bits == 5000 + p,
              "card " + std::to_string(p) + " holds its own player's progress");
        for (int box = 1; box < 4; ++box) check(!records[std::size_t(box)].used, "nobody else wrote card " + std::to_string(p));
    }
}
} // namespace

int main(int argc, char** argv) {
    const auto root = fs::temp_directory_path() / "dw4_session_cards_tests";
    fs::remove_all(root);
    int result = 0;
    try {
        slot_lines(root / "GC");
        if (argc > 1 && fs::exists(argv[1])) four_players(argv[1], root / "session");
        else std::cout << "no game data: the played part left out\n";
        std::cout << "session cards: " << checks << " checks passed\n";
    } catch (const std::exception& e) {
        std::cerr << "FAILED: " << e.what() << '\n';
        result = 1;
    }
    fs::remove_all(root);
    return result;
}
