# Digimon World 4 PC · LAN co-op

Play offline or host a private game for up to four players. Each player needs
their own US GameCube disc image (`GDJEB2`). This repository contains source
code and setup tools. No game image, saves, join credentials or texture packs
are included.

- [Set up a game with friends](docs/FRIEND-GUIDE.md)
- [Host a private session](tools/coop/README.md)
- [Get the Windows build of 1.3.0](https://github.com/pedroafabri/DW4_PC/releases/tag/v1.3.0) or run it on Linux through Proton
- [Build and test the experimental Mac app](packaging/macos/README.md)
- [Read the player guide](docs/PLAYER_GUIDE.md)

This source snapshot builds on [pedroafabri/DW4_PC v1.3.0](https://github.com/pedroafabri/DW4_PC/tree/v1.3.0),
a fork of [Dekirai/DW4_PC](https://github.com/Dekirai/DW4_PC).
It includes native macOS and Linux changes, private co-op helpers and
[menu remaster tools](tools/remaster/menus/README.md).
The Mac app still needs a playtest on real hardware. The online world and
Android release described in some upstream documents are outside this edition.

## Building from source

See [development notes](docs/DEVELOPMENT.md) for prerequisites. To build
the native desktop app with CMake, run these commands from the project root.

```sh
cmake -S . -B build/desktop -DCMAKE_BUILD_TYPE=Release -DDW4_BUILD_APP=ON
cmake --build build/desktop --config Release --target dw4_game
```

## Legal and credits

The project's own code is under the [MIT license](LICENSE), which does not
cover Digimon World 4 or its content. The repository and the releases contain no
game data and no part of the original program. The one file derived from the
game's text is the project's own German translation (`lang/de/game.tsv`). Please
do not share disc images, extracted game files or texture packs made from the
game.

This is an unofficial fan project. It is not affiliated with, endorsed or
sponsored by Bandai Namco, Toei Animation, Nintendo or any other rights holder.
All trademarks belong to their owners and are named only to describe
compatibility.

Built with SDL, Dear ImGui, pl_mpeg, stb, Zstandard and code adapted from
enbrip. Everything used, with its licenses, is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
