cmake_minimum_required(VERSION 3.20)
project(rdq3 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# OpenDoors is vendored in third_party/OpenDoors (upstream 2325949 with
# patches/opendoors-telnet-cr.patch applied); only its static library is needed.
set(OPENDOORS_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(OPENDOORS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/OpenDoors)

# RDQ3 is a console door everywhere.  On Windows it must link
# OpenDoors::StaticConsole, or od_parse_cmd_line() refuses to run under a
# console host ("requires a Windows GUI executable").
if(WIN32)
    set(OPENDOORS_LINK_TARGET OpenDoors::StaticConsole)
else()
    set(OPENDOORS_LINK_TARGET OpenDoors::Static)
endif()

# Explicit list, never a glob.
add_executable(rdq3
    src/main.c
    src/door32.c
    src/ui.c
    src/term.c
    src/caps.c
    src/art.c
    src/scene.c
    src/snd.c
    src/sound_data.c
    src/options.c
    src/config.c
    src/tables.c
    src/db.c
    src/world.c
    src/combat.c
    src/town.c
    src/forest.c
    src/training.c
    src/shops.c
    src/bank.c
    src/inn.c
    src/tavern.c
    src/casino.c
    src/joust.c
    src/dungeon.c
    src/lair.c
    src/guild.c
    src/pvp.c
    src/quests.c
    src/social.c
    src/rankings.c
    src/chargen.c
    src/cemetery.c
    src/admin.c
    src/scorehub.c
    src/embedded_art_data.c
    src/art_data.c
    src/music_data.c
)
if(WIN32)
    # icons for OpenDoors' local-console toolbar (a resource-only object is
    # dropped from a static library unless linked in directly)
    target_sources(rdq3 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/OpenDoors/src/ODRes.rc)
endif()
target_link_libraries(rdq3 PRIVATE ${OPENDOORS_LINK_TARGET})
if(WIN32)
    target_link_libraries(rdq3 PRIVATE winhttp)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(rdq3 PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
