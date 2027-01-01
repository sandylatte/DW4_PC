#!/usr/bin/env bash
# Digimon World 4 (DW4_PC group edition) through GE-Proton's Wine, walled off from the home folder.
# It gets the screen, sound, controllers and network, and can only write in this folder.
#   play.sh                                      play, or join from the F1 menu
#   play.sh --host --players 4 --net-delay 5     host a private game
set -euo pipefail
here="$(dirname "$(readlink -f "$0")")"
proton="$HOME/.local/share/Steam/compatibilitytools.d/GE-Proton11-19-x86_64"
run="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
if [ ! -x "$proton/files/bin/wine" ]; then
    kdialog --error "GE-Proton11-19 is missing. Install it again with ProtonUp-Qt or ProtonPlus." 2>/dev/null || echo "Missing: $proton" >&2
    exit 1
fi
# Anti-aliasing gives a black window here (GE-Proton 11 + NVIDIA), and the game's Modernized preset turns it on.
ini="$here/game/settings.ini"; if [ -f "$ini" ]; then sed -i 's/^msaa=.*/msaa=0/' "$ini"; fi
auth=(); [ -f "${XAUTHORITY:-}" ] && auth=(--ro-bind "$XAUTHORITY" /run/xauth --setenv XAUTHORITY /run/xauth)
gpu=(); for d in /dev/nvidia*; do [ -c "$d" ] && gpu+=(--dev-bind "$d" "$d"); done
# While hosting, keep a copy of every player's save: the game holds them all in a temp folder and deletes it at the end.
# Each time a save changes, save-backups gets a new dated folder (Card A = host, B to D = players 2 to 4).
if [[ " $* " == *" --host "* ]]; then
  ( set +e; last=""; before=""
    while kill -0 $$ 2>/dev/null; do
      for d in "$here"/pfx/drive_c/users/steamuser/AppData/Local/Temp/dw4_session_0_*; do
        [ -n "$(find "$d" -type f 2>/dev/null | head -1)" ] || continue
        now="$(cd "$d" && find . -type f -exec sha1sum {} + | sort)"
        # two equal looks in a row: nothing is being written right now
        if [ "$now" = "$before" ] && [ "$now" != "$last" ]; then
          to="$here/save-backups/$(date +%Y-%m-%d_%H-%M-%S)"
          mkdir -p "$to" && cp -r "$d"/. "$to"/ && last="$now"
        fi
        before="$now"
      done
      sleep 2
    done ) </dev/null >/dev/null 2>&1 &
fi
exec bwrap --unshare-all --share-net --die-with-parent --clearenv \
  --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib64 /lib64 --symlink usr/sbin /sbin \
  --ro-bind /etc/ld.so.cache /etc/ld.so.cache --ro-bind /etc/fonts /etc/fonts --ro-bind-try /etc/glvnd /etc/glvnd \
  --ro-bind-try /etc/alternatives /etc/alternatives --ro-bind /etc/passwd /etc/passwd --ro-bind-try /etc/localtime /etc/localtime \
  --ro-bind /etc/resolv.conf /etc/resolv.conf --ro-bind /etc/hosts /etc/hosts --ro-bind-try /etc/pki/tls /etc/pki/tls --ro-bind-try /etc/pki/ca-trust /etc/pki/ca-trust \
  --ro-bind /sys /sys --proc /proc --dev /dev --dev-bind-try /dev/dri /dev/dri "${gpu[@]}" --dev-bind-try /dev/input /dev/input \
  --tmpfs /tmp --ro-bind-try /tmp/.X11-unix /tmp/.X11-unix \
  --tmpfs /run --ro-bind-try /run/udev /run/udev --ro-bind-try /run/systemd/resolve /run/systemd/resolve \
  --dir /run/user/1000 --ro-bind-try "$run/pulse" /run/user/1000/pulse \
  --ro-bind "$proton" /proton --bind "$here/pfx" /home/test/pfx --bind "$here/game" /home/test/game \
  --setenv HOME /home/test --setenv USER steamuser --setenv PATH /proton/files/bin:/usr/bin --setenv XDG_RUNTIME_DIR /run/user/1000 --setenv LANG C.UTF-8 \
  --setenv DISPLAY "${DISPLAY:-:0}" "${auth[@]}" \
  --setenv WINEPREFIX /home/test/pfx --setenv WINEDEBUG -all --setenv WINEDLLOVERRIDES "mscoree,mshtml=;winemenubuilder.exe=d" \
  --chdir /home/test/game bash -c 'wine DW4_PC.exe "$@"; wineserver -w' play "$@"
