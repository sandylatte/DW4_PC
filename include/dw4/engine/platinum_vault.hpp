#pragma once

// This fork's own dungeon, the Platinum Vault: the floor of Cliff Dungeon B3
// (dng102b3) with a start, waves, enemies, light and a boss of its own. Agumon
// beside the Shop Keeper of the Terminal Area opens it for a party that is
// together and at level 10. PlatinumSukamon and KingSukamon are Sukamon models
// with table rows of their own; the other enemies are the area's.
//
// The floor's doors, buttons, boxes and map recorder keep the disc's scripts.
// Those keep their progress in story flags, so for the visit the story's
// values are put aside and come back when the party leaves.
//
// Offline and on LAN. Nothing here runs in the online world.
#include "dw4/engine/managers.hpp"
#include "dw4/engine/math.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace dw4::engine {

class Engine;

namespace platinum_vault {

inline constexpr const char* kStage = "dng102b3";
inline constexpr const char* kTitle = "Platinum Vault";
inline constexpr int kLevel = 10;     // every member's
inline constexpr int kEntry = 77;     // the player point that means the vault (the disc's points are 0..9, the lobby's from travel::kFirstPoint)
inline constexpr int kEntryPoint = 1; // the floor's own point behind it: its Security Hole

// Who opens it.
inline constexpr const char* kModel = "n_agumon";
inline constexpr int kIndex = 2; // the last of the stage's three
inline constexpr Vec3f kPosition{81, 10, -90};
inline constexpr float kYaw = 0;
inline constexpr int kPlace = 11; // his entry of the lobby fast travel's table

// The rows this fork adds behind the disc's enemy table, by difficulty.
inline constexpr int kPlatinum = 1000, kKing = 1010;
inline constexpr bool is_platinum(int record) { return record >= kPlatinum && record < kPlatinum + 3; }
inline constexpr bool is_king(int record) { return record >= kKing && record < kKing + 3; }
inline constexpr float kKingScale = 2.1f;

// A cell of these rows: the disc's row to read, or the value itself.
struct Cell {
    int row;
    std::optional<int> value;
};
std::optional<Cell> enemy_cell(int row, std::string_view column);

// A stage load begins (never a restore's): the visit starts or ends with it.
void stage_changes(Engine& engine, std::string_view next);
bool active(const Engine& engine);

// After the lobby's start.lua: he stands there. After the floor's: its light.
void place(Engine& engine);
bool stands(const Engine& engine);
// The scripts that are the vault's own: true when `script` was one.
bool script(Engine& engine, std::string_view name, int player);
// A script's MDLsetSeq for one of its models: false when the King shrugs it off.
bool takes_sequence(Engine& engine, std::string_view model, int index, std::string_view sequence);
// Once an update, after the managers.
void update(Engine& engine);

// A generator's wave in the vault.
struct Wave {
    int record;
    int total, together;
};
std::optional<Wave> wave(const Engine& engine, std::string_view generator, int players);
// The living model's size (1, or the King's).
float scale(const ModelCtrlManager::ModelRam& ram);

// The rewards of a victory: one weapon, Core or Board for each joined player,
// always rare and with an element, all of them different.
std::array<std::optional<ItemDevice>, 4> rewards(Engine& engine);

} // namespace platinum_vault
} // namespace dw4::engine
