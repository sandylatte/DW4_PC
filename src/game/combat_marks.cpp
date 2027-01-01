#include "combat_marks.hpp"

#include "dw4/engine/collision.hpp"
#include "dw4/engine/engine.hpp"
#include "dw4/engine/fight_rules.hpp"
#include "dw4/engine/managers.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace dw4::game {
namespace {
using ModelRam = engine::ModelCtrlManager::ModelRam;
using engine::Vec3f;

// Where the pistols' SQ_ATCK sequences place x_100gunv01 on the player.
constexpr Vec3f kMuzzle{0, 7, 5};
constexpr float kShotRadius = 1.0f;     // about the shot's own half width
constexpr int kShotSkill = 4;           // GameSystem::Stats::weapon_skill_no of every pistol
constexpr std::uint32_t kSolid = 3;     // floors and walls; not the ring that holds only players
constexpr float kBarGap = 5.0f;         // over the hit boxes
constexpr float kJump = 40.0f;          // a mark that moved further is drawn where it is
constexpr float kDepthMargin = 1.5f;

bool gone(std::string_view sequence) {
    return sequence == "SQ_DDMG" || sequence == "SQ_DEAD" || sequence == "SQ_ERAS" || sequence == "SQ_ERAS2" || sequence == "SQ_HIDE" ||
           sequence == "SQ_SILENT";
}
bool stands(const ModelRam& ram) { return ram.generated && ram.node && ram.hp > 0 && !gone(ram.seq_name); }

std::optional<float> top_of(const ModelRam& ram) {
    if (!ram.hit || ram.hit->boxes.empty()) return std::nullopt;
    std::optional<float> top;
    for (const auto& [low, high] : ram.hit->boxes)
        for (int corner = 0; corner < 8; ++corner) {
            const Vec3f p{corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y, corner & 4 ? high.z : low.z};
            const float y = engine::transform_point(p, ram.node->matrix).y;
            if (!top || y > *top) top = y;
        }
    return top;
}

std::optional<AimBeam> beam_of(engine::Engine& engine, int slot) {
    const auto* sys = engine.get<engine::GameSystem>();
    const auto* models = engine.get<engine::ModelCtrlManager>();
    const auto* ram = sys && models ? models->player(slot) : nullptr;
    if (!ram || !stands(*ram)) return std::nullopt;
    const auto& player = sys->players[std::size_t(slot)];
    if (!player.joined || player.hp <= 0 || player.stats.weapon_skill_no != kShotSkill) return std::nullopt;

    // The shot as ModelCtrlManager places it, turned by the same aim help.
    engine::Mat4 shot = engine::translation(kMuzzle.x, kMuzzle.y, kMuzzle.z) * ram->node->matrix;
    if (engine.aim_help(slot)) engine::fight::aim(shot, "x_100gunv01", engine.stage_name(), models->rams(), ram);
    AimBeam beam;
    beam.slot = slot;
    beam.from = {shot(3, 0), shot(3, 1), shot(3, 2)};
    beam.to = beam.from + Vec3f{shot(2, 0), shot(2, 1), shot(2, 2)} * CombatMarks::kReach;

    if (auto* land = engine.get<engine::HitLandManager>()) {
        const auto segment = engine::HitSegment::between(beam.from, beam.to);
        const Vec3f low{std::min(beam.from.x, beam.to.x), 0, std::min(beam.from.z, beam.to.z)};
        const Vec3f high{std::max(beam.from.x, beam.to.x), 0, std::max(beam.from.z, beam.to.z)};
        std::vector<engine::HitCandidate> hits;
        land->world().query({&segment, 1}, low, high, kSolid, hits);
        const auto nearest = std::min_element(hits.begin(), hits.end(), [](const auto& a, const auto& b) { return a.distance < b.distance; });
        if (nearest != hits.end()) beam.to = nearest->position;
    }
    float share = 1.0f;
    for (const auto& other : models->rams()) {
        const bool enemy = other->category == "ENEMY";
        if (!stands(*other) || !other->hit || !other->hit->player_bullet || (!enemy && !other->info_name.starts_with("g_"))) continue;
        engine::Mat4 inverse;
        if (!engine::invert(other->node->matrix, inverse)) continue;
        const Vec3f from = engine::transform_point(beam.from, inverse), to = engine::transform_point(beam.to, inverse);
        for (const auto& [low, high] : other->hit->boxes)
            if (const auto at = segment_enters_box(from, to, low, high, kShotRadius); at && *at < share) {
                share = *at;
                beam.on_enemy = enemy;
            }
    }
    beam.to = beam.from + (beam.to - beam.from) * share;
    return beam;
}

template <class T, class Same>
const T* before(const std::vector<T>& marks, Same same) {
    const auto it = std::find_if(marks.begin(), marks.end(), same);
    return it == marks.end() ? nullptr : &*it;
}
Vec3f mix(const Vec3f& a, const Vec3f& b, float t) { return a + (b - a) * t; }

} // namespace

std::optional<float> segment_enters_box(const Vec3f& from, const Vec3f& to, Vec3f low, Vec3f high, float grow) {
    const float start[3] = {from.x, from.y, from.z}, way[3] = {to.x - from.x, to.y - from.y, to.z - from.z};
    const float a[3] = {low.x, low.y, low.z}, b[3] = {high.x, high.y, high.z};
    float enter = 0.0f, leave = 1.0f;
    for (int axis = 0; axis < 3; ++axis) {
        const float least = std::min(a[axis], b[axis]) - grow, most = std::max(a[axis], b[axis]) + grow;
        if (std::abs(way[axis]) < 1e-6f) {
            if (start[axis] < least || start[axis] > most) return std::nullopt;
            continue;
        }
        float first = (least - start[axis]) / way[axis], last = (most - start[axis]) / way[axis];
        if (first > last) std::swap(first, last);
        enter = std::max(enter, first);
        leave = std::min(leave, last);
        if (enter > leave) return std::nullopt;
    }
    return enter;
}

void CombatMarks::reset() {
    bars_ = {};
    beams_ = {};
}

void CombatMarks::capture(engine::Engine& engine, const LocalSlots& slots, bool bars, bool beams) {
    bars_[0] = std::move(bars_[1]);
    beams_[0] = std::move(beams_[1]);
    bars_[1].clear();
    beams_[1].clear();
    if (engine.loading() || engine.main_lobby()) return;
    const auto* models = engine.get<engine::ModelCtrlManager>();
    if (!models) return;
    if (bars)
        for (std::size_t i = 0; i < models->rams().size(); ++i) {
            const auto& ram = *models->rams()[i];
            if (ram.category != "ENEMY" || !stands(ram) || ram.max_hp <= 0 || ram.hp >= ram.max_hp) continue;
            const auto top = top_of(ram);
            if (!top) continue;
            const auto& m = ram.node->matrix;
            bars_[1].push_back({std::uint64_t(i), {m(3, 0), *top + kBarGap, m(3, 2)}, float(ram.hp) / float(ram.max_hp), false});
        }
    if (beams)
        for (int slot = 0; slot < 4; ++slot)
            if (slots(slot))
                if (auto beam = beam_of(engine, slot)) beams_[1].push_back(std::move(*beam));
}

std::vector<EnemyBar> CombatMarks::bars(float alpha) const {
    auto out = bars_[1];
    for (auto& bar : out)
        if (const auto* old = before(bars_[0], [&](const EnemyBar& b) { return b.key == bar.key; }); old && engine::length(bar.at - old->at) < kJump)
            bar.at = mix(old->at, bar.at, std::clamp(alpha, 0.0f, 1.0f));
    return out;
}

std::vector<AimBeam> CombatMarks::beams(float alpha) const {
    auto out = beams_[1];
    for (auto& beam : out) {
        const auto* old = before(beams_[0], [&](const AimBeam& b) { return b.slot == beam.slot; });
        if (!old || engine::length(beam.from - old->from) >= kJump) continue;
        const float t = std::clamp(alpha, 0.0f, 1.0f);
        beam.from = mix(old->from, beam.from, t);
        // (A far end that jumped to or off a target is not swept across the room.)
        if (engine::length(beam.to - old->to) < kJump) beam.to = mix(old->to, beam.to, t);
    }
    return out;
}

std::vector<OcclusionProbe> combat_probes(const std::vector<EnemyBar>& bars, const std::vector<AimBeam>& beams, const LabelView& view) {
    const engine::Mat4 vp = view.camera.view * view.camera.projection;
    std::vector<OcclusionProbe> probes;
    probes.reserve(bars.size() + beams.size() * AimBeam::kPoints);
    // (One per point, also behind the camera: there depth 0, never in sight.)
    const auto add = [&](const Vec3f& p) {
        const float x = p.x * vp(0, 0) + p.y * vp(1, 0) + p.z * vp(2, 0) + vp(3, 0);
        const float y = p.x * vp(0, 1) + p.y * vp(1, 1) + p.z * vp(2, 1) + vp(3, 1);
        const float w = p.x * vp(0, 3) + p.y * vp(1, 3) + p.z * vp(2, 3) + vp(3, 3);
        if (!(w > 1e-4f)) {
            probes.push_back({-1, -1, 0});
            return;
        }
        // (Far outside the picture a pixel would not fit an int.)
        const float px = std::clamp(view.wide_x + (x / w * view.widen * 0.5f + 0.5f) * view.wide_width, -1e6f, 1e6f);
        const float py = std::clamp(view.window_height - (view.wide_y + (y / w * 0.5f + 0.5f) * view.wide_height), -1e6f, 1e6f);
        probes.push_back({px, py, w});
    };
    for (const auto& bar : bars) add(bar.at);
    for (const auto& beam : beams)
        for (int i = 0; i < AimBeam::kPoints; ++i) add(beam.point(i));
    return probes;
}

void take_combat_probes(std::vector<EnemyBar>& bars, std::vector<AimBeam>& beams, const std::vector<OcclusionProbe>& probes,
                        const std::function<std::optional<float>(std::size_t)>& depth) {
    std::size_t next = 0;
    const auto seen = [&] {
        const std::size_t i = next++;
        if (i >= probes.size() || probes[i].depth <= 0) return false;
        const auto there = depth(i);
        return !there || *there >= probes[i].depth - kDepthMargin;
    };
    for (auto& bar : bars) bar.hidden = !seen();
    for (auto& beam : beams)
        for (auto& point : beam.seen) point = seen();
}

} // namespace dw4::game
