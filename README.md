<img width="1338" height="997" alt="image" src="https://github.com/user-attachments/assets/88b985d3-6339-4833-9872-95bd631e2ec0" />

<img width="1324" height="929" alt="image" src="https://github.com/user-attachments/assets/8a8c5df4-0bbd-499b-95be-c70cbdc3790a" />



# Red Dragon Quest III (RDQ3) 2.0.1

A fantasy adventure door game for BBSes. Each player creates a hero, gets 20
fights a day, and works up through twelve levels by hunting in the Dark
Forest, delving the twenty-floor Dungeon Depths, jousting, questing and
duelling the other heroes on the board. Somewhere past level 12 waits the Red
Dragon. Slay it and you win the game.

Players on different BBSes compete on shared InterBBS leaderboards through the
**A-Net Score Hub** (https://scores.a-net.online), the same hub PUMPKO,
ANetRACE and ANetCHESS use.

By StingRay of A-Net Online, https://a-net.online

**All of RDQ3's ANSI art is by cozmo of Lunatics Unleashed BBS**
(lunaticsunleashed.ddns.net, telnet port 2333, SSH port 2222): the title
screen, the Town Square menu and every location screen.

## Where to start

| You are | Read |
|---|---|
| A sysop installing the door | [docs/INSTALLATION.md](docs/INSTALLATION.md) |
| Turning on InterBBS scores | [docs/INTERBBS_SETUP.md](docs/INTERBBS_SETUP.md) |
| A player | [docs/PLAYING.md](docs/PLAYING.md) |
| Building from source | [docs/BUILDING.md](docs/BUILDING.md) |

Builds are provided for Linux x86-64 (static), Raspberry Pi / ARM64 Linux
(static), Windows 64-bit and Windows 32-bit. RDQ3 works with any BBS that
launches native doors with a DOOR32.SYS or DOOR.SYS drop file (Synchronet,
Mystic, ANetBBS and most others).

## What's new in 2.0.1

- Credits for the ANSI art (cozmo of Lunatics Unleashed BBS) in the game,
  on the screen shown when a player leaves the realm, and in the docs.

## What's new in 2.0

Version 2.0 is a rebuild of the game. Everything a player sees has been
redesigned so that each part of the game matters, and the bugs of 1.0 are
gone.

**The game**

- A tighter town: every place on one screen, each a real part of the game.
  1.0's cosmetic side systems and duplicate report screens are gone.
- Twelve levels; you rise by beating your master in the Training Hall once you
  have the experience. Three classes with their own skill and strengths.
- The Dungeon Depths: twenty floors, four named bosses and four relics that
  make you permanently stronger, locked chests, gems and traps.
- The Dragon Lair: wild dragons from level 8, and the Red Dragon at level 12,
  which takes real preparation (potions, an elixir, a hired companion, and
  ideally a day it sleeps).
- Jousting with a real choice each pass, guilds whose treasury pays every
  member, three daily quests, player duels, mail, a casino, companions for
  hire, sixteen achievements and a Hall of Fame.
- A world event every day (blood moon, merchant caravan, plague, festival,
  gold rush, sleeping dragon, storm), each changing how the day plays.
- Two endings for the sysop to choose from: the classic locked win, or
  "reborn", where the champion starts again a little stronger and everyone
  plays on.

**Fixed from 1.0**

- Hunting cost no turns, so experience was unlimited. Every fight now costs one
  of the day's fights.
- Any character named "sysop" or "admin" got the Admin Center. Admin rights now
  come only from the BBS: the caller's BBS user name, or their security level.
- A new player who typed an existing hero's name took over that hero. Names are
  now unique (case and colour codes ignored) and every hero belongs to one BBS
  user.
- Player files had no locking between nodes. All player changes now go through
  one locked file; one hero can't be in the game on two nodes at once, and
  attacks, transfers and guild changes can't be undone by a player who logs in
  at the same moment.
- A caller who hung up could leave the door running and holding the node. The
  door now notices the hang-up and exits at once, saving the hero first.
- The Windows build could quit at start-up with "Unable to access serial port"
  on BBSes that launch local sessions. Fixed.
- The sysop's local window on Windows showed raw colour codes. It now shows the
  game as the caller sees it.

**InterBBS**

The old InterBBS leftovers are gone completely. Score sharing now runs
through the A-Net Score Hub: two network boards (Hero Points and Best Day) in
the Rankings screen, sent and fetched in the background. Turning it on is one
command; see [docs/INTERBBS_SETUP.md](docs/INTERBBS_SETUP.md).

**Upgrading from 1.0** keeps your players: the first start converts
`data/players.dat` (the old file is kept as `players.dat.v1bak`). See
[docs/INSTALLATION.md](docs/INSTALLATION.md#upgrading-from-10).

## License

RDQ3 is built on OpenDoors (https://github.com/RealDeuce/OpenDoors); its
license is included as `docs/OPENDOORS-LICENSE.txt` in each release.
