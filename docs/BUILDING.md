# Building RDQ3

RDQ3 is a standard CMake project in C99. OpenDoors is vendored under
`third_party/OpenDoors/` (a plain copy, nothing to initialise) and is built as
part of the same CMake run.

The bundled copy is OpenDoors commit `2325949` with one fix applied,
`patches/opendoors-telnet-cr.patch` (Enter needed twice over telnet sockets).
If you replace `third_party/OpenDoors` with a fresh checkout, apply it with
`git apply ../../patches/opendoors-telnet-cr.patch` from inside that folder.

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

## Art

The ANSI screens are compiled into the program from `art-src/*.ans`. After
editing one, run `python3 util/gen_embedded_art.py` (it rewrites
`src/embedded_art_data.c`) and rebuild. `util/check_art_map.sh` lists the
expected files. Art that the game no longer uses is kept in
`dev-history/art/`.

## Source layout

| File | What it does |
|---|---|
| `src/main.c` | Start-up, the exit hook, score reporting |
| `src/door32.c` | OpenDoors session start-up, drop-file fixes, admin rights |
| `src/ui.c` | All terminal output and input (colour codes, prompts, art) |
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
