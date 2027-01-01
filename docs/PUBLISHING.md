# Publishing a release of this fork

A pushed tag `v<release>` starts `.github/workflows/release.yml`. GitHub builds
the tagged commit on four machines at once (three run a third each of the tests
that need no game data, the fourth packages the Windows zip) and, when all are
done, publishes the release with the text of `docs/changelog/<release>.txt`.
([RELEASE.md](RELEASE.md) describes the original project's own releases, with
Android and the online server.)

## Every release

1. Raise `DW4_PC_RELEASE` at the top of `CMakeLists.txt`. The installed games
   compare this number with the newest release. This fork counts from 1.0.0.
2. Write `docs/changelog/<release>.txt`: a short summary, a few bullets on what
   players notice. Its first line is `Changelog (dd.mm.yyyy) - DW4_PC <release>`
   with the day of the release.
3. When the simulation, a menu of the game or the LAN messages changed, raise
   `kProtocol` in `src/game/netplay.cpp`, so different builds refuse each other
   instead of parting in the middle of a LAN game.
4. Commit everything, then:

       powershell -ExecutionPolicy Bypass -File scripts\publish.ps1 -DryRun
       powershell -ExecutionPolicy Bypass -File scripts\publish.ps1

The script runs every test with your disc image, which GitHub never sees,
packages the game and starts it. The second command then asks, and pushes the
branch and the tag. `-GameData FILE` names the disc image when it is not in
`dist\DW4_PC`. Pushing the tag by hand (`git push origin v<release>`) publishes
too, without the tests that need the game.

The workflow stops without a release when a test fails, the tag is not
`DW4_PC_RELEASE` or the changelog is missing. *Actions* > *Release* > *Run
workflow* on a branch builds and tests without publishing.

## What players get

- The other PCs get the release at the next start of the game, before it runs
  (F1, *Automatic updates*). 1.0.0 and 1.1.0 install it when the game closes. The original DW4_PC needs the
  zip once by hand: extract it over the old folder.
- The package holds no server pins, so it plays offline and over LAN only.
- It has no model of Kuzuhamon Maid Mode, which is not in the public code: she
  looks like Agumon unless `kuzuhamon.dw4form` lies beside `DW4_PC.exe`.

## Changes of the original project

The original is the remote `upstream`:

    git fetch upstream
    git merge upstream/main

Never push its tags here (`git push --tags`): they have the form of a release.
