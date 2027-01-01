#pragma once
// The disc image beside the program: a player who puts their own image into
// the game's folder is not asked for it. Only the header is read here; the
// caller checks the whole image as it checks a chosen one.

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace dw4::game {

// Whether the file's header is that of the supported disc (GDJEB2, disc 0,
// revision 0): at 0 in an ISO / GCM, at 0x58 in an RVZ (rvz.cpp).
inline bool supported_disc_header(const std::filesystem::path& file) {
    std::array<char, 0x80> head{};
    std::ifstream in(file, std::ios::binary);
    if (!in.read(head.data(), std::streamsize(head.size()))) return false;
    const std::size_t at = std::memcmp(head.data(), "RVZ\x01", 4) == 0 ? 0x58 : 0;
    return std::memcmp(head.data() + at, "GDJEB2\0\0", 8) == 0 && std::memcmp(head.data() + at + 0x1C, "\xC2\x33\x9F\x3D", 4) == 0;
}

// The supported images directly in `folder` (no subfolders): .iso and .gcm
// before .rvz (which has to be converted first), each by name.
inline std::vector<std::filesystem::path> local_discs(const std::filesystem::path& folder) {
    std::vector<std::filesystem::path> plain, rvz;
    std::error_code error;
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        std::error_code status;
        if (!it->is_regular_file(status)) continue;
        auto extension = it->path().extension().u8string();
        for (auto& c : extension)
            if (c >= u8'A' && c <= u8'Z') c = char8_t(c - u8'A' + u8'a');
        const bool is_plain = extension == u8".iso" || extension == u8".gcm";
        if ((is_plain || extension == u8".rvz") && supported_disc_header(it->path())) (is_plain ? plain : rvz).push_back(it->path());
    }
    std::sort(plain.begin(), plain.end());
    std::sort(rvz.begin(), rvz.end());
    plain.insert(plain.end(), rvz.begin(), rvz.end());
    return plain;
}

} // namespace dw4::game
