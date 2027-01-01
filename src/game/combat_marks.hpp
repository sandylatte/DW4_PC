#pragma once

// What the picture adds to a fight: an HP bar over every enemy that has lost
// some, and the line a pistol's shot will take (keyboard play has eight
// directions, so the line shows whether a shot will meet anything).
//
// Presentation only, like the name tags (overhead_labels.hpp): read from the
// models after a step and drawn over the game picture. Nothing here enters
// the simulation, a save state, a replay or a network frame, and each player
// of a session chooses for its own screen (comfort_options.hpp).
#include "local_slots.hpp"
#include "overhead_labels.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

struct ImDrawList;

namespace dw4::game {

// The distance along `from`..`to` (0..1) at which the segment enters a box
// grown by `grow`; nullopt when it misses. From inside: 0.
std::optional<float> segment_enters_box(const engine::Vec3f& from, const engine::Vec3f& to, engine::Vec3f low, engine::Vec3f high,
                                        float grow = 0.0f);

struct EnemyBar {
    std::uint64_t key{};
    engine::Vec3f at{}; // over the top of its hit boxes
    float ratio{};      // HP left, 0..1
    bool hidden{};      // the picture stands in front of it
};

struct AimBeam {
    static constexpr int kPoints = 17;
    int slot{};
    engine::Vec3f from{}, to{};
    bool on_enemy{};                     // it ends at an enemy
    std::array<bool, kPoints> seen{};    // which of its points the picture leaves in sight
    engine::Vec3f point(int i) const { return from + (to - from) * (float(i) / float(kPoints - 1)); }
};

class CombatMarks {
public:
    static constexpr float kReach = 100.0f; // the aim help's own range

    // After the simulation advanced: the marks at its state become current,
    // the last ones previous. Nothing in the lobby and the menu stages.
    void capture(engine::Engine& engine, const LocalSlots& slots, bool bars, bool beams);
    void reset();
    bool empty() const { return bars_[1].empty() && beams_[1].empty(); }

    // The marks between the last two captures (smooth motion's blend).
    std::vector<EnemyBar> bars(float alpha) const;
    std::vector<AimBeam> beams(float alpha) const;

private:
    std::array<std::vector<EnemyBar>, 2> bars_;  // previous, current
    std::array<std::vector<AimBeam>, 2> beams_;
};

// The points whose depth decides what is in sight, bars first and then each
// beam's, and the answers put back (`depth`: view_distance of the i-th).
std::vector<OcclusionProbe> combat_probes(const std::vector<EnemyBar>& bars, const std::vector<AimBeam>& beams, const LabelView& view);
void take_combat_probes(std::vector<EnemyBar>& bars, std::vector<AimBeam>& beams, const std::vector<OcclusionProbe>& probes,
                        const std::function<std::optional<float>(std::size_t)>& depth);

// combat_marks_draw.cpp (ImGui). `scale`: 1 for a window 960 pixels high.
void draw_combat_marks(ImDrawList* list, const std::vector<EnemyBar>& bars, const std::vector<AimBeam>& beams, const LabelView& view, float scale);

} // namespace dw4::game
