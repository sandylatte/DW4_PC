#include "subwnd_shops.hpp"

#include "dw4/engine/shop_keeper.hpp"

#include <algorithm>
#include <array>
#include <string>

// The Shop Keeper's list, with the frames of the lobby fast travel's window
// (subwnd_travel.cpp). Window::selection is the row picked, -1 for none.
namespace dw4::engine::subwnd {
namespace {
constexpr const char *kList = "STWINFONT14", *kPages = "STWINFONT23", *kMessage = "STWINFONT29";
constexpr std::array<const char*, 12> kLines{"font000", "font001", "font002", "font003", "font004", "font005",
                                             "font006", "font007", "font008", "font009", "font010", "font011"};

// What each keeper does, under the list.
constexpr std::array<std::array<const char*, 2>, 12> kHints{{
    {"Buy and sell weapons.", " "},
    {"Buy and sell Boards and Cores.", " "},
    {"Buy and sell chips.", " "},
    {"Buy and sell disks.", " "},
    {"Donate Bits for better goods.", " "},
    {"Deposit and withdraw", "items and Bits."},
    {"Store or take out weapons,", "armor and chips."},
    {"Deposit and withdraw Bits.", " "},
    {"Digivolve or change equipment.", " "},
    {"Power up with X-Data.", " "},
    {"Identify unknown items.", " "},
    {"Open Booster Packs", "and see your cards."},
}};

struct ShopsWindow final : Window {
    int line{}, chosen = -1;
    bool dimmed{};

    void open(Engine& engine) {
        if (sub == 0) {
            // The talk left its backdrop, which the program's start froze: it could
            // never close.
            model(engine, "i_bgclear", 0, "OFFREEZE");
            add_child<Title00>(engine);
            set_sub(1);
        } else if (sub == 1) {
            if (model_in(engine, "i_stback", 0, "SQ_OPEN")) return;
            layers(engine, false);
            dimmed = true;
            add_child<Title02>(engine);
            open_model(engine, "i_sttitle", 0, "SQ_OPEN", "SQ_CLOSE");
            open_model(engine, "i_stfolder", 0, "SQ_AWINONOPEN", "SQ_CLOSE");
            text(engine, "STWINFONT12", "font000", std::string("Shops"), "LEFT");
            text(engine, "STWINFONT13", "font000", std::string("Lobby"), "LEFT");
            for (const char* at : kLines) text(engine, kList, at, std::string(" "), "LEFT");
            for (int i = 0; i < 2; ++i) text(engine, kPages, kLines[std::size_t(i)], std::string("1"), "RIGHT");
            for (int i = 0; i < 3; ++i) text(engine, kMessage, kLines[std::size_t(i)], std::string(" "), "LEFT");
            set_sub(2);
        } else if (!model_in(engine, "i_messwn", 0, "SQ_STOPEN")) {
            next_state(1);
        }
    }
    void hint(Engine& engine) {
        const bool open = shop_keeper::shops()[std::size_t(line)].open(engine);
        const auto& words = kHints[std::size_t(line)];
        textset(engine, kMessage, kLines[0], std::string(open ? words[0] : "Closed at the moment."));
        textset(engine, kMessage, kLines[1], std::string(open ? words[1] : " "));
        textset(engine, kMessage, kLines[2], std::string("A select    B close"));
    }
    void list(Engine& engine) {
        const auto shops = shop_keeper::shops();
        if (step == 0) {
            auto& select = add_child<SelectE1>(engine);
            line = std::clamp(line, 0, int(shops.size()) - 1);
            for (std::size_t i = 0; i < kLines.size(); ++i) {
                if (i < shops.size()) {
                    const bool open = shops[i].open(engine);
                    textset(engine, kList, kLines[i], std::string(shops[i].name));
                    textctl(engine, kList, kLines[i], open ? "DEFAULTCOLOR" : "CANCELCOLOR");
                    select.enabled.push_back(open ? 1 : 0);
                }
                switch_line(engine, kList, kLines[i], i < shops.size());
            }
            select.position = {-121.0f, 128.0f, 0.0f};
            select.initial = selection = line;
            select.count = int(shops.size());
            hint(engine);
            mark();
            set_step(1);
            return;
        }
        if (child_done()) {
            if (selection >= 0 && !(selection < int(shops.size()) && shops[std::size_t(selection)].open(engine))) {
                set_step(0);
                return;
            }
            chosen = selection;
            next_state(2);
            return;
        }
        if (selection >= 0 && selection < int(shops.size()) && selection != line) {
            line = selection;
            hint(engine);
        }
    }
    void update(Engine& engine) override {
        if (state == 2) {
            for (const char* at : kLines) textctl(engine, kList, at, "DEFAULTCOLOR");
            if (const auto* select = find_child<SelectE1>()) { // closed from outside
                Packet p;
                engine.messenger().send(engine, "SELECTCTRL", select->cursor, player, "REMOVE", p);
            }
            if (dimmed) layers(engine, true);
            dimmed = false;
        }
        if (close_states(engine)) selection = running ? -1 : chosen;
        else if (state == 0) open(engine);
        else list(engine);
    }
};
} // namespace

std::unique_ptr<Window> make_shops_window(int row) {
    static_assert(kHints.size() == 12);
    auto window = std::make_unique<ShopsWindow>();
    window->line = std::max(0, row);
    return window;
}

} // namespace dw4::engine::subwnd
