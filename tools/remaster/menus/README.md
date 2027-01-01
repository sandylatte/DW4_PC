# Sharper menus on Linux

Use a fresh working directory outside the repository. Follow the [remaster guide](../README.md) to prepare an export in `export/`, a Python environment in `venv/` and the UltraSharp V2 model in `models/`. The font redraw uses `/usr/share/fonts/google-noto/NotoSans-CondensedThin.ttf`.

Run `bash build.sh /path/to/work` from this folder. It creates a new `pack/` under the working directory. Keep all generated artwork private.

For optional screenshots, build the Linux game in `build/linux`, install ImageMagick and run `DW4_ISO=/path/to/your.iso bash shots.sh /path/to/new-output /path/to/work/pack` with a display available. Use a new output folder for each run.
