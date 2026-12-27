# Building RDQ3

RDQ3 is a standard CMake project in C99. OpenDoors is vendored under
`third_party/OpenDoors/` (a plain copy, nothing to initialize) and is built as
part of the same CMake run.

The bundled copy is OpenDoors commit `2325949` with two fixes applied:
`patches/opendoors-telnet-cr.patch` (Enter needed twice over telnet sockets)
and `patches/opendoors-send-stall.patch` (output was cut off when a caller's
line paused for a second). If you replace `third_party/OpenDoors` with a fresh
checkout, apply both with `git apply` from inside that folder.

Requirements: CMake 3.20+ and a C99 compiler. `util/build_all.sh` builds all
four release targets from Linux, and `util/make_release.sh` packages them
(plus a source zip) under `release/`.

## Linux

    cmake -S . -B build
    cmake --build build -j4

A portable, fully static build (the one released):

    cmake -S . -B build-static -DCMAKE_EXE_LINKER_FLAGS=-static
    cmake --build build-static -j4

The static link prints a harmless warning about `getpwuid`; it only concerns
OpenDoors' local mode and never a BBS session.

## Raspberry Pi / ARM64 (cross-compiled)

    sudo apt install gcc-aarch64-linux-gnu
    cmake -S . -B build-pi -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake -DCMAKE_EXE_LINKER_FLAGS=-static
    cmake --build build-pi -j4

A static ARM64 binary for 64-bit Raspberry Pi OS (Pi 3 and later). Test it on
real Pi hardware; it can't be run on an x86-64 machine.

## Windows (cross-compiled with MinGW-w64)

    sudo apt install mingw-w64
    cmake -S . -B build-win   -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-toolchain.cmake        # 64-bit
    cmake -S . -B build-win32 -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-i686-toolchain.cmake   # 32-bit
    cmake --build build-win -j4
    cmake --build build-win32 -j4

On Windows RDQ3 links `OpenDoors::StaticConsole` (it's a console program); the
plain GUI library builds but refuses to start under a console. The only DLLs
used ship with Windows (including `WINHTTP` for the score hub). With Wine
installed, `wine build-win/rdq3.exe -L` gives a quick local test.

## FreeBSD and macOS

GitHub builds and plays these two (`.github/workflows/build.yml`) and keeps them
as the artifacts `rdq3-freebsd` and `rdq3-macos`. To package them too, before
`util/make_release.sh`:

    gh run download RUN_ID -n rdq3-freebsd -D build-freebsd
    gh run download RUN_ID -n rdq3-macos -D build-macos
    chmod +x build-freebsd/rdq3 build-macos/rdq3

A full release is seven files: six programs and the source.

## Art

The ANSI screens are compiled into the program from `art-src/*.ans`. After
editing one, run `python3 util/gen_embedded_art.py` (it rewrites
`src/embedded_art_data.c`) and rebuild. `util/check_art_map.sh` lists the
expected files. Art that the game no longer uses is kept in
`dev-history/art/`. The title, Town Square and armory (`intro`, `main`,
`weapon`) are cozmo's; the rest are written by `python3 tools/make_art.py --ansi`
from the pictures in `tools/scenes.py`.

## Pictures, sound and tests

The pictures are in `src/art_data.c`, made by `python3
tools/make_art.py` (needs numpy and Pillow; about ten minutes the first time,
then only what changed). Monsters are in `tools/foes.py`, places in
`tools/places.py`, effects in `tools/effects.py`, the locations' pictures in
`tools/scenes.py`. The music is `src/music_data.c`, made by `python3
tools/make_music.py`. The sound effects are `src/sound_data.c`, made by `python3
tools/make_sounds.py` (needs numpy and ffmpeg).

`python3 tests/play.py build/rdq3` calls the built program over a socket and
plays it: plain ANSI, HD in every character size, and hang-ups.

## Source layout

| File | What it does |
|---|---|
| `src/main.c` | Start-up, the exit hook, score reporting |
| `src/door32.c` | OpenDoors session start-up, drop-file fixes, admin rights |
| `src/ui.c` | All terminal output and input (color codes, prompts, art) |
| `src/term.c` `caps.c` | The terminal: keys, colors, what it can do |
| `src/scene.c` `art.c` | Battles, jousts and places as pictures |
| `src/snd.c` | Sound effects and music (SyncTERM) |
| `src/options.c` | The Options screen |
| `src/config.c` | `cfg/rdq3.cfg` |
| `src/tables.c` | Monsters, masters, gear, bosses: the balance numbers |
| `src/db.c` | `data/players.dat`, locking, 1.0 conversion |
| `src/world.c` | Days, world events, news, mail, Hall of Fame, the win lock |
| `src/combat.c` | The fight engine |
| `src/town.c` | Town Square, daily reset, status bar, achievements |
| `src/forest.c` `dungeon.c` `lair.c` `training.c` | Adventuring |
| `src/shops.c` `bank.c` `inn.c` `tavern.c` `casino.c` | Town services |
| `src/joust.c` `guild.c` `pvp.c` `quests.c` | Daily activities and other players |
| `src/social.c` `rankings.c` | Mail & News, rankings, stats |
| `src/chargen.c` `cemetery.c` `admin.c` | New heroes, death, the Admin Center |
| `src/scorehub.c` | The A-Net Score Hub client (shared with ANetRACE / ANetCHESS) |

Development notes from earlier versions are in `dev-history/`.
