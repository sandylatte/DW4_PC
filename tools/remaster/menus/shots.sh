#!/usr/bin/env bash
# shots.sh OUT [PACK]: hidden runs of the Linux build, screenshots of menus; the installed game is not touched.
set -eu
G="$(realpath "$(dirname "$0")/../../../build/linux/dw4_game")"
ISO="$(realpath "${DW4_ISO:?Set DW4_ISO to your disc image path}")"
if [ -n "${2:-}" ]; then export DW4_TEXTURE_PACK="$(realpath "$2")"; fi
out="$1"; mkdir -p "$out/card/Card A" "$out/card/Card B"; cd "$out"
export DW4_NO_ERROR_BOX=1 DW4_WINDOW=3440x1440 DW4_WIDESCREEN=1 DW4_TRACE_FINGERPRINT=300
printf '800 START 6\n1000 DPAD_DOWN 4\n1100 A 6\n1300 B 6\n1400 B 6\n' > d.txt; printf '400 START 5\n' > l.txt
seq 100 90 4000 | sed 's/$/ START 4/' > t.txt
run() { n=$1; f=$2; shift 2; nice timeout 60 "$G" --data "$ISO" --card-dir card --screenshot $n.bmp --screenshot-frames $f "$@" > $n.log 2>&1 || echo "$n failed"; }
run dungeon 190,900,1250,1480 --stage dng101b1 --smoke-test 1500 --input d.txt
run lobby 800 --stage stagml11 --smoke-test 810 --input l.txt
run boot 600,1000,1400,1800,2400,3000 --smoke-test 3010 --input t.txt
for bmp in ./*.bmp; do magick "$bmp" "${bmp%.bmp}.png"; done
