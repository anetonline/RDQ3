# InterBBS Score Sharing

RDQ3 shares scores with other BBSes through the **A-Net Score Hub**,
https://scores.a-net.online, the same hub PUMPKO, ANetRACE and ANetCHESS use.
With it turned on, the door's **View Rankings** screen gets network boards
beside your own:

- **Hero Points**: each hero's lifetime experience, plus 500,000 for every Red
  Dragon they've slain. It only ever grows (death costs experience toward the
  next level, not lifetime experience).
- **Best Day**: the most experience a hero has earned in one day.

Each hero is shown with their BBS's name, and color codes are removed from
names. The door works fully without any of this: leave it off and players
still get the This-BBS list and the Hall of Fame.

RDQ3 1.0's InterBBS leftovers are gone; there is nothing to set up in a mailer
and no netmail involved.

## Turn it on

From the door's folder, once:

    ./rdq3 -hub enroll "Your BBS Name"        (Windows: rdq3.exe -hub enroll "Your BBS Name")

Use the same 1-20 character BBS name you use everywhere else. This registers
your BBS with the hub and saves a private credential in `hub/sync.json`
(Linux: readable only by you). Never publish or share that file.

- **Already enrolled for PUMPKO, ANetRACE or ANetCHESS?** The hub won't enroll
  the same BBS name twice. Copy that game's `hub/sync.json` into RDQ3's `hub/`
  folder and change `"game"` to `"rdq3"`; the same identity works for every
  game.
- **Turn it off:** delete `hub/sync.json`. Nothing is sent without it.

## How scores travel

When a hero leaves the game (or drops carrier, or slays the Red Dragon) the
door appends their scores to `data/interbbs-outbox.tsv`, but only when they've
changed. Each time a caller enters and leaves the door, `rdq3 -hub sync` runs in
the background: it sends anything new, signed with your credential, and
downloads fresh boards. A checkpoint (`data/interbbs-sync.cursor`) only moves
on once the hub has accepted a score, so a dropped connection or a hub outage
just means the next sync sends it, and nothing is counted twice. You can also
run `rdq3 -hub sync` from cron or the Windows Task Scheduler, and the Admin
Center has a "sync now" option.

**Requirements.** Linux and Raspberry Pi: `curl` (for HTTPS, using the
system's certificate store). FreeBSD: `pkg install curl`. macOS: nothing extra
(`curl` is included). Windows: nothing extra (it uses WinHTTP;
Windows 7 needs TLS 1.2 enabled and current root certificates).

**Diagnostics:** `rdq3 -hub sync` prints what happened; `rdq3 -hub test` only
refreshes the boards (sends nothing). Background syncs print nowhere, so the
result of the last one is kept in `data/interbbs-sync.log`.

The outbox, checkpoint and board files use the same names and formats as
PUMPKO's, so the hub's own tools work on them. RDQ3's two boards travel as the
hub's "story" (Hero Points) and "daily" (Best Day) boards, under the game name
`rdq3`.
