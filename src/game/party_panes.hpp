#pragma once

// The party's own menus on one screen (SubWindowManager::party_open): one
// pane a local player, two side by side, three or four as quarters. Each pane
// is the picture that player would see alone (his window, or the paused stage
// while he has none). Presentation only.
#include "gl_renderer.hpp"

#include "dw4/engine/engine.hpp"

#include <vector>

namespace dw4::game {

struct HostView;
struct PresentedScene;

// One player's picture, made with the other pictures of a pass.
struct PartyPane {
    int slot{};
    bool open{}; // he has his window open
    std::vector<engine::DrawItem> items;
    engine::ShadowFrame shadow;
    engine::FrameCamera camera;
    engine::Vec4f clear{};
};

// Where pane `index` of `count` stands (OpenGL's window pixels, y upwards).
struct PaneArea {
    int slot = -1;
    bool open{};
    Viewport area;
};
Viewport party_pane_area(int index, int count, int width, int height);
// The 4:3 picture inside an area, and what the 3D scene may fill of it.
struct PaneViews {
    Viewport screen, wide;
};
PaneViews party_pane_views(const Viewport& area, bool widescreen);

// Makes the panes of this picture (none: the usual picture). On LAN, with a
// single local player, the usual picture shows that player's window.
void make_party_panes(HostView& view, engine::Engine& engine, const engine::PictureOverrides* overrides);
// Draws them into the window; false while there are none.
bool present_party_panes(HostView& view, engine::Engine& engine, PresentedScene& scene, double hud_lag);
// The lines between them and what a player without a window can do.
void draw_party_panes(const PresentedScene& scene);

} // namespace dw4::game
