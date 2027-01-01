// The renderer on this machine's OpenGL, without game data: the game's own context (3.3 core), its shaders, a picture
// drawn and read back, kept and drawn again, and the menus' first frame; without and with anti-aliasing.
#include "gl_renderer.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <vector>

namespace {
constexpr int kWidth = 640, kHeight = 480;
int failures = 0;

void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    failures += !ok;
}
void no_error(const char* what) {
    const unsigned error = glGetError();
    if (error) std::printf("     OpenGL error 0x%x\n", error);
    check(!error, what);
}
// Red on the left, blue on the right.
bool two_colours() {
    std::array<std::uint8_t, 4> left{}, right{};
    glReadPixels(kWidth / 4, kHeight / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, left.data());
    glReadPixels(kWidth * 3 / 4, kHeight / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, right.data());
    const bool ok = left[0] > 200 && left[2] < 60 && right[2] > 200 && right[0] < 60;
    if (!ok) std::printf("     left %d %d %d, right %d %d %d\n", left[0], left[1], left[2], right[0], right[1], right[2]);
    return ok;
}

void run(int samples) {
    std::printf("-- anti-aliasing %d\n", samples);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples > 1 ? samples : 0);
    const bool shown = std::getenv("DW4_SHOW_WINDOW") != nullptr;
    SDL_Window* const window = SDL_CreateWindow("gl_start", kWidth, kHeight, SDL_WINDOW_OPENGL | (shown ? 0 : SDL_WINDOW_HIDDEN));
    SDL_GLContext const context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context) {
        // (The game itself goes on without anti-aliasing then.)
        std::printf("     %s\n", SDL_GetError());
        check(samples > 1, "a window with OpenGL 3.3");
        if (window) SDL_DestroyWindow(window);
        return;
    }
    SDL_PumpEvents();
    std::printf("     %s, %s, GLSL %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_SHADING_LANGUAGE_VERSION));
    std::printf("     OpenGL %s\n", glGetString(GL_VERSION));
    try {
        dw4::game::GlRenderer renderer;
        no_error("the renderer starts, its shaders build");
        std::vector<std::uint8_t> picture(64 * 48 * 4, 255);
        for (int y = 0; y < 48; ++y)
            for (int x = 0; x < 64; ++x) {
                auto* p = &picture[std::size_t(y * 64 + x) * 4];
                p[0] = x < 32 ? 255 : 0, p[1] = 0, p[2] = x < 32 ? 0 : 255;
            }
        const dw4::game::Viewport all{0, 0, kWidth, kHeight};
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        renderer.draw_movie(picture.data(), 64, 48, 1, all, kWidth, kHeight);
        no_error("a picture is drawn");
        if (samples <= 1) check(two_colours(), "the picture's colours");
        renderer.keep_picture(kWidth, kHeight);
        no_error("the picture is kept");
        glClear(GL_COLOR_BUFFER_BIT);
        check(renderer.draw_kept_picture(kWidth, kHeight), "the kept picture is drawn");
        no_error("without an OpenGL error");
        if (samples <= 1) check(two_colours(), "the kept picture's colours");

        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui_ImplSDL3_InitForOpenGL(window, context);
        check(ImGui_ImplOpenGL3_Init("#version 330"), "the menus start");
        for (int frame = 0; frame < 3; ++frame) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
            ImGui::Begin("F1");
            ImGui::Button("Settings");
            ImGui::End();
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            SDL_GL_SwapWindow(window);
        }
        no_error("the menus are drawn");
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    } catch (const std::exception& e) {
        std::printf("     %s\n", e.what());
        check(false, "the renderer works");
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
}
} // namespace

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::printf("FAIL no video: %s\n", SDL_GetError());
        return 1;
    }
    run(0);
    run(4);
    SDL_Quit();
    std::printf("gl_start: %d failures\n", failures);
    return failures != 0;
}
