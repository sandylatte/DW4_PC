#include "vault_looks.hpp"

#include "dw4/engine/engine.hpp"
#include "dw4/engine/managers.hpp"
#include "dw4/engine/platinum_vault.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>

namespace dw4::game {
namespace {
using engine::DrawItem;
using engine::GeometryData;
using engine::Mat4;
using engine::Vec3f;

constexpr float kTurn = 6.2831853f;

constexpr std::uint32_t rgb(unsigned r, unsigned g, unsigned b) { return r | (g << 8) | (b << 16) | 0xFF000000u; }
constexpr std::uint32_t kGold = rgb(255, 196, 40), kRuby = rgb(214, 24, 48), kIron = rgb(112, 116, 126), kRivet = rgb(168, 172, 182);

Vec3f perpendicular(const Vec3f& a, const Vec3f& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3f unit(const Vec3f& v) {
    const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return length > 1e-6f ? Vec3f{v.x / length, v.y / length, v.z / length} : Vec3f{0, 1, 0};
}

struct Builder {
    GeometryData& out;

    // A flat triangle, its normal on the side `away` points to.
    void triangle(const Vec3f& a, Vec3f b, Vec3f c, const Vec3f& away, std::uint32_t colour) {
        Vec3f n = unit(perpendicular(b - a, c - a));
        if (n.x * away.x + n.y * away.y + n.z * away.z < 0) {
            std::swap(b, c);
            n = n * -1.0f;
        }
        for (const auto& p : {a, b, c}) {
            out.indices.push_back(std::uint32_t(out.positions.size()));
            out.positions.push_back(p);
            out.normals.push_back(n);
            out.colors.push_back(colour);
        }
    }
    void quad(const Vec3f& a, const Vec3f& b, const Vec3f& c, const Vec3f& d, const Vec3f& away, std::uint32_t colour) {
        triangle(a, b, c, away, colour);
        triangle(a, c, d, away, colour);
    }
    // A band round the y axis, with an inner side and edges.
    void band(float inner, float outer, float low, float high, int sides, std::uint32_t colour) {
        for (int i = 0; i < sides; ++i) {
            const float a = kTurn * float(i) / float(sides), b = kTurn * float(i + 1) / float(sides);
            const auto at = [](float angle, float radius, float y) { return Vec3f{std::cos(angle) * radius, y, std::sin(angle) * radius}; };
            const Vec3f away = at((a + b) / 2, 1, 0);
            quad(at(a, outer, low), at(b, outer, low), at(b, outer, high), at(a, outer, high), away, colour);
            quad(at(a, inner, low), at(b, inner, low), at(b, inner, high), at(a, inner, high), away * -1.0f, colour);
            quad(at(a, inner, high), at(b, inner, high), at(b, outer, high), at(a, outer, high), {0, 1, 0}, colour);
            quad(at(a, inner, low), at(b, inner, low), at(b, outer, low), at(a, outer, low), {0, -1, 0}, colour);
        }
    }
    // An eight-sided stone or rivet.
    void stone(const Vec3f& at, float size, std::uint32_t colour) {
        const Vec3f x{size, 0, 0}, y{0, size, 0}, z{0, 0, size};
        for (const float sx : {-1.0f, 1.0f})
            for (const float sy : {-1.0f, 1.0f})
                for (const float sz : {-1.0f, 1.0f}) triangle(at + x * sx, at + y * sy, at + z * sz, {sx, sy, sz}, colour);
    }
    // One link: an oval ring in the plane of the y axis and `side`.
    void link(const Vec3f& at, const Vec3f& side, float width, float height, float wire, std::uint32_t colour) {
        const Vec3f up{0, 1, 0}, across = perpendicular(side, up);
        constexpr int around = 12, section = 6;
        const auto point = [&](int i, int j) {
            const float a = kTurn * float(i) / float(around), b = kTurn * float(j) / float(section);
            const Vec3f out_ = side * std::cos(a) + up * std::sin(a);
            const Vec3f middle = at + side * (std::cos(a) * width) + up * (std::sin(a) * height);
            return std::pair{middle + out_ * (std::cos(b) * wire) + across * (std::sin(b) * wire), out_ * std::cos(b) + across * std::sin(b)};
        };
        for (int i = 0; i < around; ++i)
            for (int j = 0; j < section; ++j) {
                const auto a = point(i, j), b = point(i + 1, j), c = point(i + 1, j + 1), d = point(i, j + 1);
                quad(a.first, b.first, c.first, d.first, a.second + c.second, colour);
            }
    }
    void finish() {
        out.bounds_min = out.bounds_max = out.positions.front();
        for (const auto& p : out.positions) {
            out.bounds_min = {std::min(out.bounds_min.x, p.x), std::min(out.bounds_min.y, p.y), std::min(out.bounds_min.z, p.z)};
            out.bounds_max = {std::max(out.bounds_max.x, p.x), std::max(out.bounds_max.y, p.y), std::max(out.bounds_max.z, p.z)};
        }
        out.valid = true;
    }
};

void make_crown(GeometryData& out) {
    Builder b{out};
    constexpr float inner = 2.0f, outer = 2.3f, height = 1.0f;
    constexpr int points = 8;
    b.band(inner, outer, 0, height, 32, kGold);
    b.band(outer - 0.05f, outer + 0.16f, 0, 0.24f, 32, kGold);
    for (int i = 0; i < points; ++i) {
        const float half = kTurn / float(points) / 2, a = kTurn * float(i) / float(points);
        const auto at = [](float angle, float radius, float y) { return Vec3f{std::cos(angle) * radius, y, std::sin(angle) * radius}; };
        const Vec3f away = at(a, 1, 0), tip = at(a, outer + 0.35f, height + 1.7f);
        const Vec3f left = at(a - half, outer, height), right = at(a + half, outer, height);
        const Vec3f left_in = at(a - half, inner, height), right_in = at(a + half, inner, height), front = at(a, outer + 0.05f, height);
        b.triangle(left, front, tip, away, kGold);
        b.triangle(front, right, tip, away, kGold);
        b.triangle(left_in, right_in, tip, away * -1.0f, kGold);
        b.triangle(left, left_in, tip, at(a - half - kTurn / 4, 1, 0), kGold);
        b.triangle(right, right_in, tip, at(a + half + kTurn / 4, 1, 0), kGold);
        b.stone(tip, 0.26f, kGold);
        b.stone(at(a, outer + 0.06f, 0.62f), 0.3f, kRuby);
    }
    b.finish();
}

// Round the bone's x axis (the forearm's): the band's y axis is turned there.
void make_cuff(GeometryData& out) {
    Builder b{out};
    b.band(0.95f, 1.35f, -0.65f, 0.65f, 16, kIron);
    b.band(1.3f, 1.5f, -0.65f, -0.42f, 16, kIron);
    b.band(1.3f, 1.5f, 0.42f, 0.65f, 16, kIron);
    for (int i = 0; i < 4; ++i) {
        const float a = kTurn * (float(i) + 0.5f) / 4;
        b.stone({std::cos(a) * 1.38f, 0, std::sin(a) * 1.38f}, 0.2f, kRivet);
    }
    for (auto& p : out.positions) p = {p.y, -p.x, p.z};
    for (auto& n : out.normals) n = {n.y, -n.x, n.z};
    b.finish();
}

// What is left of the chain: it hangs straight down, whatever the arm does.
void make_chain(GeometryData& out) {
    Builder b{out};
    for (int i = 0; i < 4; ++i)
        b.link({0, -1.75f - 0.82f * float(i), 0}, i % 2 ? Vec3f{0, 0, 1} : Vec3f{1, 0, 0}, 0.34f, 0.52f, 0.13f, kIron);
    b.finish();
}

} // namespace

VaultLooks::VaultLooks() {
    make_crown(meshes_[crown]);
    make_cuff(meshes_[right_cuff]);
    make_cuff(meshes_[left_cuff]);
    make_chain(meshes_[right_chain]);
    make_chain(meshes_[left_chain]);
    for (auto& node : nodes_) {
        node = std::make_unique<engine::Node>();
        node->kind = engine::NodeKind::geometry;
    }
}

void VaultLooks::add(const engine::Engine& engine, std::vector<DrawItem>& items) {
    platinum_ = worn_ = 0;
    card_ = false;
    if (!engine::platinum_vault::active(engine)) return;
    // The card (loadingUSA/ld102b3): its one mesh of two quads is the names.
    std::erase_if(items, [&](const DrawItem& item) {
        if (!item.geometry || !item.state.blend_enabled || item.geometry->positions.size() != 8) return false;
        const auto &low = item.geometry->bounds_min, &high = item.geometry->bounds_max;
        const bool names = std::fabs(low.x + 283.3f) < 0.5f && std::fabs(low.y + 116.9f) < 0.5f && std::fabs(high.x - 275.1f) < 0.5f &&
                           std::fabs(high.y - 125.3f) < 0.5f;
        card_ = card_ || names;
        return names;
    });
    const auto* models = engine.get<engine::ModelCtrlManager>();
    const auto* actions = engine.get<engine::ActionManager>();
    if (!models || !actions) return;
    for (const auto& ram : models->rams()) {
        if (!ram->generated || !ram->node) continue;
        if (engine::platinum_vault::is_platinum(ram->record)) {
            bool drawn = false;
            for (auto& item : items)
                if (item.owner == ram->node) {
                    item.state.metal = 1;
                    drawn = true;
                }
            platinum_ += drawn;
            continue;
        }
        if (!engine::platinum_vault::is_king(ram->record)) continue;
        // Drawn with his body's lights and fog, right behind it.
        const auto body = std::find_if(items.begin(), items.end(), [&](const DrawItem& item) { return item.owner == ram->node && item.palette; });
        const auto* action = actions->find(ram->info_name, ram->index);
        if (body == items.end() || !action || action->actors.empty() || !action->actors.front()) continue;
        const auto& pose = action->traversed;
        if (!pose.skeleton || pose.bind_pose) continue;
        const Mat4 to_world = action->actors.front()->actor_matrix * ram->node->runtime_matrix.value_or(ram->node->matrix);
        const auto bone = [&](std::string_view name) -> std::optional<Mat4> {
            const auto& names = pose.skeleton->names;
            for (std::size_t i = 0; i < names.size() && i < pose.bone_world.size(); ++i)
                if (names[i] == name) return pose.bone_world[i] * to_world;
            return std::nullopt;
        };
        made_.clear();
        const auto wear = [&](Part part, const Mat4& place) {
            DrawItem item;
            item.geometry = &meshes_[part];
            item.node = nodes_[part].get();
            item.model = place;
            item.state = body->state;
            item.state.texture = nullptr;
            item.state.texture_enabled = false;
            item.state.texture_matrix.reset();
            item.state.form_image = nullptr;
            item.state.vertex_blend = false;
            item.state.cull_enabled = false;
            item.state.metal = 2;
            item.layer = body->layer;
            item.order = body->order;
            item.instance = body->instance ^ (0x9E3779B97F4A7C15ull * (std::uint64_t(part) + 1));
            item.owner = ram->node;
            made_.push_back(std::move(item));
        };
        // Bone names of the model: ATAMA_HIRE.. the curl on the head, ..U2 the
        // forearm, whose x axis runs to the left hand and away from the right.
        if (const auto head = bone("ATAMA_HIRE2")) {
            Mat4 on;
            on(3, 1) = 0.7f;
            wear(crown, on * *head);
        }
        const float size = engine::platinum_vault::scale(*ram);
        for (const auto& [name, cuff, chain, along] : {std::tuple{"R_U2", right_cuff, right_chain, -3.9f}, std::tuple{"L_U2", left_cuff, left_chain, 3.9f}}) {
            const auto arm = bone(name);
            if (!arm) continue;
            Mat4 on;
            on(3, 0) = along;
            const Mat4 place = on * *arm;
            wear(cuff, place);
            Mat4 down;
            for (int axis = 0; axis < 3; ++axis) {
                down(axis, axis) = size;
                down(3, axis) = place(3, axis);
            }
            wear(chain, down);
        }
        worn_ += int(made_.size());
        items.insert(std::next(body), std::make_move_iterator(made_.begin()), std::make_move_iterator(made_.end()));
    }
    made_.clear();
}

} // namespace dw4::game
