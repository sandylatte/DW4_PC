#pragma once

#include "launcher_text.hpp"

struct ImFont;

namespace dw4::game {

// The window before the game on Windows (update_before_start, game_main.cpp):
// the notes of the installed release, what the updater does, Start Game.
struct Launcher {
    std::string release;
    std::vector<NoteLine> notes;
    ImFont* title_font = nullptr;
    ImFont* text_font = nullptr;
    float scroll = 0.0f; // asked by a controller or the keys, in lines
};

// The notes of the running release, built into the program.
std::string_view release_notes();

// Draws it over the whole window of the current ImGui frame. True: Start Game
// was pressed (never while `busy`).
bool draw_launcher(Launcher& launcher, const LauncherStatus& status, bool busy);

} // namespace dw4::game
