# Hosting a private game

Everyone needs their own US GameCube disc image and the same game version. Guests can follow the [setup guide](../../docs/FRIEND-GUIDE.md). On a regular LAN, use [direct play](../../docs/PLAYER_GUIDE.md#lan-and-direct-play) without the helper scripts.

## Optional Tailscale setup

Configure a dedicated guest tag on your network first. Grant that tag access only to TCP port 52040 on the host. Check for wider rules that would also apply. Use a different single-use, tagged key for each guest. Remove the guest device when access should end.

On the host with Python 3 and Tailscale connected, run the following from this directory. Enter the key at the hidden prompt.

```sh
python3 make_friend_file.py guest1
```

Both scripts in the guest's local files folder contain the same secret. Send only the matching one privately. Never post the files, keys, host address or network configuration. Verify the guest device has the restricted tag before playing.

## Hosting

Choose a LAN game from F1 or start the game with `--host --players 2 --net-delay 5`. Count the host in the number of players. Ask guests to join once you see the waiting screen. Everyone should save and leave through the LAN menu, guests first.

The optional Linux launcher `play.sh` expects Bubblewrap, an X11 display, GE-Proton11-19 and an initialized Wine prefix in `pfx/` beside the script. Place the Windows game in `game/`. This launcher keeps local copies of guest saves under `save-backups/` while hosting. Tell guests about the backups and keep them private.
