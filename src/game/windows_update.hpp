#pragma once

#include "form_file.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace dw4::update {

// The installed Windows client only. Everything downloaded stays in memory
// until the start of the game (install_now) or a normal exit accepts a
// complete, verified update.
class WindowsUpdater {
public:
    ~WindowsUpdater();
    // `figure`: a file of the running release that the program folder lacks
    // (the extra form's model); it comes in before the look for an update.
    void start(std::string release, const game::FormFile* figure = nullptr);
    // The look for an update, and why that file did not come.
    std::string status() const;
    bool ready() const;
    // That file's checked bytes, once.
    std::vector<std::uint8_t> take_figure();
    void finish(bool apply);

    // For the launcher, the window before the game (launcher.hpp).
    // `blocked`: a newer release, but this folder cannot be changed now.
    enum class Step { off, checking, latest, downloading, extracting, ready, blocked, failed };
    Step step() const { return step_.load(); }
    std::string found() const; // the newer release's number, "" while none is known
    std::size_t received() const { return received_.load(); }
    std::size_t expected() const { return expected_.load(); }
    bool checking() const { return checking_.load(); }
    // Whether the game has to wait: while GitHub has a moment to answer
    // (`waited`: since the start of the look) and while an update comes in.
    // After no answer in time, a failure or in a folder without write access
    // it does not; a running look goes on for the normal exit.
    bool holds_game(std::chrono::steady_clock::duration waited) const;
    // ready() and holds_game(): puts the update in. True: restart() and end
    // this process; false: the installed version plays.
    bool install_now();
    // The installed game with this process's command line.
    bool restart() const;

private:
    friend struct WindowsUpdaterTest;
    void report(std::string message);
    void get_figure(const game::FormFile& figure, const std::function<std::string()>& download);
    mutable std::mutex mutex_;
    std::string message_, figure_problem_, found_;
    std::atomic<Step> step_{Step::off};
    std::atomic<bool> checking_{false};
    std::atomic<std::size_t> received_{0}, expected_{0}; // (expected_: 0 until there is a newer release)
    std::atomic<bool> writable_{true};
    bool installed_ = false;
    std::jthread worker_;
    std::filesystem::path root_;
    std::array<std::uint32_t, 5> image_{};
    std::string release_;
    std::vector<std::pair<std::string, std::string>> files_;
    std::vector<std::uint8_t> figure_; // (the worker's until figure_ready_)
    std::atomic<bool> figure_ready_{false};
};

// The start of a game that restart() began: waits until the old process has
// let go of the log and the saves. True then: this start looks for no update
// before the game runs, so a release can never restart itself in a circle.
bool started_by_update();

} // namespace dw4::update
