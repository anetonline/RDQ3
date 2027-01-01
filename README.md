<img width="1338" height="997" alt="image" src="https://github.com/user-attachments/assets/88b985d3-6339-4833-9872-95bd631e2ec0" />

<img width="1324" height="929" alt="image" src="https://github.com/user-attachments/assets/8a8c5df4-0bbd-499b-95be-c70cbdc3790a" />

<img width="1260" height="690" alt="image" src="https://github.com/user-attachments/assets/5d9f4fed-94a0-482c-b181-d84596b88d0f" />

<img width="1338" height="883" alt="image" src="https://github.com/user-attachments/assets/90df1e39-adce-470a-a9b5-106cca93fd43" />


# Red Dragon Quest III (RDQ3) 2.1.5

A fantasy adventure door game for BBSes. Each player creates a hero, gets 20
fights a day, and works up through twelve levels by hunting in the Dark
Forest, delving the twenty-floor Dungeon Depths, jousting, questing and
dueling the other heroes on the board. Somewhere past level 12 waits the Red
Dragon. Slay it and you win the game.

Players on different BBSes compete on shared InterBBS leaderboards through the
**A-Net Score Hub**, the same hub PUMPKO,
ANetRACE, ANetCHESS and ANetPRISM use.

By StingRay of A-Net Online, https://a-net.online

**The title screen, the Town Square menu and the armory are ANSI art by cozmo
of Lunatics Unleashed BBS** (lunaticsunleashed.ddns.net, telnet port 2333, SSH
port 2222). Every other picture and all the sounds are made by the scripts in
`tools/`.

## Where to start

| You are | Read |
|---|---|
| A sysop installing the door | [docs/INSTALLATION.md](docs/INSTALLATION.md) |
| Turning on InterBBS scores | [docs/INTERBBS_SETUP.md](docs/INTERBBS_SETUP.md) |
| A player | [docs/PLAYING.md](docs/PLAYING.md) |
| Building from source | [docs/BUILDING.md](docs/BUILDING.md) |

Builds are provided for Linux x86-64 (static), Raspberry Pi / ARM64 Linux
(static), Windows 64-bit and 32-bit, FreeBSD and macOS. RDQ3 works with any BBS that
launches native doors with a DOOR32.SYS or DOOR.SYS drop file (Synchronet,
Mystic, ANetBBS and most others).

## What's new in 2.1.5

- HD now works in SyncTERM 1.10a and in RGTerm too, not only in SyncTERM 2.0.
- Beating the Red Dragon is saved at once, so a line that drops on the victory page
  changes nothing.
- On a slow line a caller no longer misses out on HD, sound and music because the
  terminal's answer came late.

## What's new in 2.1.4

- **Faster:** each screen update goes out at once, instead of waiting for the caller's
  computer to confirm the one before.
- **Windows:** faster for callers. The game no longer draws everything a second time
  in the window on the BBS computer, so that window stays blank during a call.
- If the BBS gave the caller's speed as 0 in DOOR32.SYS, the game ran on the BBS
  computer's own screen and the caller saw nothing. It now goes to the caller.

## What's new in 2.1.3

- **Synchronet sysops can install it with one command**: the package now has an
  `install-xtrn.ini`. See [the install guide](docs/INSTALLATION.md). Thanks to Rob Swindell for
  suggesting it.

## What's new in 2.1.2

- A picture could freeze the game for a minute (at "..."), and then HD was off
  for the rest of the call. It happened when the line paused for a second while
  a picture was on its way. Now the game waits and the picture arrives.
- The dungeon's torches hang on the wall, not on the guards' shields.

## What's new in 2.1.1

- A new version of cozmo's title screen, in 23 rows. The old one lost its top
  rows on most terminals. Thanks, cozmo!

## What's new in 2.1.0

- **Battles you can see.** Your hero (warrior, rogue or mage, man or woman)
  faces every one of the game's 100-odd monsters, masters, bosses and dragons,
  with sword blows, spells, bombs, arrows and dragon fire, in the forest, the
  dungeon, the Red Dragon's lair and more. In **HD** in SyncTERM 1.10 or newer and RGTerm, and in
  24-bit color or 256 colors in any terminal that has them. Everyone else gets
  the classic text fight.
- **A picture for every place**: the tavern, the casino, the dungeon gate, the
  Red Dragon on his gold and more, 18 in all, in the same qualities. Callers
  with 16 colors get them as ANSI.
- **A joust you can watch**: two knights, two lances, and a crowd.
- **Music and sound** in SyncTERM: seven pieces of music (2.0) and 37 sound
  effects (1.10 and later): steel on steel, dragon fire, hoofbeats, coins.
  Every foe has a voice.
- **Options** (O in town): display, pictures, sound, music.
  If your SyncTERM can't show HD, this screen says what to change.
- Every monster strikes in its own way: wolves bite, archers shoot.
- **FreeBSD and macOS versions.**
- Enter attacks. Potions and elixirs aren't wasted when you aren't hurt.

**Fixed**

- Hanging up in a fight was a free escape. The foe now gets one more blow, and
  a duel you hang up on counts as running away.
- Hanging up while reading mail lost the letters.
- Two heroes whose names differed only in punctuation shared a mailbox.
- Skill and bomb messages showed the damage before your Squire's help or a
  rival's armor.
- Dying in a duel cost three quarters of your gold instead of half.
- Dying to a stair guard named the wrong floor in the news.
- Wild dragons didn't count as monsters slain.
- A hero reborn after the Red Dragon kept quests meant for level 12.
- Attack a Player listed only 18 heroes.
- The door starts when the path to DOOR32.SYS is longer than 59 characters.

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
  now unique (case and color codes ignored) and every hero belongs to one BBS
  user.
- Player files had no locking between nodes. All player changes now go through
  one locked file; one hero can't be in the game on two nodes at once, and
  attacks, transfers and guild changes can't be undone by a player who logs in
  at the same moment.
- A caller who hung up could leave the door running and holding the node. The
  door now notices the hang-up and exits at once, saving the hero first.
- The Windows build could quit at start-up with "Unable to access serial port"
  on BBSes that launch local sessions. Fixed.
- The sysop's local window on Windows showed raw color codes. It now shows the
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

RDQ3 is released under the MIT license, copyright (c) 2026 Jerry Reed
(StingRay): see [LICENSE](LICENSE).

The ANSI art by cozmo of Lunatics Unleashed BBS (the title screen, the Town
Square menu and the armory) belongs to cozmo and isn't covered by the MIT
license: ask cozmo before using it anywhere else.

It is built on OpenDoors (https://github.com/RealDeuce/OpenDoors); its
license is included as `docs/OPENDOORS-LICENSE.txt` in each release.
