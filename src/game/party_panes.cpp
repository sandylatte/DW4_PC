#include "party_panes.hpp"

#include "extra_form_view.hpp"
#include "host_view.hpp"

#include "dw4/engine/managers.hpp"

#include <imgui.h>

#include <algorithm>
#include <string>

namespace dw4::game {
namespace {

std::vector<int> local_players(const HostView& view, const engine::Engine& engine) {
    std::vector<int> out;
    if (const auto* sys = engine.get<engine::GameSystem>())
        for (int slot = 0; slot < 4; ++slot)
            if (view.slots(slot) && sys->players[std::size_t(slot)].joined) out.push_back(slot);
    return out;
}

} // namespace

Viewport party_pane_area(int index, int count, int width, int height) {
    Viewport area;
    const int columns = count > 1 ? 2 : 1, rows = count > 2 ? 2 : 1;
    const int column = index % columns, row = index / columns;
    area.x = width * column / columns;
    area.width = width * (column + 1) / columns - area.x;
    // (Row 0 is the upper one.)
    area.y = height * (rows - 1 - row) / rows;
    area.height = height * (rows - row) / rows - area.y;
    return area;
}

PaneViews party_pane_views(const Viewport& area, bool widescreen) {
    PaneViews out;
    auto& screen = out.screen;
    if (area.width * 3 > area.height * 4) {
        screen.height = area.height;
        screen.width = area.height * 4 / 3;
    } else {
        screen.width = area.width;
        screen.height = area.width * 3 / 4;
    }
    screen.x = area.x + (area.width - screen.width) / 2;
    screen.y = area.y + (area.height - screen.height) / 2;
    out.wide = screen;
    if (widescreen && area.width * 3 > area.height * 4) {
        out.wide.x = area.x;
        out.wide.width = area.width;
    }
    return out;
}

void make_party_panes(HostView& view, engine::Engine& engine, const engine::PictureOverrides* overrides) {
    auto& panes = view.picture.panes;
    if (engine.online().enabled) { // (the session has the view)
        panes.clear();
        return;
    }
    const auto* windows = engine.get<engine::SubWindowManager>();
    // (On LAN with everybody's own camera this machine always shows its own player.)
    const auto players = (windows && windows->party_open()) || engine.lan_cameras() ? local_players(view, engine) : std::vector<int>{};
    engine.set_view_slot(players.size() == 1 ? players.front() : 0);
    if (players.size() < 2) {
        panes.clear();
        return;
    }
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(view.window, &width, &height);
    const float widen = engine.picture_widen;
    const auto previous = std::exchange(engine.picture_previous_view, std::nullopt);
    panes.resize(players.size());
    for (std::size_t i = 0; i < players.size(); ++i) {
        auto& pane = panes[i];
        pane.slot = players[i];
        pane.open = windows->own_window_open(pane.slot);
        const auto views = party_pane_views(party_pane_area(int(i), int(players.size()), width, height), view.settings.widescreen);
        engine.picture_widen = views.wide.width > 0 ? float(views.screen.width) / float(views.wide.width) : 1.0f;
        engine.set_view_slot(pane.slot);
        engine.render(pane.items, pane.camera, pane.clear, &pane.shadow, overrides);
        if (view.extra_forms) view.extra_forms->replace(engine, pane.items, pane.shadow);
    }
    engine.set_view_slot(0);
    engine.picture_widen = widen;
    engine.picture_previous_view = previous;
}

bool present_party_panes(HostView& view, engine::Engine& engine, PresentedScene& scene, double hud_lag) {
    auto& panes = view.picture.panes;
    auto& renderer = *view.renderer;
    if (panes.empty()) {
        // The last menu closed: their weapon models go.
        for (auto& hud : view.pane_huds) {
            if (!hud.weapon) continue;
            hud.weapon->add(engine, view.picture.items, 0, 320.0f, WeaponLook::off);
            for (const void* document : hud.weapon->take_released()) renderer.forget_document(document);
            hud.weapon.reset();
        }
        return false;
    }
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(view.window, &width, &height);
    scene.width = width;
    scene.height = height;
    const auto whole = party_pane_views({0, 0, width, height}, view.settings.widescreen);
    scene.screen = whole.screen;
    scene.wide = whole.wide;
    scene.tag_rule.window = true;
    view.stat_icons.update(&engine, view.comfort(&ComfortOptions::stat_icons));
    renderer.set_stat_icons(&view.stat_icons);
    std::vector<engine::DrawItem> shown;
    std::vector<HudInsert> inserts;
    for (std::size_t i = 0; i < panes.size(); ++i) {
        const auto& pane = panes[i];
        const auto area = party_pane_area(int(i), int(panes.size()), width, height);
        const auto views = party_pane_views(area, view.settings.widescreen);
        // What the port adds to a window's lines, with each player's own state.
        engine.set_view_slot(pane.slot);
        inserts.clear();
        auto& hud = view.pane_huds[std::size_t(pane.slot)];
        const HudContext context{engine, pane.items, view.slots, view.hud_clock(engine), hud_lag};
        const engine::Node* folder = nullptr;
        if (pane.open) {
            if (view.comfort(&ComfortOptions::item_needs)) hud.needs.collect(context, inserts);
            if (view.comfort(&ComfortOptions::item_values)) hud.values.collect(context, inserts);
            if (view.comfort(&ComfortOptions::technique_values)) folder = hud.techniques.collect(context, inserts);
        }
        // (What he can press stands in the pane already, draw_party_panes.)
        hud.pause.collect(context, pane.slot, false, inserts);
        const auto* items = &pane.items;
        if (!inserts.empty() && insert_after_anchors(pane.items, inserts, shown) > 0) {
            if (folder) fit_technique_folder(shown, folder);
            items = &shown;
        }
        if (pane.open) {
            // The 3D weapon preview beside each player's own row.
            if (!hud.weapon) hud.weapon = std::make_unique<WeaponPreview>();
            hud.weapon->textures_wait = [&renderer](const IgbDocument* document) { return renderer.waits_for_scan(document); };
            const float half_width = 320.0f * float(views.wide.width) / float(std::max(views.screen.width, 1));
            items = &hud.weapon->add(engine, *items, double(engine.frame()) * engine::kFieldSeconds, half_width, view.weapon_look());
            for (const void* document : hud.weapon->take_released()) renderer.forget_document(document);
        }
        renderer.set_shadow(&pane.shadow);
        renderer.set_beside(i > 0);
        renderer.render(*items, pane.camera, pane.clear, views.screen, views.wide, width, height);
        scene.panes.push_back({pane.slot, pane.open, area});
    }
    renderer.set_beside(false);
    renderer.set_shadow(&view.picture.shadow);
    engine.set_view_slot(0);
    renderer.keep_picture(width, height);
    return true;
}

void draw_party_panes(const PresentedScene& scene) {
    if (scene.panes.empty()) return;
    const ImVec2 dpi = ImGui::GetIO().DisplayFramebufferScale;
    const float sx = dpi.x > 0 ? dpi.x : 1.0f, sy = dpi.y > 0 ? dpi.y : 1.0f;
    const float w = float(scene.width) / sx, h = float(scene.height) / sy;
    auto* list = ImGui::GetBackgroundDrawList();
    constexpr ImU32 line = IM_COL32(150, 150, 235, 255);
    const float thick = std::max(2.0f, h / 480.0f);
    list->AddLine({w / 2, 0}, {w / 2, h}, line, thick);
    if (scene.panes.size() > 2) list->AddLine({0, h / 2}, {w, h / 2}, line, thick);
    auto* font = ImGui::GetFont();
    for (const auto& pane : scene.panes) {
        if (pane.open) continue;
        const float x = float(pane.area.x) / sx, y = float(scene.height - pane.area.y - pane.area.height) / sy;
        const float width = float(pane.area.width) / sx, height = float(pane.area.height) / sy;
        const std::string text = "Player " + std::to_string(pane.slot + 1) + ": press START for your menu";
        float size = std::max(14.0f, height / 24.0f);
        ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0, text.c_str());
        if (extent.x > width * 0.9f) {
            size *= width * 0.9f / extent.x;
            extent = font->CalcTextSizeA(size, FLT_MAX, 0, text.c_str());
        }
        const ImVec2 at{x + (width - extent.x) / 2, y + (height - extent.y) / 2};
        const float pad = size * 0.5f;
        list->AddRectFilled({at.x - pad, at.y - pad}, {at.x + extent.x + pad, at.y + extent.y + pad}, IM_COL32(0, 0, 30, 200), pad);
        list->AddText(font, size, at, IM_COL32(235, 235, 245, 255), text.c_str());
    }
}

} // namespace dw4::game
