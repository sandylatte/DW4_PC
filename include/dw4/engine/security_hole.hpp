#pragma once

// The services at a Security Hole of 0.4.0 (play_rule::kHoleServices,
// Engine::play_rules): a player who stands on a pad that is on opens a window
// with the D-pad (Sell, Item Bank, Bits).
#include "dw4/engine/engine.hpp"
#include "dw4/pad.hpp"

#include <string>

namespace dw4::engine::hole {

// The window's button, the lobby fast travel's (nothing else in a field reads it).
inline constexpr std::uint32_t kButton = pad_button::down;
inline constexpr int kProgram = 12;
inline constexpr const char* kProgramName = "HOLE";

// Only lobby Fast Travel opens the form selector. It shares the window
// controls with the field services but has a separate entry and result.
inline constexpr int kLobbyProgram = 13;
inline constexpr const char* kLobbyProgramName = "LOBBY_DIGIVOLVE";
inline constexpr int kLobbyChoice = 900; // never a travel point or player

bool lobby_available(Engine& engine);
bool change_form(Engine& engine, int slot, int species);

// The powered mat at the player's feet. Unlike offered(), this remains true
// with the window open so that a service can check it again on confirmation.
bool on_pad(const Engine& engine, int slot);

// The pad (model_ctrl.cpp, beside the fast travel): slot pressed kButton alone
// while standing or walking with its own control, with bit 4 on. Opens the
// window; true when it took the press.
bool press(Engine& engine, int slot);

// Whether press() would open the window now, for the picture's hint (reads
// only, sends nothing).
bool offered(Engine& engine, int slot);

// This fork's "Heal & Save", offline and on LAN: for one of the player's Gate
// Disks everybody gets full HP and MP and the save room opens, which leads
// back to this pad instead of the lobby (what the way over the lobby and its
// gate does, without the walk).
inline constexpr int kSaveChoice = 901; // the window's result
inline constexpr int kGateDisk = 8;     // conItem
inline constexpr int kSavePoint = 190;  // the arrival number while in the save room, no place of the fast travel
// The pad's own way back, as its script gave it, none before it ran.
bool can_save(const Engine& engine, int slot);
void heal_and_save(Engine& engine, int slot);
// The save room was entered this way.
bool saving(const Engine& engine);
// Its start (the fallen stand up too) and its end: the stage and point.
void heal_all(Engine& engine);
std::string leave_save_room(Engine& engine);

} // namespace dw4::engine::hole
