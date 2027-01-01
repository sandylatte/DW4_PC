# DW4_PC on a Mac

`.github/workflows/mac.yml` builds `DW4_PC.app` for Apple silicon and Intel, macOS 13.3 or newer, and keeps the zip with
the run. It publishes nothing.

- **First start:** the app isn't signed by a registered Apple developer. Open it once, then allow it under
  *System Settings > Privacy & Security > Open Anyway*.
- **The player's files** (settings, saves, a converted disc image) lie in `~/Library/Application Support/DW4_PC`, so a new
  version of the app replaces nothing of them.
- **LAN games** work with the Windows version of the same release: `DW4_PC.app/Contents/MacOS/DW4_PC --join HOST`, or
  F1 > Online > LAN game.
- **Not on the Mac:** the online world, automatic updates and crash reports.
