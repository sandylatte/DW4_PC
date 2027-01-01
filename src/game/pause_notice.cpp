#include "pause_notice.hpp"

#include "hud_next_level.hpp" // the capitals' box in the font's cells
#include "hud_panel_items.hpp"

#include "dw4/engine/engine.hpp"
#include "dw4/engine/managers.hpp"

#include <algorithm>
#include <string>
#include <utility>

namespace dw4::game {

bool pause_notice_shown(const engine::Engine& engine, int slot) {
    if (!engine.presenting()) return false;
    const auto* windows = engine.get<engine::SubWindowManager>();
    return windows && windows->party_open() && !windows->own_window_open(slot);
}

void PauseNotice::collect(const HudContext& hud, int slot, bool hint, std::vector<HudInsert>& inserts) {
    if (!pause_notice_shown(hud.engine, slot)) return;
    const auto* numbers = hud.engine.get<engine::NumberCtrlManager>();
    const auto* font = game_font(hud.engine);
    if (!numbers || !font || !font->binding) return;
    const auto capital = font->glyphs.find(U'L');
    if (capital == font->glyphs.end() || capital->second.height <= 0) return;
    // The HUD's 2D layer: the picture is 640 x 480 with its origin in the
    // middle, y up. Any panel's digits lie on it.
    const engine::DrawItem* digits = nullptr;
    for (int s = 0; s < 4 && !digits; ++s) digits = drawn_item(hud.items, numbers->geometry_node("hpnm", s));
    if (!digits) return;
    engine::DrawItem anchor = *digits;
    anchor.geometry = nullptr;
    anchor.palette.reset();
    anchor.model = engine::translation(0, 0, digits->model(3, 2));
    anchor.state.color = {1, 1, 1, 1};
    anchor.state.modulate.reset();
    const auto add = [&](engine::DrawItem item) {
        auto& s = item.state;
        s.blend_enabled = true;
        s.blend_src = 4;
        s.blend_dst = 5;
        s.alpha_test = false;
        s.depth_test = s.depth_write = false;
        inserts.push_back({nullptr, std::move(item), std::ptrdiff_t(hud.items.size())});
    };
    struct Line {
        std::u16string_view text;
        float foot, cap;
        engine::Vec4f colour;
    };
    const std::array<Line, 2> lines{{{kPausedText, 34, 17, {0.96f, 0.98f, 1, 1}}, {kPausedHint, 12, 10, {0.75f, 0.85f, 1, 1}}}};
    const std::size_t count = hint ? 2 : 1;
    // A dark band over the whole width with the menus' blue edges.
    const float low = hint ? 0.0f : 22.0f, high = 64.0f;
    std::uint64_t instance = 0x50415553; // ("PAUS")
    add(panel_rect(anchor, {-480, low, 480, high}, {0.02f, 0.03f, 0.12f, 0.72f}, instance++));
    for (const float y : {low, high - 1.5f}) add(panel_rect(anchor, {-480, y, 480, y + 1.5f}, {0.45f, 0.55f, 0.95f, 0.9f}, instance++));
    const auto& cell = capital->second;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& line = lines[i];
        const auto shown = shown_weapon_name(hud.engine, *font, std::u16string(line.text));
        const float k = line.cap / (cell.height * (kCapTop - kCapBottom));
        const float width = text_width(*font, shown.text) * k * shown.x_scale;
        add(panel_text(anchor, lines_[i].get(*font, shown.text, shown.x_scale), *font, -width / 2,
                       line.foot - (cell.y_offset + cell.height * kCapBottom) * k, k, line.colour, instance++));
    }
}

} // namespace dw4::game
