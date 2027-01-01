#pragma once

#include "windows_update.hpp"

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

// What the launcher (launcher.hpp) says: the status line with its bar, and
// the release's notes as lines to draw. No drawing here.
namespace dw4::game {

struct LauncherStatus {
    std::string text;
    double progress = 0.0; // the bar, 0 to 1; below 0: it moves without an end in sight
    bool problem = false;
};

inline std::string megabytes(std::size_t bytes) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.1f", double(bytes) / (1024.0 * 1024.0));
    return text;
}

// `found`: the newer release's number; `message`: the updater's own words.
inline LauncherStatus launcher_status(update::WindowsUpdater::Step step, const std::string& release, const std::string& found, std::size_t received,
                                      std::size_t expected, const std::string& message) {
    using Step = update::WindowsUpdater::Step;
    switch (step) {
    case Step::checking: return {"Checking for updates...", -1.0};
    case Step::latest: return {"You have the latest version (" + release + ").", 1.0};
    case Step::downloading: {
        const double part = expected ? double(received) / double(expected) : 0.0;
        return {"Update " + found + " found. Downloading: " + megabytes(received) + " of " + megabytes(expected) + " MB (" +
                    std::to_string(int(part * 100.0)) + "%)", part};
    }
    case Step::extracting: return {"Checking and extracting update " + found + "...", -1.0};
    case Step::ready: return {"Installing update " + found + ". The game then opens again by itself.", -1.0};
    case Step::blocked: return {"Update " + found + " is available, but the game folder cannot be changed now. Is another copy of the game open?", 0.0, true};
    case Step::failed: return {message + " You can play the version you have.", 0.0, true};
    case Step::off: break;
    }
    return {message, 1.0};
}

struct NoteLine {
    enum class Kind { heading, bullet, text } kind;
    std::string text;
};

// docs/changelog/<release>.txt: "## " headings, "* " bullets, a line that
// goes on with the one before it is indented. The first line (the date and
// the release) is the launcher's own heading, so it is left out.
inline std::vector<NoteLine> note_lines(std::string_view notes) {
    std::vector<NoteLine> out;
    bool joined = false; // (the line before can go on)
    while (!notes.empty()) {
        const auto end = notes.find('\n');
        auto line = notes.substr(0, end);
        notes = end == notes.npos ? std::string_view() : notes.substr(end + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        const auto first = line.find_first_not_of(' ');
        if (first == line.npos) {
            joined = false;
            continue;
        }
        const bool indented = first > 0;
        line.remove_prefix(first);
        if (line.starts_with("Changelog (")) continue;
        if (line.starts_with("## ")) {
            out.push_back({NoteLine::Kind::heading, std::string(line.substr(3))});
            joined = false;
        } else if (line.starts_with("* ")) {
            out.push_back({NoteLine::Kind::bullet, std::string(line.substr(2))});
            joined = true;
        } else if (indented && joined) {
            out.back().text += ' ';
            out.back().text += line;
        } else {
            out.push_back({NoteLine::Kind::text, std::string(line)});
            joined = true;
        }
    }
    return out;
}

} // namespace dw4::game
