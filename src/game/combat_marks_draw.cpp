// The combat marks' ImGui drawing (combat_marks.hpp).
#include "combat_marks.hpp"

#include <imgui.h>

#include <algorithm>

namespace dw4::game {
namespace {
ImU32 colour(std::array<float, 3> c, float alpha) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0], c[1], c[2], std::clamp(alpha, 0.0f, 1.0f)));
}
} // namespace

void draw_combat_marks(ImDrawList* list, const std::vector<EnemyBar>& bars, const std::vector<AimBeam>& beams, const LabelView& view, float scale) {
    if (!list) return;
    for (const auto& beam : beams) {
        // The player's own colour (its HUD ring: 1 red, 2 blue, 3 yellow, 4 green).
        const auto fill = label_slot_colour(beam.slot);
        for (int i = 0; i + 1 < AimBeam::kPoints; ++i) {
            if (!beam.seen[std::size_t(i)] || !beam.seen[std::size_t(i + 1)]) continue;
            const auto a = project_label(beam.point(i), view, 0.5f), b = project_label(beam.point(i + 1), view, 0.5f);
            if (!a || !b) continue;
            // A line into the open fades out; one that meets an enemy stays strong.
            const float strength = beam.on_enemy ? 0.9f : 0.75f - 0.45f * float(i) / float(AimBeam::kPoints - 1);
            list->AddLine(ImVec2(a->x, a->y), ImVec2(b->x, b->y), colour(fill, strength * 0.25f), std::max(3.0f, 6.0f * scale));
            list->AddLine(ImVec2(a->x, a->y), ImVec2(b->x, b->y), colour(fill, strength), std::max(1.0f, 1.8f * scale));
        }
        const auto end = project_label(beam.to, view);
        if (end && (beam.on_enemy || beam.seen.back())) {
            const float radius = (beam.on_enemy ? 5.0f : 3.0f) * std::max(scale, 0.6f);
            list->AddCircleFilled(ImVec2(end->x, end->y), radius * 1.8f, colour(fill, 0.3f));
            list->AddCircleFilled(ImVec2(end->x, end->y), radius, colour(fill, 0.95f));
            if (beam.on_enemy) list->AddCircleFilled(ImVec2(end->x, end->y), radius * 0.45f, colour({1, 1, 1}, 0.95f));
        }
    }
    const float width = 66.0f * scale, height = std::max(4.0f, 7.0f * scale);
    for (const auto& bar : bars) {
        if (bar.hidden) continue;
        const auto at = project_label(bar.at, view);
        if (!at) continue;
        const float alpha = label_fade(at->distance);
        if (alpha <= 0.0f) continue;
        draw_label_bar(list, at->x - width * 0.5f, at->y - height, width, height, bar.ratio, label_hp_colour(bar.ratio), alpha);
    }
}

} // namespace dw4::game
