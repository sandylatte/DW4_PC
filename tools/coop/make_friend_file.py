#!/usr/bin/env python3
"""Makes the join files for each friend: one for Windows, one for Linux and Mac. Run it with their names, then paste each friend's one-time key."""
import getpass
import ipaddress
import re
import subprocess
import sys
from pathlib import Path

TEMPLATE = r'''@echo off
setlocal
title Digimon World 4
set "HOST=@HOST@"
set "KEY=@KEY@"
set "TS=%ProgramFiles%\Tailscale\tailscale.exe"
set "MSI=%TEMP%\dw4-tailscale-setup.msi"
set "OUT=%TEMP%\dw4-tailscale-status.txt"
set "FRESH="
set "TRIES=0"
cd /d "%~dp0"

if not exist "DW4_PC.exe" (
  echo Put this file in your Digimon World 4 folder, next to DW4_PC.exe.
  echo Then double-click it there.
  goto stop
)
if exist "%TS%" goto check

echo First time on this PC: installing Tailscale, about 170 MB.
echo It is a private connection to your host and nothing else.
curl.exe -fL --progress-bar -o "%MSI%" https://pkgs.tailscale.com/stable/tailscale-setup-latest-amd64.msi
if errorlevel 1 (
  echo The download failed. Check your internet and double-click this file again.
  goto stop
)
echo.
echo Windows will ask for permission. Say Yes only if the publisher is Tailscale Inc.
start /wait "" msiexec.exe /i "%MSI%" /passive /norestart
del "%MSI%" >nul 2>&1
if not exist "%TS%" (
  echo Tailscale was not installed. Double-click this file to try again.
  goto stop
)
set "FRESH=1"

:check
set /a TRIES+=1
"%TS%" status >"%OUT%" 2>&1
if not errorlevel 1 goto online
findstr /l /c:"Logged out" "%OUT%" >nul && goto join
findstr /l /c:"is stopped" "%OUT%" >nul && goto wake
if defined FRESH findstr /l /c:"NoState" "%OUT%" >nul && goto join
if %TRIES% geq 15 (
  echo Tailscale is not answering. Restart your PC and double-click this file again.
  goto stop
)
call :pause2
goto check

:wake
if %TRIES% geq 15 goto lost
echo Tailscale was switched off. Switching it on.
"%TS%" up --timeout=30s
call :pause2
goto check

:join
if %TRIES% geq 15 goto lost
echo Joining your host's private network.
"%TS%" up --auth-key=%KEY% --hostname=@HOSTNAME@ --unattended=true --shields-up=true --accept-dns=false --accept-routes=false --timeout=60s
if errorlevel 1 (
  echo Joining failed. The key in this file works once and runs out after a while.
  echo Ask your host for a new file.
  goto stop
)
set "FRESH=1"
call :pause2
goto check

:online
findstr /b /l /c:"%HOST% " "%OUT%" >nul && goto play
if defined FRESH if %TRIES% lss 15 (
  call :pause2
  goto check
)
:lost
echo This PC's Tailscale can't see your host.
echo Tell your host. If you use Tailscale for something else, say so before changing anything.
goto stop

:play
del "%OUT%" >nul 2>&1
echo Connected. Starting the game. Your host must be waiting for players.
start "" "DW4_PC.exe" --join %HOST%
exit /b 0

:pause2
ping -n 3 127.0.0.1 >nul
exit /b 0

:stop
echo.
pause
exit /b 1
'''

SH_TEMPLATE = r'''#!/usr/bin/env bash
# Digimon World 4: joins your host's private network, then starts the game.
# Made for one person. Don't share it.
#   bash join-digimon-world-4.sh         join your host
#   bash join-digimon-world-4.sh solo    play alone (Linux only)
HOST="@HOST@"
KEY="@KEY@"

stop() { printf '\n%s\n' "$*"; exit 1; }

run_game() { # Linux: through Proton, with the two settings this game needs
  command -v umu-run >/dev/null || stop "umu-launcher is missing. Install it as the guide says, then run this again."
  if [ -f settings.ini ]; then
    sed 's/^msaa=.*/msaa=0/' settings.ini > settings.new && mv settings.new settings.ini # anti-aliasing can give a black window
  else
    printf '[window]\nmsaa=0\n\n[updates]\nautomatic=false\n' > settings.ini
  fi
  export GAMEID=umu-default WINEPREFIX="$PWD/proton-files" PROTONPATH="${PROTONPATH:-GE-Proton}"
  exec umu-run DW4_PC.exe "$@"
}

cd "$(dirname "$0")" || exit 1
mac=""; app=DW4_PC.exe
[ "$(uname)" = Darwin ] && mac=1 && app=DW4_PC.app
[ -e "$app" ] || stop "Put this file in your Digimon World 4 folder, next to $app, and run it there."
if [ "$1" = solo ]; then
  [ -z "$mac" ] || stop "On a Mac, open DW4_PC with a double-click."
  run_game
fi

if [ -n "$mac" ]; then
  export TAILSCALE_BE_CLI=1
  ts() { /Applications/Tailscale.app/Contents/MacOS/Tailscale "$@"; }
  [ -d /Applications/Tailscale.app ] || stop "Install Tailscale first, as the guide says. Don't sign in. Then run this again."
  root=""
else
  ts() { $root tailscale "$@"; }
  command -v tailscale >/dev/null || stop "Install Tailscale first, as the guide says. Don't sign in. Then run this again."
  root=sudo
  echo "This may ask for your computer's password, to set up the private connection."
fi

joined=""
tries=0
while :; do
  tries=$((tries + 1))
  if out=$(root="" ts status 2>&1); then
    printf '%s\n' "$out" | grep -q "^$HOST " && break
    if [ -z "$joined" ] || [ "$tries" -ge 15 ]; then
      stop "This computer's Tailscale can't see your host. Tell your host. If you use Tailscale for something else, say so before changing anything."
    fi
  else
    [ "$tries" -lt 15 ] || stop "Tailscale is not answering. Restart your computer and run this again."
    case "$out" in
      *"Logged out"*)
        echo "Joining your host's private network."
        ts up --auth-key="$KEY" --hostname=@HOSTNAME@ --shields-up=true --accept-dns=false --accept-routes=false --timeout=60s ||
          stop "Joining failed. The key in this file works once and runs out after a while. Ask your host for a new file."
        joined=1 ;;
      *"is stopped"*)
        echo "Tailscale was switched off. Switching it on."
        ts up --timeout=30s ;;
    esac
  fi
  sleep 2
done

echo "Connected. Starting the game. Your host must be waiting for players."
[ -z "$mac" ] || exec ./DW4_PC.app/Contents/MacOS/DW4_PC --join "$HOST"
run_game --join "$HOST"
'''


def build(name: str, key: str, host: str) -> dict[str, bytes]:
    short = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")[:30]
    if not short:
        raise ValueError("The name needs at least one plain letter or number.")
    if not re.fullmatch(r"tskey-auth-[A-Za-z0-9]+-[A-Za-z0-9]+", key):
        raise ValueError("That is not a Tailscale auth key. It starts with tskey-auth-.")
    ipaddress.IPv4Address(host)

    def fill(text: str) -> str:
        return text.replace("@HOSTNAME@", f"dw4-{short}").replace("@HOST@", host).replace("@KEY@", key)

    return {
        "Join Digimon World 4.cmd": fill(TEMPLATE).replace("\n", "\r\n").encode("ascii"),  # cmd.exe needs Windows line endings
        "join-digimon-world-4.sh": fill(SH_TEMPLATE).encode("ascii"),
    }


def write(name: str, files: dict[str, bytes]) -> Path:
    folder = Path(__file__).resolve().parent / "files" / re.sub(r"[^A-Za-z0-9]+", "-", name).strip("-")
    folder.mkdir(parents=True, exist_ok=True)
    for file_name, data in files.items():
        out = folder / file_name
        out.touch(mode=0o600)
        out.write_bytes(data)
    return folder


def main() -> None:
    host = subprocess.run(["tailscale", "ip", "-4"], capture_output=True, text=True, check=True).stdout.strip()
    names = sys.argv[1:] or [input("Friend's name: ").strip()]
    for name in names:
        if not re.search(r"[A-Za-z0-9]", name):
            raise SystemExit("Each name needs at least one plain letter or number.")
    used = set()
    for name in names:
        while True:
            key = getpass.getpass(f"Paste the one-time key for {name} (it stays hidden): ").strip()
            if key in used:
                print("You already used that key for someone else. Each friend needs their own.")
                continue
            try:
                data = build(name, key, host)
                break
            except ValueError as problem:
                print(problem)
                if len(names) == 1:
                    raise SystemExit(1)
        used.add(key)
        folder = write(name, data)
        print(f"Made: {folder}\nSend {name} the .cmd file for Windows or the .sh file for Linux or Mac, not both. The key works once.\n")


if __name__ == "__main__":
    main()
