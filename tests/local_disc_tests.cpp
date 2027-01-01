// The search for the disc image beside the program (src/game/local_disc.hpp),
// on synthetic headers.
#include "../src/game/local_disc.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
int checks{};
void check(bool condition, const char* message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}

void write(const fs::path& file, const std::string& id, char revision = 0, bool rvz = false, std::size_t size = 0x100) {
    std::string d(0x100, '\0');
    if (rvz) d.replace(0, 4, "RVZ\x01", 4);
    const std::size_t at = rvz ? 0x58 : 0;
    d.replace(at, 6, id);
    d[at + 7] = revision;
    d.replace(at + 0x1C, 4, "\xC2\x33\x9F\x3D", 4);
    d.resize(size);
    std::ofstream(file, std::ios::binary) << d;
}

void run(const fs::path& root) {
    using dw4::game::local_discs;
    check(local_discs(root / "missing").empty(), "a missing folder has no disc");
    check(local_discs(root).empty(), "an empty folder has no disc");
    write(root / "other.iso", "GALE01");
    write(root / "revision1.iso", "GDJEB2", 1);
    write(root / "short.iso", "GDJEB2", 0, false, 0x40);
    write(root / "notes.txt", "GDJEB2");
    fs::create_directories(root / "folder.iso");
    fs::create_directories(root / "sub");
    write(root / "sub" / "game.iso", "GDJEB2");
    check(local_discs(root).empty(), "other discs, revisions, short files, file types and folders are passed over");
    write(root / "a.rvz", "GDJEB2", 0, true);
    write(root / "z.GCM", "GDJEB2");
    write(root / fs::path(u8"Digimon \u00e7\u65e5 (USA).ISO"), "GDJEB2");
    const auto found = local_discs(root);
    check(found.size() == 3, "ISO, GCM and RVZ are found, whatever the case and the name");
    check(found[0].filename() == fs::path(u8"Digimon \u00e7\u65e5 (USA).ISO"), "plain images by name");
    check(found[1].filename() == "z.GCM" && found[2].filename() == "a.rvz", "an RVZ comes last");
}
} // namespace

int main() {
    const auto root = fs::temp_directory_path() / ("dw4_local_disc_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    int result = 0;
    try {
        run(root);
        std::cout << checks << " local disc checks passed\n";
    } catch (const std::exception& e) {
        std::cerr << "FAILED: " << e.what() << '\n';
        result = 1;
    }
    std::error_code error;
    fs::remove_all(root, error);
    return result;
}
