#pragma once

// This fork's second Save Keeper: the Digi-Elf of the Central Area who opens
// the save room, once more beside the Outside World Gate in the Terminal
// Area (stagML11). The disc's stage has the model and unused records of it;
// this places one, gives it the keeper's talk and brings the party back to
// the gate from the save room. Offline and on LAN; the online lobby stays as
// it is.
#include "dw4/engine/math.hpp"

#include <string_view>

namespace dw4::engine {

class Engine;

namespace gate_keeper {

inline constexpr const char* kModel = "n_digilfm";
inline constexpr int kIndex = 11; // the last of the stage's twelve; its scripts use 0 to 4
inline constexpr Vec3f kPosition{53, 10, -90}; // the bay between the gate and the Heal Circle
inline constexpr float kYaw = 0; // degrees, 0 = +Z, 90 = +X
inline constexpr int kPlace = 9;  // his entry of the lobby fast travel's table, where the party comes back

// After the stage's start.lua: he stands there.
void place(Engine& engine);
// Whether he stands in the stage in play.
bool stands(const Engine& engine);
// His talk, which the stage has no script for (his hit script asks for
// n_digilfm_11.lua): true when `script` is it and the talk has begun.
// `player`: who talks to him (the scripts' g_messPlayerNo).
bool talk(Engine& engine, std::string_view script, int player);
// Whether the save room was entered through him, so it leads back to him.
bool came_from(Engine& engine);

} // namespace gate_keeper
} // namespace dw4::engine
