# Playing Red Dragon Quest III

The realm is overrun with monsters, and somewhere in the mountains the Red
Dragon sleeps on its hoard. You start as a peasant with a borrowed cudgel. Get
strong enough, and you might be the one to end it.

## Your hero

The first time you enter you create a hero. The name must be unique on your
BBS; you can color it with `|01` to `|15` codes (for example `|12Sir |14Galen`).
Then pick a calling:

| Class | Strength | Skill |
|---|---|---|
| **Warrior** | Most hit points, and 10% more every level. | **War Cry**: a blow for 2.2x damage. |
| **Rogue** | Quickest (dodges and escapes more), finds 20% more gold. | **Backstab**: 1.8x damage. |
| **Mage** | Pays half price at the healer. | **Arcane Nova**: 2x damage and heals you 10%. |

Each day you get **20 fights** (your sysop may change this), **3** attacks on
other heroes, **3** jousts and a number of **skill uses** (1, plus 1 for every
two levels). Everything refills at midnight.

The two lines at the top of most screens show your hero: level and title, hit
points, gold on hand, bank, gems, fights and skill uses left, and how deep
you've been in the dungeon.

## Getting stronger

Fight in the **Dark Forest** for gold and experience. When you have enough
experience, the **Training Hall** says so: beat your master to rise a level
(more hit points, strength and defense). You can try once a day; a master
doesn't kill you, you just limp out with 1 hit point. There are **twelve
levels**.

Spend gold at **Weapons & Armor**. The smith takes your old gear in trade for
half its price. Keep your gold in the **Royal Bank**: gold on hand is lost when
you die, stolen by pickpockets, and taken by heroes who beat you. The bank pays
1% interest a day.

## Fighting

Each round you choose:

- **A**ttack.
- **S**kill: your class skill, while you have uses left.
- **P**otion: heals 40% of your hit points. **E**lixir: heals you fully.
- **B**omb: a burst of fire whose damage depends on your level, not your weapon.
- **R**un: Rogues get away most often. Some fights can't be fled.

Your strength plus your weapon decide how hard you hit; your defense plus your
armor soak up blows; agility helps you dodge. You can carry at most
**6 potions, 1 elixir and 5 bombs**, so a long fight is a matter of timing.

Hanging up is no way out: your foe gets one last blow, and if that kills you,
you're dead. Hanging up on a duel counts as running away.

### Pictures, music and sound

With 256 colors or more, places, battles and jousts are shown as pictures: in full HD in
**SyncTERM 1.10 or newer** (in a window, Screen Mode 80x25) and **RGTerm**, and in blocks of color in
other terminals. SyncTERM also plays sound effects (1.10 and later) and music
(2.0), and RGTerm plays both. The first time you meet a foe in HD its picture is sent to your
SyncTERM, which keeps it for next time. **O** in town has the settings, and
tells you if something is keeping HD off.

## Death

If you die you lose half the gold you were carrying and a tenth of your
experience toward the next level, and you wake in the **Cemetery**:

- pay the gravedigger to dig you out (from your purse or the bank, up to three
  times a day; you rise with half your hit points),
- pray to the gods once (a 1 in 4 chance of a free return), or
- wait: every dead hero rises at dawn, at full health.

## Around town

| Key | Place | What it's for |
|---|---|---|
| F | The Dark Forest | Fights, gold and experience. One look costs one fight. Now and then something stranger happens: a hermit, a shrine, a pickpocket, a lost key. |
| D | Dungeon Depths | Twenty floors, tougher and better paid than the forest. |
| L | Dragon Lair | Wild dragons from level 8; the Red Dragon at level 12. |
| T | Training Hall | Beat your master to rise a level. |
| W | Weapons & Armor | Twelve weapons and twelve suits of armor. |
| H | Healer & Apothecary | Healing, potions, elixirs, fire bombs, iron keys, and gem tonics. |
| B | Royal Bank | Deposit, withdraw, and send gold to another hero (5% fee). |
| I | Traveler's Inn | Rent a room, hire a companion, hear the bard. |
| R | Rusty Flagon Tavern | Gossip, the Dragon Casino, arm-wrestling, and a barkeep who can be bought. |
| J | Jousting Arena | Three jousts a day, and a champion to unseat. |
| G | Guild Hall | Found or join a guild; its treasury pays every member. |
| A | Attack a Player | Fight another hero. |
| Q | Quest Board | Three new quests every day. |
| M | Mail & News | Letters, today's and yesterday's news, the Hall of Fame. |
| V | View Rankings | Heroes on this BBS, and the InterBBS boards. |
| Y | Your Stats | Your record and achievements. |
| O | Options | Display, pictures, sound and music. |
| X | Leave the Realm | Quit for today. |

### The Dungeon Depths

Going down a floor costs a fight: something always guards the stairs.
Searching a floor also costs a fight and turns up monsters, iron-bound chests
(you need an iron key, sold at the apothecary), veins of gems, and the
occasional trap. When you go back to town you keep your place, and come back
to the same floor; dying sends you back to the top.

Every fifth floor is held by a boss, and each boss carries a relic that makes
you permanently stronger:

| Floor | Boss | Relic |
|---|---|---|
| 5 | Skraag the Goblin King | Crown of the Goblin King: +10 Strength |
| 10 | Vessarine the Lich | Phylactery Shard: +60 hit points |
| 15 | The Bone Colossus | Colossus Heart: +15 Defense |
| 20 | Xal'thuun, Wyrm of the Abyss | Abyssal Eye: +1 skill use every day |

### The Inn and companions

A room for the night (it costs more as you rise) ends your day, and while you
sleep there no other hero can reach you... unless someone bribes the barkeep.

For a fee a companion follows you until midnight:

| Companion | Help |
|---|---|
| Squire | +15% damage |
| Ranger | an extra arrow in about a third of rounds |
| Cleric | heals 4% of your hit points every round |
| Shieldbearer | blocks 20% of every hit, even dragon fire |

### The Rusty Flagon

**Gossip** is the day's news. Downstairs, the **Dragon Casino** has slots,
roulette (red/black, even/odd, or a single number for 36 times your bet) and dragon dice;
bets grow with your level, and the house keeps its edge. **Bram the smith**
will arm-wrestle you once a day for a stake. The **barkeep**, for a price,
will let you into a sleeping hero's room.

### Jousting

Three passes. Each pass, choose where to **aim** your lance and where to hold
your **shield**: high, middle or low. A lance that meets a shield is turned
aside. Otherwise it scores 2 points high or 1 point middle or low, and a low
hit might throw your opponent from the saddle and win outright. Every knight
favors one guard, so watch for it. After 10 wins you can challenge **Lady
Ysmay of the Silver Lance**, the arena champion, once a day. Unseat her and
you're **Champion of the Lists**. No jousting on stormy days.

### Guilds

Founding a guild costs 25,000 gold; joining is free. For every 50,000 gold in
the treasury each member earns 1% more gold from monsters, up to +20%. Anyone
can donate. The leader can expel members; if the leader leaves, the
highest-level member takes over, and a guild with nobody left disbands.

### Attacking other heroes

You can attack heroes who aren't in the game right now, are alive, aren't
asleep at the Inn, and are no more than three levels below you. The loser
dies. If you win, you take half the gold they were carrying. If you lose,
*they* take half of yours, and you die. The other hero gets a letter either
way.

### Quests

Three quests are posted every dawn: slay monsters, reach a new dungeon floor,
win jousts, win gold at the tavern, beat another hero, or find gems. Progress
counts as you play; collect the reward (gold, experience, sometimes a gem) at
the Quest Board.

## The world

Each day brings an event, shown on the Town Square:

| Event | Effect |
|---|---|
| Blood moon | Monsters hit harder, but give 50% more experience. |
| Merchant caravan | Gear and potions cost 20% less. |
| Plague | The healer charges double. |
| Harvest Festival | Rooms at the Inn are free. |
| Gold rush | Monsters carry 50% more gold. |
| The dragon slumbers | The Red Dragon fights at three-quarters strength. |
| Storm | No jousting. |

## Achievements

First Blood, Monster Hunter (100 kills), Slayer of Thousands (1,000 kills),
Promoted, Seasoned (level 6), Legend (level 12), Deep Delver (floor 10), Abyss
Walker (floor 20), Relic Hunter (all four relics), Jouster (10 jousts),
Champion of the Lists, Duelist (10 wins over other heroes), Wyrm Hunter (a
wild dragon), Dragonslayer, Wealthy (1,000,000 in the bank) and Questor (25
quests). Each one is announced in the news.

## The Red Dragon

At level 12 the masters have nothing left to teach you, and the Dragon Lair's
cave is open. The Red Dragon:

- costs three fights to reach, and you can face it once a day,
- can't be fled,
- has a terrible fire breath that goes straight through armor.

Go in at full health with a full belt of potions, your elixir and your skill
uses, hire a companion that day, and if you can, wait for a day the news says
it **slumbers**. Rushing in unprepared is how most heroes end up in the
Cemetery.

Slay it and your name goes into the **Hall of Fame**. Depending on how your
sysop has set the game up, either you've **won the game** and the realm rests
until a new game begins, or you are **reborn**: you start again at level 1, a
little stronger and forever a Dragonslayer, and everyone plays on.

## InterBBS

If your sysop has turned on the A-Net Score Hub, **View Rankings** shows two
network boards alongside your own BBS:

- **Hero Points**: lifetime experience, plus 500,000 for every Red Dragon
  slain.
- **Best Day**: the most experience a hero has earned in a single day.

---

The title screen, the Town Square menu and the armory are ANSI art by cozmo of
Lunatics Unleashed BBS.
