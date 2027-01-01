#pragma once

// "The game is paused.": what a player without an open window reads while
// another player's START menu holds the stage (SubWindowManager::party_open).
// Without it the game only stands still, on LAN with nothing to tell why.
// Drawn in the game's own font on the HUD's layer. Presentation only.
#include "game_font.hpp"
#include "hud_insert.hpp"

#include <array>
#include <string_view>
#include <vector>

namespace dw4::game {

// Translated by their English text like any other line (docs/L10N.md).
inline constexpr std::u16string_view kPausedText = u"The game is paused.", kPausedHint = u"Press START for your menu.";

// Whether this picture's player waits for another one's menu.
bool pause_notice_shown(const engine::Engine& engine, int slot);

class PauseNotice {
public:
    // Appended behind everything else the picture draws. `hint`: the second line.
    void collect(const HudContext& hud, int slot, bool hint, std::vector<HudInsert>& inserts);

private:
    std::array<GameTextLine, 2> lines_;
};

} // namespace dw4::game
