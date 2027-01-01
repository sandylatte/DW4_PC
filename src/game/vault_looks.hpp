#pragma once

// How the Platinum Vault's own enemies look (dw4/engine/platinum_vault.hpp).
// Both are the disc's Sukamon: PlatinumSukamon is the same model in polished
// silver (RenderState::metal, the renderer's shader), KingSukamon the same
// model in his own colours and larger (the simulation's), with a crown on his
// head and the iron shackles he broke on both wrists. Crown and shackles are
// meshes made here and hang on the bones of his pose.
//
// Presentation only: it reads the simulation and adds to the picture's list.
#include "dw4/engine/scene_graph.hpp"

#include <array>
#include <memory>
#include <vector>

namespace dw4::engine {
class Engine;
}

namespace dw4::game {

class VaultLooks {
public:
    VaultLooks();
    // The picture Engine::render has just made.
    void add(const engine::Engine& engine, std::vector<engine::DrawItem>& items);
    // In the last picture.
    int platinum() const { return platinum_; }
    int worn() const { return worn_; }
    // The floor's loading card is in the picture, without its two names: the
    // vault's own stand there (draw_card).
    bool card() const { return card_; }

    enum Part { crown, right_cuff, left_cuff, right_chain, left_chain, kParts };

private:
    std::array<engine::GeometryData, kParts> meshes_;
    // (Never moved: smooth motion knows a part by its node.)
    std::array<std::unique_ptr<engine::Node>, kParts> nodes_;
    std::vector<engine::DrawItem> made_;
    int platinum_{}, worn_{};
    bool card_{};
};

} // namespace dw4::game
