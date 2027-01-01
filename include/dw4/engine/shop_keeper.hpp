#pragma once

// This fork's Shop Keeper: beside the Save Keeper at the Outside World Gate
// (gate_keeper.hpp) stands a Digi-Elf with every service of the Central Area
// and the Shop Area in one list. The shops are the originals' own windows;
// the stock and appraisal tables they read, which the Terminal Area's package
// lacks, come from the two other parts' packages. A shop the story keeps shut
// is shut here too. Offline and on LAN.
#include "dw4/engine/math.hpp"

#include <span>
#include <string_view>

namespace dw4::engine {

class Engine;

namespace shop_keeper {

inline constexpr const char* kModel = "n_digilff";
inline constexpr int kIndex = 11; // the last of the stage's twelve; its scripts use 0 to 3
inline constexpr Vec3f kPosition{67, 10, -90};
inline constexpr float kYaw = 0;
inline constexpr int kPlace = 10; // his entry of the lobby fast travel's table

// The list's window program (SUBWND GENERATE "SHOPS/I<player>").
inline constexpr int kProgram = 14;
inline constexpr const char* kProgramName = "SHOPS";

struct Shop {
    const char* name;
    int program;                  // the original window program (subwnd.cpp)
    bool (*open)(const Engine&);  // by the story, as his colleague there answers
};
std::span<const Shop> shops();
inline constexpr int kLab = 2, kJunk = 9, kCards = 10, kItemBank = 15, kBitBank = 16; // programs that end in their own way

void place(Engine& engine);
bool stands(const Engine& engine);
bool talk(Engine& engine, std::string_view script, int player);
// The row picked in his list: its window opens (the cards' stage is entered).
void enter(Engine& engine, int player, int row);
// The list closed without a pick: the lobby's own music again (shopexit.lua).
void leave(Engine& engine);
// The Digi-Lab closed after a change: the actors are made anew in front of
// him, with the digivolution film before when `film` and somebody digivolved.
void leave_lab(Engine& engine, bool film);
// The card stage or the film's was entered through him, so it leads back.
bool came_from(const Engine& engine);

} // namespace shop_keeper
} // namespace dw4::engine
