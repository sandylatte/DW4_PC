#include "launcher.hpp"

#include "release_notes.inc" // (CMake makes it from docs/changelog/<release>.txt)

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace dw4::game {

std::string_view release_notes() {
    return {reinterpret_cast<const char*>(kReleaseNotes), sizeof(kReleaseNotes) - 1};
}

namespace {
constexpr ImU32 kTop = IM_COL32(16, 30, 62, 255), kBottom = IM_COL32(8, 12, 26, 255);
constexpr ImU32 kAccent = IM_COL32(255, 158, 44, 255), kBlue = IM_COL32(66, 150, 250, 255);
constexpr ImU32 kText = IM_COL32(232, 238, 250, 255), kDim = IM_COL32(150, 166, 198, 255), kProblem = IM_COL32(255, 196, 110, 255);
constexpr ImU32 kPanel = IM_COL32(10, 17, 36, 215), kLine = IM_COL32(62, 88, 140, 255);

void draw_notes(const Launcher& launcher, float k) {
    const float bullet = 18.0f * k;
    bool first = true;
    for (const auto& line : launcher.notes) {
        if (line.kind == NoteLine::Kind::heading) {
            if (!first) ImGui::Dummy(ImVec2(0.0f, 6.0f * k));
            ImGui::PushFont(launcher.title_font, 20.0f * k);
            ImGui::PushStyleColor(ImGuiCol_Text, kAccent);
            ImGui::TextUnformatted(line.text.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
        } else {
            if (line.kind == NoteLine::Kind::bullet) {
                const ImVec2 at = ImGui::GetCursorScreenPos();
                ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(at.x + 7.0f * k, at.y + ImGui::GetTextLineHeight() * 0.55f), 2.5f * k, kBlue);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + bullet);
            }
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(line.text.c_str());
            ImGui::PopTextWrapPos();
        }
        first = false;
    }
    if (launcher.notes.empty()) ImGui::TextDisabled("There are no notes for this version.");
}

void draw_bar(ImVec2 at, ImVec2 size, const LauncherStatus& status) {
    auto* draw = ImGui::GetWindowDrawList();
    const float round = size.y * 0.5f;
    const ImVec2 end(at.x + size.x, at.y + size.y);
    draw->AddRectFilled(at, end, kPanel, round);
    if (status.progress < 0.0) {
        const float part = size.x * 0.25f;
        const float x = at.x + (size.x - part) * (0.5f - 0.5f * std::cos(float(ImGui::GetTime()) * 2.5f));
        draw->AddRectFilled(ImVec2(x, at.y), ImVec2(x + part, end.y), kBlue, round);
    } else if (const float part = size.x * float(std::min(status.progress, 1.0)); part > 0.0f) {
        draw->AddRectFilled(at, ImVec2(at.x + std::max(part, size.y), end.y), status.progress >= 1.0 ? IM_COL32(74, 196, 120, 255) : kBlue, round);
    }
    draw->AddRect(at, end, kLine, round);
}
} // namespace

bool draw_launcher(Launcher& launcher, const LauncherStatus& status, bool busy) {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float k = std::clamp(std::min(display.x / 960.0f, display.y / 720.0f), 0.5f, 4.0f);
    const float margin = 36.0f * k, width = std::min(display.x - 2.0f * margin, 1100.0f * k), left = (display.x - width) * 0.5f;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(display);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("Launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                                          ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    ImGui::PushFont(launcher.text_font, 18.0f * k);
    ImGui::PushStyleColor(ImGuiCol_Text, kText);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), display, kTop, kTop, kBottom, kBottom);

    // The head: the game, and the version that is installed.
    draw->AddText(launcher.title_font, 40.0f * k, ImVec2(left, margin * 0.8f), kText, "DIGIMON WORLD 4");
    const std::string version = "DW4_PC " + launcher.release;
    const ImVec2 version_size = ImGui::CalcTextSize(version.c_str());
    draw->AddText(ImVec2(left + width - version_size.x, margin * 0.8f + 17.0f * k), kDim, version.c_str());
    const float rule = margin * 0.8f + 52.0f * k;
    draw->AddRectFilled(ImVec2(left, rule), ImVec2(left + width, rule + 3.0f * k), kAccent);

    // The notes, in a box that scrolls.
    const float foot = 72.0f * k, foot_top = display.y - margin - foot;
    ImGui::SetCursorScreenPos(ImVec2(left, rule + 18.0f * k));
    ImGui::PushFont(launcher.title_font, 22.0f * k);
    ImGui::Text("What's new in version %s", launcher.release.c_str());
    ImGui::PopFont();
    const float notes_top = rule + 52.0f * k;
    ImGui::SetCursorScreenPos(ImVec2(left, notes_top));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kLine);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f * k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * k, 14.0f * k));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f * k, 7.0f * k));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 14.0f * k);
    ImGui::BeginChild("notes", ImVec2(width, std::max(foot_top - 22.0f * k - notes_top, 40.0f * k)), ImGuiChildFlags_Borders);
    if (launcher.scroll != 0.0f) ImGui::SetScrollY(ImGui::GetScrollY() + launcher.scroll * ImGui::GetTextLineHeightWithSpacing());
    launcher.scroll = 0.0f;
    draw_notes(launcher, k);
    ImGui::EndChild();
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(2);

    // The foot: the status over its bar, and the button beside them.
    const float button = 230.0f * k, gap = 28.0f * k, bar = 16.0f * k, bar_width = width - button - gap;
    const ImVec2 text_size = ImGui::CalcTextSize(status.text.c_str(), nullptr, false, bar_width);
    draw->AddText(launcher.text_font, 18.0f * k, ImVec2(left, foot_top + foot - bar - 10.0f * k - text_size.y), status.problem ? kProblem : kText,
                  status.text.c_str(), nullptr, bar_width);
    draw_bar(ImVec2(left, foot_top + foot - bar), ImVec2(bar_width, bar), status);
    ImGui::SetCursorScreenPos(ImVec2(left + width - button, foot_top));
    ImGui::PushFont(launcher.title_font, 26.0f * k);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f * k);
    ImGui::PushStyleColor(ImGuiCol_Button, busy ? IM_COL32(70, 78, 98, 255) : IM_COL32(222, 116, 16, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(246, 142, 38, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(190, 94, 8, 255));
    ImGui::BeginDisabled(busy);
    const bool pressed = ImGui::Button("Start Game", ImVec2(button, foot));
    ImGui::EndDisabled();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    ImGui::PopFont();

    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::End();
    return pressed && !busy;
}

} // namespace dw4::game
