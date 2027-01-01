# Installing RDQ3 2.1.5

RDQ3 is a native door for any BBS that can launch an external program with a
`DOOR32.SYS` or `DOOR.SYS` drop file: Synchronet, Mystic, ANetBBS and most
others. Nothing needs compiling on the BBS. Pick the archive for your BBS
machine:

| BBS machine | Archive |
|---|---|
| Linux x86-64 (any distribution) | `rdq3_v2.1.5_linux-x64-static.tar.gz` |
| Raspberry Pi / ARM64 Linux (64-bit OS) | `rdq3_v2.1.5_linux-arm64-pi.tar.gz` |
| Windows 64-bit | `rdq3_v2.1.5_win64.zip` |
| Windows 32-bit | `rdq3_v2.1.5_win32.zip` |
| FreeBSD 14 or newer, 64-bit | `rdq3_v2.1.5_freebsd-x64.tar.gz` |
| macOS 11 or newer, Apple silicon or Intel | `rdq3_v2.1.5_macos.tar.gz` |

The Linux, Pi and FreeBSD builds are fully static: no libraries to install. The
Windows builds need only what every Windows 7 or later system already has.
All the art and sound is built into the program. (The title screen, the Town
Square menu and the armory are by cozmo of Lunatics Unleashed BBS.)

The macOS program isn't signed with an Apple developer certificate. If macOS
refuses to open it after a download, run this once in its folder:
`xattr -d com.apple.quarantine rdq3`.

## Install

1. Unpack the archive into its own folder, e.g. `/sbbs/xtrn/rdq3` or
   `C:\mystic\doors\rdq3`.
2. Copy `cfg/rdq3.cfg.example` to `cfg/rdq3.cfg` and set at least
   `bbs_name` and who your admins are (see [Configuration](#configuration)).
   Without a config file the game still runs, with defaults and no admins
   (except at the local console).
3. Linux / Pi: `chmod +x rdq3`.
4. Add the door to your BBS (below). It must start in its own folder (that is
   its working directory) and needs to be able to write there: it keeps all
   game data in `data/`, which it creates on the first run.
5. Try it locally first: `./rdq3 -L` (Windows: `rdq3.exe -L`).

### Synchronet

**The quick way:** put the files in `xtrn/rdq3`, go to Synchronet's `exec`
directory and run (`./jsexec` on Linux and other Unix systems)

    jsexec install-xtrn.js ../xtrn/rdq3

or, as sysop while online, `;exec ?install-xtrn ../xtrn/rdq3`. It reads the
door's `install-xtrn.ini`, asks which section you want it in, and adds it with
the settings below. If Red Dragon Quest III is already on your menu you don't need this:
just replace the program.

**By hand**, in SCFG > External Programs > Online Programs:

- Internal code: `RDQ3`
- Start-up directory: `../xtrn/rdq3`
- Command line: `rdq3%. -D %f` (Synchronet turns `%.` into `.exe` on Windows
  and into nothing elsewhere)
- Multiple concurrent users: Yes
- Native executable: Yes
- Drop file: DOOR32.SYS or DOOR.SYS (both work)

### Mystic

Add RDQ3 as a native door that starts in its own folder, with the drop file
path after `-D`, for example:

    /mystic/doors/rdq3/rdq3 -D %PDOOR.SYS

**Mystic on Linux: use DOOR.SYS.** Mystic's DOOR32.SYS on Linux doesn't work
with OpenDoors doors (the same is true of other doors on that platform).

### ANetBBS and others

Point the door at the program with `-D` and the drop file:

    rdq3 -D path/to/door32.sys

If the BBS puts `door32.sys` or `door.sys` in the door's folder, `-D` can be
left out. The drop file's name must end in `door32.sys` or `door.sys`; that is
how the door tells the formats apart.

**A black screen, or nothing happens?** Switch the door's drop file type to
DOOR.SYS before looking anywhere else.

## Configuration

`cfg/rdq3.cfg`, one `key=value` per line, `#` for comments. Every key is
optional.

| Key | Default | Meaning |
|---|---|---|
| `bbs_name` | `Local BBS` | Your BBS's name, shown in the door. |
| `daily_turns` | `20` | Fights each hero gets per day (1-200). |
| `ansi_enabled` | `1` | `0` sends plain text to everyone. Callers whose terminal reports no ANSI get plain text anyway. |
| `admin_name` | none | A **BBS user name**, exactly as your BBS writes it in the drop file, who may open the Admin Center. Repeat the line for more admins. |
| `admin_min_security` | `0` (off) | Every caller at or above this BBS security level is an admin. |
| `win_mode` | `lock` | What happens when someone slays the Red Dragon: `lock` ends the game until you start a new one; `reborn` puts the champion in the Hall of Fame and starts them again at level 1, a little stronger, while everyone plays on. |

Admin rights come only from the BBS: the caller's BBS user name or security
level. A hero's name never grants anything, so a player can't make themselves
an admin by naming a hero "sysop". The sysop playing locally (`rdq3 -L`, no
drop file) is always an admin.

## The Admin Center

Admins see `(!) Sysop: Admin Center` in the Town Square. It offers:

- **Edit a hero**: raise them from the dead, refill today's fights, set their
  gold, or delete them. Changes are refused while that player is in the game,
  so their session can't overwrite them.
- **Unlock the game**: after a Red Dragon win in `lock` mode, reopen the realm
  and keep every hero.
- **Start a new game**: deletes every hero, guild, letter and the news, and
  clears the winner. The Hall of Fame is kept. Asks twice.
- **Sync with the score hub now** (when InterBBS is turned on).

## Local play

    ./rdq3 -L                       play at the console (you are admin)
    ./rdq3 -L -u "Some User"        play as that BBS user's hero
    ./rdq3 -L -b "Test BBS"         show a different BBS name for this run

## Days, turns and time

A new day starts at local midnight on the BBS machine. Each hero's fights,
duels, jousts, skill uses and so on refill the first time they enter on a new
day; dead heroes rise at dawn. The world event for the day is chosen by the
first caller of the day.

The door watches for hang-ups and inactivity (OpenDoors' normal time-out) and
exits straight away, saving the hero. If the door is killed outright (power
cut, `kill -9`), that hero stays marked as in the game for up to 20 minutes;
after that they can enter again.

## Data files

Everything lives under `data/` in the door's folder:

| File | What it is |
|---|---|
| `players.dat` | All heroes (one locked file shared by every node). |
| `players.lock/` | Present only for a moment while a node writes; one left by a crash is cleared automatically after 30 seconds. |
| `guilds.txt` | Guilds and their treasuries. |
| `news.txt` | The daily news (the last 7 days are kept). |
| `mail/` | Each hero's letters. |
| `world.dat` | Today's world event. |
| `halloffame.txt` | Everyone who has slain the Red Dragon. |
| `winner.txt` | Present while a won game is locked. |
| `interbbs-*` | Score hub queue, checkpoint, cached boards and last sync log. |

Back up `data/` (and `hub/`, if you use InterBBS) to keep your game. Never
share `hub/sync.json`: it holds your BBS's hub credential.

## InterBBS score sharing

Optional, one command to turn on. See [INTERBBS_SETUP.md](INTERBBS_SETUP.md).

## Upgrading from 1.0

1. Back up the door's folder.
2. Unpack 2.0 over it (the archive has no `data/` or `cfg/rdq3.cfg`, so
   neither is overwritten).
3. **Check `admin_name` in `cfg/rdq3.cfg`.** In 1.0 it named in-game
   characters, and the example file shipped with `admin_name=sysop` and
   `admin_name=admin`. In 2.0 it names BBS users. Remove those two lines and
   put your own BBS user name, or use `admin_min_security`.
4. Start the door once. It converts `data/players.dat` to the 2.0 format and
   keeps the original as `data/players.dat.v1bak`. Each hero keeps their name,
   gold, bank, gems and records, and is linked to their BBS user through 1.0's
   `characters.dat`. Levels and gear are mapped onto 2.0's twelve levels,
   with stats rebuilt to match.
5. Everything else in 1.0's `data/` (turns, arena, housing, legacy and other
   side-system files) is no longer used and can be deleted once you're happy.
6. 1.0's `tournament_win_*`, `intro_delay_ms` and `art_dir` settings are no
   longer read; remove them.
