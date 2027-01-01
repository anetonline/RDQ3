#!/usr/bin/env python3
"""Calls the door over a socket, the way a BBS does, and plays it.

    tests/play.py rdq3                plain ANSI, HD in every cell size, sound,
                                      hang-ups in a fight and in the mail
    tests/play.py --monkey SECONDS rdq3    random keys, random heroes, on two
                                      nodes (best with -fsanitize=address)

HD is tested by answering the way SyncTERM 2.0 does, and by checking that
every picture drawn exists and fits.  Anything before the program is run as a
prefix: tests/play.py arch -x86_64 ./rdq3"""
import fnmatch, atexit, base64, os, random, re, select, shutil, socket, struct, subprocess, sys, tempfile, threading, time

APC, ST = b"\x1b_SyncTERM:", b"\x1b\\"
REV, VER = (b"1;333", b"RGTERM v1.17 (Linux)") if os.environ.get("PLAY_AS") == "rgterm" else (b"1;332", b"SyncTERM 1.10a") if os.environ.get("PLAY_AS") == "1.10" else (b"2;0", b"SyncTERM 2.0")      # who answers
FIELDS = ("flags cls level exp gold bank gems hp max_hp str def agi weapon armor potions elixirs bombs keys day fights_left "
          "pvp_left jousts_left skill_left master_tried wrestled revives_today champ_tried death_day floor deepest bosses companion "
          "companion_day guild_id").split()


def hero(home, i=0, **set_):
    """reads (and changes) a hero in the player file"""
    path = os.path.join(home, "data", "players.dat")
    b = bytearray(open(path, "rb").read())
    size = struct.unpack_from("<I", b, 12)[0]
    at = 16 + i * size + 80
    for k, v in set_.items():
        struct.pack_into("<I", b, at + 4 * FIELDS.index(k), v)
    if set_:
        open(path, "wb").write(b)
    return {k: struct.unpack_from("<I", b, at + 4 * n)[0] for n, k in enumerate(FIELDS)}


class Call:
    def __init__(self, cmd, home, hd=None, files=None, user="Tester", node=1, deep=""):
        self.cwd = home
        self.hd, self.raw, self.new, self.held, self.draws, self.sounds = hd, b"", b"", b"", 0, 0
        self.files = {} if files is None else files           # name -> (width, height), as SyncTERM's cache
        self.sent = set()
        lis = socket.create_server(("127.0.0.1", 0))
        self.s = socket.create_connection(lis.getsockname())
        door, _ = lis.accept()
        lis.close()
        drop = "n%d/%sdoor32.sys" % (node, deep)
        os.makedirs(os.path.dirname(os.path.join(home, drop)), exist_ok=True)
        with open(os.path.join(home, drop), "w") as f:
            f.write("2\n%d\n38400\nTEST\n1\n%s\n%s\n100\n120\n1\n%d\n" % (door.fileno(), user, user, node))
        self.p = subprocess.Popen(cmd + ["-D", drop], cwd=self.cwd, pass_fds=(door.fileno(),),
                                  stderr=open(os.path.join(home, "stderr.txt"), "ab"),
                                  env=os.environ)
        door.close()

    def answer(self, d):
        """what SyncTERM 2.0 (or, without hd, a plain ANSI terminal) replies"""
        self.held += d
        out = b""
        while True:
            m = re.search(rb"\x1b\[([<>=?]?)([0-9;]*)([a-zA-Z])|\x1b_(.*?)\x1b\\", self.held, re.S)
            a = self.held.find(b"\x1b_")
            if a >= 0 and (not m or a < m.start()):
                self.held = self.held[a:]             # an APC still arriving
                break
            if not m:
                self.held = self.held[-40:]
                break
            pre, arg, end, apc = m.groups()
            self.held = self.held[m.end():]
            if end == b"n" and arg == b"6":
                out += b"\x1b[1;1R"
            elif not self.hd:
                continue
            elif end == b"c" and pre == b"":
                out += b"\x1b[=67;84;101;114;109;%sc" % REV
            elif end == b"c" and pre == b"<":
                out += b"\x1b[<0;1;2;3;4;6;7c"
            elif end == b"n" and pre == b"=" and arg == b"3":
                out += b"\x1b[=3;%d;%dn" % (self.hd[1], self.hd[0])
            elif end == b"t" and arg == b"16":
                if VER != b"SyncTERM 1.10a":               # it has no answer to this one
                    out += b"\x1b[6;%d;%dt" % (self.hd[1], self.hd[0])
            elif apc and apc.startswith(b"SyncTERM:"):
                part = apc.split(b";")
                if apc == b"SyncTERM:VER":
                    out += APC + b"VER;" + VER + ST
                elif apc == b"SyncTERM:Q;JXL":
                    out += b"\x1b[=1;1-n"
                elif part[0] == b"SyncTERM:C" and part[1] == b"L":
                    have = [n for n in self.files if fnmatch.fnmatchcase(n.decode(), part[2].decode())]
                    out += APC + b"C;L\n" + b"".join(n + b"\tx\n" for n in have) + ST
                elif part[0] == b"SyncTERM:C" and part[1] == b"S":
                    self.sent.add(part[2])
                    head = base64.b64decode(part[3][:64])
                    m = re.match(rb"P[46]\n(\d+) (\d+)\n", head)
                    self.files[part[2]] = tuple(map(int, m.groups())) if m else None
                elif part[0] == b"SyncTERM:C" and part[1] == b"DrawPPM":
                    self.draw(part[2:])
                elif part[0] == b"SyncTERM:C" and part[1] == b"LoadPPM":
                    if part[-1] not in self.files:
                        self.fail("loads a picture it never sent: %s" % part[-1])
                elif apc == b"SyncTERM:Q;midi":
                    out += b"\x1b[=7;102;1n"
                elif apc == b"SyncTERM:Q;libsndfile":
                    out += b"\x1b[=7;100;1n"
                elif part[0] == b"SyncTERM:A" and part[1] == b"Load":
                    self.sounds += 1
                    if part[-1] not in self.files:
                        self.fail("loads a sound it never sent: %s" % part[-1])
        if out:
            self.s.sendall(out)

    def draw(self, part):
        """every picture must come from inside its file and land inside the scene"""
        self.draws += 1
        v = dict(p.split(b"=", 1) for p in part if b"=" in p)
        n = {k: int(x) for k, x in v.items() if k != b"MFILE"}
        size, mask = self.files.get(part[-1]), self.files.get(v[b"MFILE"])
        if not size or size != mask:
            self.fail("draws from %s with %s: %s, %s" % (part[-1], v[b"MFILE"], size, mask))
        sx, sy, w, h, dx, dy = (n[k] for k in (b"SX", b"SY", b"SW", b"SH", b"DX", b"DY"))
        if min(sx, sy, dx, dy) < 0 or w < 1 or h < 1 or sx + w > size[0] or sy + h > size[1] \
                or dx + w > 80 * self.hd[0] or dy + h > 14 * self.hd[1]:
            self.fail("outside the picture or the scene: %s of %s" % (n, size))

    def until(self, want, secs, what):
        """read until want (a regex on the text, or a function) is there"""
        end = time.time() + secs
        while time.time() < end:
            if select.select([self.s], [], [], 0.1)[0]:
                try:
                    d = self.s.recv(65536)
                except OSError:
                    d = b""
                if not d:
                    self.fail("%s: the door hung up" % what)
                self.raw += d
                self.new += d
                self.answer(d)
            if want() if callable(want) else re.search(want, self.text()):
                print("  ok:", what, flush=True)
                return
        self.fail("%s: not within %d seconds" % (what, secs))

    def pump(self, secs):
        """listen (and answer) for a while"""
        end = time.time() + secs
        self.until(lambda: time.time() > end, secs + 60, "the title")

    def text(self):
        t = re.sub(rb"\x1b_.*?\x1b\\", b"", self.new, flags=re.S)
        return re.sub(r"\s+", " ", re.sub(rb"\x1b\[[0-9;?=<>]*[A-Za-z]", b" ", t).decode("cp437"))

    def row(self, row, col, n):
        """n characters of the screen, from everything sent so far"""
        scr, y, x = {}, 1, 1
        for m in re.finditer(rb"\x1b_.*?\x1b\\|\x1b\[([0-9;?=<>]*)([A-Za-z])|[^\x1b]", self.raw, re.S):
            arg, end = m.groups()
            if end == b"H":
                p = (arg.split(b";") + [b""])[:2]
                y, x = int(p[0] or 1), int(p[1] or 1)
            elif end == b"C":
                x += int(arg or 1)
            elif end == b"J":
                scr = {}
            elif end is None and m.group() == b"\r":
                x = 1
            elif end is None and m.group() == b"\n":
                y += 1
            elif end is None and len(m.group()) == 1 and m.group() >= b" ":
                scr[y, x] = m.group().decode("cp437")
                x += 1
                if x > 80:
                    y, x = y + 1, 1
        return "".join(scr.get((row, col + i), " ") for i in range(n))

    def key(self, k):
        self.new = b""
        self.s.sendall(k)

    def fail(self, why):
        print("FAILED:", why, "| program:", self.p.poll(), "\n last text:", self.text()[-1500:], flush=True)
        self.p.kill()
        sys.exit(1)

    def hang_up(self):
        self.s.close()
        try:
            rc = self.p.wait(20)
        except subprocess.TimeoutExpired:
            self.fail("still running 20 seconds after the caller hung up")
        if rc < 0:
            self.fail("killed by signal %d after the caller hung up" % -rc)
        print("  ok: ends after a hang-up, exit code", rc, flush=True)


STRONG = dict(level=12, max_hp=900, hp=900, str=170, weapon=11, armor=11, potions=6, elixirs=1, bombs=5, skill_left=7, fights_left=150)
STRONG["def"] = 70


def new_home(cfg=""):
    home = tempfile.mkdtemp(prefix="rdq3-play-")
    atexit.register(shutil.rmtree, home, ignore_errors=True)
    if hasattr(os, "mkdir"):
        os.mkdir(os.path.join(home, "cfg"))
    open(os.path.join(home, "cfg", "rdq3.cfg"), "w").write("daily_turns=200\n" + cfg)
    return home


def join(cmd, home, name=b"Tester", user="Tester", **kw):
    """a new hero, as far as the town"""
    c = Call(cmd, home, user=user, **kw)
    c.pump(3)
    c.key(b" ")
    c.until("press a key", 15, "a new caller")
    c.key(b" ")
    c.until("hero's name", 15, "what to call them")
    c.key(name + b"\r")
    c.until("Is that right", 10, "a name")
    c.key(b"Y")
    c.until("emale", 10, "male or female")
    c.key(b"F")
    c.until("Your calling", 10, "a calling")
    c.key(b"1")
    c.until("Walk this path", 10, "warrior")
    c.key(b"Y")
    c.until("press a key", 10, "advice")
    c.key(b" ")
    c.until("Your choice", 10, "town")
    return c


def back(cmd, home, **kw):
    c = Call(cmd, home, **kw)
    c.pump(3)
    c.key(b" ")
    c.until("Your choice|Read them now", 15, "back in town")
    return c


def fight(c):
    """into the dungeon and at something"""
    c.key(b"D")
    c.until("press a key|Your choice", 10, "the dungeon")
    if "press a key" in c.text():
        c.key(b" ")
        c.until("Your choice", 10, "the way down")
    c.key(b"D")
    c.until("attacks!.*ttack.*un", 60, "a fight")


def checks(cmd):
    print("plain ANSI")
    home = new_home()
    c = join(cmd, home)
    fight(c)
    c.key(b"A")
    c.until("You hit|dodge|defeated", 10, "a blow")
    if b"\x1b_" in c.raw or b"\x1b[<" in c.raw:
        c.fail("sent SyncTERM codes to a plain terminal")
    c.hang_up()
    print("hanging up in a fight")
    hero(home, hp=1, gold=1000, level=1, floor=3, agi=0, fights_left=50, potions=0, flags=0)
    c = back(cmd, home)
    fight(c)
    c.hang_up()
    h = hero(home)
    if not h["flags"] & 1 or h["gold"] != 500:
        sys.exit("FAILED: hanging up at 1 hit point should kill: %s" % h)
    print("  ok: dead, and half the gold gone")
    print("hanging up in the mail")
    box = os.path.join(home, "data", "mail")
    os.makedirs(box, exist_ok=True)
    open(os.path.join(box, "tester.txt"), "w").write("".join("Bob\tLetter %d\n" % i for i in range(12)))
    hero(home, flags=0, hp=30)
    c = back(cmd, home)
    c.key(b"Y")
    c.until("Letter 4", 10, "the first letters")
    c.hang_up()
    if len(open(os.path.join(box, "tester.txt")).readlines()) != 12:
        sys.exit("FAILED: letters lost")
    print("  ok: all 12 letters still there")
    c = back(cmd, home)
    c.key(b"Y")
    for i in (5, 10, 12):
        c.until("press a key", 10, "letters up to %d" % i)
        if i < 12:
            c.key(b" ")
    open(os.path.join(box, "tester.txt"), "a").write("Bob\tLate letter\n")
    c.key(b" ")
    c.until("Your choice", 10, "town")
    if open(os.path.join(box, "tester.txt")).read() != "Bob\tLate letter\n":
        sys.exit("FAILED: the letters read should go, the late one stay")
    print("  ok: read letters gone, the late one kept")
    c.hang_up()
    for mode in "reborn", "lock":
        print("hanging up on the victory page, win_mode=%s" % mode)
        h2 = new_home("win_mode=%s\n" % mode)
        c = join(cmd, h2)
        c.key(b"X")
        time.sleep(1)
        c.hang_up()
        hero(h2, level=12, exp=5000, gold=9000, bank=70000, hp=60000, max_hp=60000, agi=250, fights_left=50, flags=0, **{"str": 60000})
        c = back(cmd, h2, user="Tester")
        c.key(b"L")
        for _ in range(4):
            c.pump(1.5)
            if "Challenge the Red" in c.text():
                break
            c.key(b" ")
        c.key(b"C")
        c.until("Are you ready", 10, "at the cave")
        c.key(b"Y")
        c.until("press a key", 15, "the dragon wakes")
        c.key(b" ")
        c.until("ttack", 30, "the fight")
        c.key(b"A")
        c.until("Achievement unlocked|crashes to the earth|Dragon is dead", 30, "the dragon falls")
        c.hang_up()
        h, won = hero(h2), os.path.join(h2, "data")
        fame = [f for f in os.listdir(won) if "fame" in f or "hof" in f]
        lines = sum(len(open(os.path.join(won, f)).readlines()) for f in fame)
        if lines != 1:
            sys.exit("FAILED: one line in the Hall of Fame, not %d: %s" % (lines, os.listdir(won)))
        if mode == "reborn" and (h["level"], h["bank"], h["str"]) != (1, 0, 12):
            sys.exit("FAILED: the winner kept the old hero: %s" % h)
        if mode == "lock" and "winner.txt" not in os.listdir(won):
            sys.exit("FAILED: the game isn't over: %s" % os.listdir(won))
        print("  ok: won once, and it counts in full")
    print("a long path to DOOR32.SYS")
    c = back(cmd, home, deep="d" * 70 + "/")
    c.hang_up()
    for cell in ((8, 16), (9, 16), (8, 14), (8, 8)):
        print("HD, %dx%d characters" % cell)
        hero(home, **STRONG, flags=0, floor=19, bosses=0)
        c = back(cmd, home, hd=cell)
        if b"Read them now" in c.new:
            c.key(b"N")
        c.key(b"D")
        c.until("press a key", 10, "the dungeon")
        c.key(b" ")
        c.until("Your choice", 10, "floor 19")
        c.key(b"D")
        c.until("press a key", 10, "a boss")
        c.key(b" ")
        c.until("attacks!.*ttack.*un", 60, "a fight")
        for k in (b"B", b"S", b"A"):
            if "press a key" in c.text():
                break
            c.key(k)
            c.until("ttack.*un|press a key", 20, "a blow")
        c.until(lambda: c.draws > 40, 30, "pictures drawn, all of them inside the scene")
        if any(n.endswith(b".mid") for n in c.sent) == (VER == b"SyncTERM 1.10a"):    # 1.10 has no MIDI
            c.fail("music sent to a SyncTERM 1.10" if VER == b"SyncTERM 1.10a" else "no music")
        if not c.sounds:
            c.fail("no sound effects")
        c.hang_up()
    print("all passed")


def monkey(cmd, secs):
    """two callers pressing anything"""
    home, end, rnd, files = new_home("win_mode=reborn\n"), time.time() + secs, random.Random(), {}
    seed = rnd.randrange(10**6)
    rnd.seed(seed)
    print("seed", seed)
    for i in range(2):
        join(cmd, home, name=b"Monkey %d" % i, user="M%d" % i, node=i + 1).hang_up()
    calls = keys = draws = 0
    while time.time() < end:
        i = rnd.randrange(2)
        s = dict(STRONG, cls=rnd.randrange(3), flags=rnd.choice((0, 8)), floor=rnd.randrange(20), bosses=rnd.choice((0, 15)), gems=20,
                 companion=rnd.randrange(5), companion_day=99999, pvp_left=3, jousts_left=3, master_tried=0, champ_tried=0, keys=3,
                 gold=rnd.choice((0, 10**5, 10**9)), exp=rnd.choice((0, 10**8)))
        s["level"] = rnd.randrange(1, 13)
        s["hp"] = rnd.choice((5, 100, 900))
        hero(home, i, **s)
        c = Call(cmd, home, hd=rnd.choice((None, (8, 16), (9, 16), (8, 14), (8, 8))), files=files, user="M%d" % i, node=i + 1)
        stop = time.time() + rnd.uniform(3, 45)
        place = rnd.choice(b"FDLTWHBIRJGAQMVYO")
        while time.time() < stop and c.p.poll() is None:
            r = select.select([c.s], [], [], 0.02)[0]
            try:
                if r:
                    d = c.s.recv(65536)
                    if not d:
                        break
                    c.raw = (c.raw + d)[-20000:]
                    c.answer(d)
                elif len(c.held) < 100:
                    k = rnd.choice(b"  \r\rAAAASBPEDDLLLCWRY12345HMQNK") if rnd.random() < .95 else rnd.choice((place, 27, 8, 0, 255, 200))
                    c.s.sendall(bytes([k]))
                    keys += 1
            except OSError:
                break
        c.s.close()
        try:
            rc = c.p.wait(60)
        except subprocess.TimeoutExpired:
            c.fail("still running a minute after the call")
        err = open(os.path.join(home, "stderr.txt"), errors="replace").read()
        if rc not in (0, 1) or "Sanitizer" in err or "runtime error" in err:      # 1: we hung up
            c.fail("exit code %s (seed %d)\n%s" % (rc, seed, err[-6000:]))
        calls += 1
        draws += c.draws
    print("%d calls, %d keys, %d pictures: no trouble" % (calls, keys, draws))


args = sys.argv[1:]
secs = float(args[1]) if args[:1] == ["--monkey"] else 0
cmd = args[2:] if secs else args
if not cmd:
    sys.exit(__doc__)
cmd[-1] = os.path.abspath(cmd[-1])
if secs:
    monkey(cmd, secs)
else:
    checks(cmd)
