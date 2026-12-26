#!/usr/bin/env python3
"""RDQ3 soundtrack: seven original pieces, written as notation here and
turned into Standard MIDI Files (format 1) embedded in src/music_data.c.
SyncTERM 2.0 plays them through its MIDI synth, looping each track.

    python3 tools/make_music.py          (rewrites src/music_data.c)
    python3 tools/make_music.py --mid D  (also writes the .mid files to D, to listen)

Notation: "D5/2" = note D octave 5 for 2 eighths; "r/2" a rest; chords are
lists. Octave 4 starts at middle C (MIDI 60).  Every bar is checked to add up
to eight eighths."""
import sys, os


PPQ = 96
EIGHTH = PPQ // 2
NOTES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def pitch(n):
    base = NOTES[n[0]]
    i = 1
    while n[i] in '#b':
        base += 1 if n[i] == '#' else -1
        i += 1
    return 12 * (int(n[i:]) + 1) + base


def parse(seq):
    """'D5/2 E5/1 r/1 [D4,F#4,A4]/8' -> [(pitches, eighths)]"""
    out = []
    for tok in seq.split():
        what, dur = tok.split('/')
        if what == 'r':
            out.append(([], float(dur)))
        elif what.startswith('['):
            out.append(([pitch(p) for p in what[1:-1].split(',')], float(dur)))
        else:
            out.append(([pitch(what)], float(dur)))
    return out


def vlq(v):
    b = [v & 0x7F]
    v >>= 7
    while v:
        b.insert(0, (v & 0x7F) | 0x80)
        v >>= 7
    return bytes(b)


def track(events):
    """events: (tick, priority, bytes) -> MTrk chunk"""
    events.sort(key=lambda e: (e[0], e[1]))
    data, now = b'', 0
    for t, _, ev in events:
        data += vlq(t - now) + ev
        now = t
    data += vlq(0) + b'\xff\x2f\x00'
    return b'MTrk' + len(data).to_bytes(4, 'big') + data


def voice(seq, ch, program, vel, gate=0.9, repeat=1):
    ev = [(0, 0, bytes([0xC0 | ch, program]))]
    t = 0
    for _ in range(repeat):
        for ps, d in parse(seq):
            length = int(d * EIGHTH)
            for p in ps:
                ev.append((t, 2, bytes([0x90 | ch, p, vel])))
                ev.append((t + max(1, int(length * gate)), 1, bytes([0x80 | ch, p, 0])))
            t += length
    return ev, t


def drums(pattern, bars, vel=90):
    """pattern: {note: 'x...x...'} one char per sixteenth, 16 per bar"""
    ev, s = [], PPQ // 4
    for bar in range(bars):
        for note, pat in pattern.items():
            for i, c in enumerate(pat):
                if c in 'xX':
                    t = (bar * 16 + i) * s
                    v = vel if c == 'x' else min(127, vel + 25)
                    ev.append((t, 2, bytes([0x99, note, v])))
                    ev.append((t + s // 2, 1, bytes([0x89, note, 0])))
    return ev


def song(bpm, parts, length):
    tempo = int(60_000_000 / bpm)
    head = [(0, 0, b'\xff\x51\x03' + tempo.to_bytes(3, 'big')), (0, 0, b'\xff\x58\x04\x04\x02\x18\x08')]
    chunks = [track(head)] + [track(p) for p in parts]
    # a silent marker at the very end so every loop is exactly `length` long
    chunks.append(track([(length, 0, b'\xff\x06\x03end')]))
    return b'MThd' + (6).to_bytes(4, 'big') + (1).to_bytes(2, 'big') + len(chunks).to_bytes(2, 'big') + PPQ.to_bytes(2, 'big') + b''.join(chunks)


def arps(chords, pattern):
    """each chord (list of note names) spread as eighths by index pattern"""
    out = []
    for ch in chords:
        for i in pattern:
            out.append(ch[i] + '/1')
    return ' '.join(out)



def bars(seq, n):
    """check a line adds up to n bars of 8 eighths"""
    total = sum(d for _, d in parse(seq))
    if abs(total - n * 8) > 1e-6: sys.exit('a part is %g eighths long, not %d' % (total, n * 8))
    return seq


def chord_line(chords, pattern):
    """a chord per bar, played in the rhythm `pattern` ('x/1 x/1 r/1 ...')"""
    out = []
    for c in chords:
        out.append(' '.join(('[%s]/%s' % (c, d)) if w == 'x' else 'r/%s' % d for w, d in (t.split('/') for t in pattern.split())))
    return ' '.join(out)


def bassline(roots, pattern):
    """per bar: each step is 'r' (root), 'o' (octave up), 'f' (fifth) or '-' (rest), an eighth each"""
    up = lambda n, k: n[:-1] + str(int(n[-1]) + k)
    fifth = {'C': 'G', 'D': 'A', 'E': 'B', 'F': 'C', 'G': 'D', 'A': 'E', 'B': 'F#'}
    out = []
    for r in roots:
        name = r[:-1]; octv = int(r[-1])
        f = fifth[name[0]] + ('b' if name.endswith('b') and name[0] != 'B' else '')
        f = {'Bb': 'F', 'Ab': 'Eb', 'Db': 'Ab', 'Eb': 'Bb'}.get(name, f)
        if name == 'B': f = 'F#'
        fo = octv + (1 if 'CDEFGAB'.index(f[0]) < 'CDEFGAB'.index(name[0]) else 0)
        for s in pattern:
            out.append({'r': r + '/1', 'o': up(r, 1) + '/1', 'f': '%s%d/1' % (f, fo), '-': 'r/1'}[s])
    return ' '.join(out)


def pads(chords): return bars(' '.join('[%s]/8' % c for c in chords), len(chords))
def roots(chords, down=1):
    out = []
    for c in chords: n = c.split(',')[0]; out.append(n[:-1] + str(int(n[-1]) - down))
    return out
def timp(notes, pattern): return ' '.join((n + '/1') if s == 'x' else 'r/1' for n in notes for s in pattern)


# ---------------------------------------------------------------- title
# "The Red Dragon Wakes" -- D minor, 92 bpm, 16 bars.  Horn over low strings,
# choir and timpani.
def title():
    ch = ['D3,A3,D4,F4', 'Bb2,F3,Bb3,D4', 'C3,G3,C4,E4', 'D3,A3,D4,F4', 'G2,D3,G3,Bb3', 'D3,A3,D4,F4', 'Bb2,F3,Bb3,D4', 'A2,E3,A3,C#4',
          'D3,A3,D4,F4', 'F3,C4,F4,A4', 'C3,G3,C4,E4', 'G2,D3,G3,Bb3', 'Bb2,F3,Bb3,D4', 'C3,G3,C4,E4', 'A2,E3,A3,C#4', 'D3,A3,D4,F4']
    mel = bars('D4/3 A4/1 A4/4 '      'G4/1 F4/1 D4/2 F4/4 '  'E4/2 G4/2 C5/3 Bb4/1 ' 'A4/6 r/2 '
               'Bb4/3 A4/1 G4/2 D4/2 ' 'F4/3 E4/1 D4/4 '      'D4/2 F4/2 Bb4/3 A4/1 ' 'A4/4 C#5/4 '
               'D5/3 E5/1 F5/4 '      'C5/3 D5/1 A4/4 '       'G4/2 C5/2 E5/3 D5/1 '  'D5/4 Bb4/4 '
               'F5/3 D5/1 Bb4/2 D5/2 ' 'E5/3 C5/1 G4/2 C5/2 ' 'C#5/2 E5/2 A5/3 G5/1 ' 'D5/8', 16)
    dr = {49: 'x...............', 41: 'x.....x.x.......', 45: '............x.x.'}
    return song(92, [voice(mel, 0, 60, 96, .95)[0], voice(pads(ch), 1, 48, 62, 1.)[0], voice(pads(ch), 2, 52, 50, 1.)[0],
                     voice(bars(bassline(roots(ch), 'r---r-r-'), 16), 3, 43, 88, .9)[0], voice(bars(timp(roots(ch), 'x-----xx'), 16), 4, 47, 84, .8)[0], drums(dr, 16, 48)], 16 * 8 * EIGHTH), 16, 92


# ---------------------------------------------------------------- town
# "Town Square" -- G mixolydian, 108 bpm, 16 bars.  Recorder, lute, a drone.
def town():
    c = {'G': ['G3', 'B3', 'D4', 'G4'], 'F': ['F3', 'A3', 'C4', 'F4'], 'C': ['C3', 'G3', 'C4', 'E4'], 'D': ['D3', 'A3', 'D4', 'F#4'], 'Em': ['E3', 'G3', 'B3', 'E4']}
    prog = ['G', 'F', 'C', 'G', 'G', 'F', 'C', 'D', 'Em', 'C', 'G', 'D', 'Em', 'C', 'F', 'G']
    mel = bars('D5/2 G5/1 A5/1 B5/2 G5/2 ' 'A5/2 F5/1 G5/1 A5/4 ' 'G5/1 E5/1 C5/2 E5/2 G5/2 ' 'D5/6 r/2 '
               'D5/2 G5/1 A5/1 B5/2 D6/2 ' 'C6/2 A5/1 F5/1 A5/4 ' 'G5/1 A5/1 G5/1 E5/1 C5/2 E5/2 ' 'F#5/2 D5/2 A5/4 '
               'B5/2 G5/1 E5/1 B5/2 G5/2 ' 'C6/2 G5/1 E5/1 G5/4 ' 'B5/1 A5/1 G5/2 D5/2 G5/2 ' 'A5/3 F#5/1 D5/4 '
               'G5/1 F#5/1 E5/2 B5/2 G5/2 ' 'E5/2 G5/2 C6/3 B5/1 ' 'A5/1 G5/1 F5/2 C5/2 F5/2 ' 'G5/6 r/2', 16)
    return song(108, [voice(mel, 0, 74, 78, .85)[0], voice(bars(arps([c[k] for k in prog], [0, 2, 3, 2, 1, 2, 3, 2]), 16), 1, 24, 62, .95)[0],
                      voice(bars(bassline([c[k][0][:-1] + '2' for k in prog], 'r---f---'), 16), 2, 32, 74, .9)[0], voice(bars('[G2,D3]/8 ' * 16, 16), 3, 109, 24, 1.)[0],
                      drums({54: '....x.......x...', 41: 'x.....x.x.......'}, 16, 40)], 16 * 8 * EIGHTH), 16, 108


# ---------------------------------------------------------------- tavern
# "The Rusty Flagon" -- D major, 138 bpm, 16 bars.  A fiddle reel.
def tavern():
    c = {'D': 'D3,A3,D4,F#4', 'G': 'G3,B3,D4', 'A': 'A3,C#4,E4', 'Bm': 'B3,D4,F#4', 'Em': 'E3,B3,E4,G4'}
    prog = ['D', 'D', 'G', 'A', 'D', 'D', 'G', 'D', 'Bm', 'G', 'D', 'A', 'Bm', 'G', 'A', 'D']
    mel = bars('D5/1 F#5/1 A5/1 F#5/1 D6/1 A5/1 F#5/1 A5/1 ' 'B5/1 A5/1 F#5/1 D5/1 E5/2 F#5/2 ' 'G5/1 B5/1 A5/1 G5/1 F#5/1 G5/1 E5/1 D5/1 ' 'C#5/1 E5/1 A5/1 G5/1 E5/4 '
               'D5/1 F#5/1 A5/1 F#5/1 D6/1 A5/1 F#5/1 A5/1 ' 'B5/1 D6/1 A5/1 F#5/1 D5/2 F#5/2 ' 'G5/1 F#5/1 G5/1 B5/1 A5/1 G5/1 E5/1 C#5/1 ' 'D5/2 D5/1 E5/1 D5/4 '
               'B5/2 F#5/1 B5/1 D6/1 C#6/1 B5/1 A5/1 ' 'G5/2 D5/1 G5/1 B5/1 A5/1 G5/1 F#5/1 ' 'F#5/1 A5/1 D6/1 A5/1 F#5/2 D5/2 ' 'E5/1 F#5/1 E5/1 C#5/1 A4/4 '
               'B5/2 F#5/1 B5/1 D6/1 C#6/1 B5/1 A5/1 ' 'G5/1 A5/1 B5/1 D6/1 B5/1 G5/1 E5/1 G5/1 ' 'A5/1 G5/1 E5/1 C#5/1 E5/1 G5/1 F#5/1 E5/1 ' 'D5/2 F#5/2 D5/4', 16)
    b = {'D': 'D2', 'G': 'G2', 'A': 'A2', 'Bm': 'B2', 'Em': 'E2'}
    return song(138, [voice(mel, 0, 110, 82, .8)[0], voice(bars(chord_line([c[k] for k in prog], 'r/1 x/1 r/1 x/1 r/1 x/1 r/1 x/1'), 16), 1, 25, 60, .5)[0], voice(bars(bassline([b[k] for k in prog], 'r-f-r-f-'), 16), 2, 32, 84, .7)[0],
                      drums({36: 'x.......x.......', 54: '..x...x...x...x.', 39: '....x.......x...'}, 16, 46)], 16 * 8 * EIGHTH), 16, 138


# ---------------------------------------------------------------- forest
# "Under the Dark Boughs" -- A dorian, 76 bpm, 16 bars.  Harp and flute.
def forest():
    c = {'Am': ['A2', 'E3', 'A3', 'C4', 'E4'], 'D': ['D3', 'A3', 'D4', 'F#4', 'A4'], 'G': ['G2', 'D3', 'G3', 'B3', 'D4'], 'Em': ['E3', 'B3', 'E4', 'G4', 'B4'], 'F': ['F2', 'C3', 'F3', 'A3', 'C4']}
    prog = ['Am', 'Am', 'D', 'Am', 'G', 'Em', 'D', 'Am', 'F', 'G', 'Am', 'Em', 'F', 'G', 'D', 'Am']
    mel = bars('r/2 E5/2 A5/4 ' 'G5/2 E5/1 D5/1 E5/4 ' 'F#5/3 E5/1 D5/4 ' 'E5/6 r/2 ' 'r/2 D5/2 G5/3 A5/1 ' 'B5/3 A5/1 G5/4 ' 'F#5/2 A5/2 D5/4 ' 'E5/6 r/2 '
               'C6/4 A5/2 F5/2 ' 'B5/3 A5/1 G5/4 ' 'A5/2 E5/2 C5/4 ' 'B4/6 r/2 ' 'r/2 C5/2 F5/2 A5/2 ' 'G5/3 F#5/1 D5/4 ' 'F#5/2 E5/1 D5/1 A4/4 ' 'A4/8', 16)
    return song(76, [voice(mel, 0, 73, 66, .95)[0], voice(bars(arps([c[k] for k in prog], [0, 1, 2, 3, 4, 3, 2, 1]), 16), 1, 46, 56, 1.)[0], voice(bars(' '.join('[%s]/8' % ','.join(c[k][:3]) for k in prog), 16), 2, 89, 38, 1.)[0]], 16 * 8 * EIGHTH), 16, 76


# ---------------------------------------------------------------- dungeon
# "Water in the Dark" -- C# minor shades, 66 bpm, 12 bars.  Drones, bells.
def dungeon():
    low = ['C#2,G#2', 'C#2,G#2', 'D2,A2', 'C#2,G#2', 'A1,E2', 'A1,E2', 'G#1,D#2', 'G#1,D#2', 'F#1,C#2', 'A1,E2', 'D2,A2', 'C#2,G#2']
    mel = bars('r/4 G#5/4 ' 'r/2 E5/1 r/1 C#5/4 ' 'r/3 A5/1 F#5/4 ' 'r/8 ' 'r/4 C#6/1 B5/3 ' 'r/2 A5/2 E5/4 ' 'r/4 D#5/2 C5/2 ' 'r/8 ' 'r/2 F#5/2 A5/4 ' 'r/3 G#5/1 E5/4 ' 'r/4 F5/2 D5/2 ' 'C#5/8', 12)
    vc = bars('C#3/8 ' 'E3/6 D#3/2 ' 'D3/8 ' 'C#3/8 ' 'A2/4 C#3/4 ' 'E3/8 ' 'D#3/4 C3/4 ' 'C3/8 ' 'A2/4 C#3/4 ' 'E3/4 C#3/4 ' 'F3/4 D3/4 ' 'C#3/8', 12)
    return song(66, [voice(mel, 0, 14, 48, 1.)[0], voice(pads(low), 1, 95, 60, 1.)[0], voice(vc, 2, 42, 58, 1.)[0], drums({41: 'x...............', 76: '..........x..x..'}, 12, 26)], 12 * 8 * EIGHTH), 12, 66


# ---------------------------------------------------------------- battle
# "Steel and Claw" -- D minor, 152 bpm, 16 bars.  Driving strings and brass.
def battle():
    r = ['D2', 'D2', 'Bb1', 'C2', 'D2', 'D2', 'G1', 'A1', 'Bb1', 'C2', 'D2', 'F2', 'G2', 'Bb1', 'A1', 'A1']; third = {'D2': 'D3,A3,D4', 'Bb1': 'Bb2,F3,Bb3', 'C2': 'C3,G3,C4', 'G1': 'G2,D3,G3', 'A1': 'A2,E3,A3', 'F2': 'F2,C3,F3', 'G2': 'G2,D3,G3'}
    mel = bars('D5/3 E5/1 F5/2 D5/2 ' 'A5/3 G5/1 F5/2 E5/2 ' 'D5/2 F5/2 Bb5/4 ' 'G5/3 F5/1 E5/4 ' 'D5/1 E5/1 F5/1 G5/1 A5/2 D5/2 ' 'D6/3 C6/1 A5/4 ' 'Bb5/2 A5/2 G5/2 D5/2 ' 'E5/2 G5/2 C#5/4 '
               'F5/3 G5/1 F5/2 D5/2 ' 'G5/3 A5/1 G5/2 E5/2 ' 'A5/2 D6/2 F6/3 E6/1 ' 'C6/2 A5/2 F5/4 ' 'D6/2 Bb5/2 G5/2 Bb5/2 ' 'F5/2 Bb5/2 D6/4 ' 'C#6/3 D6/1 E6/2 C#6/2 ' 'A5/6 r/2', 16)
    return song(152, [voice(mel, 0, 61, 90, .85)[0], voice(bars(chord_line([third[x] for x in r], 'x/1 x/1 x/1 r/1 x/1 x/1 r/1 x/1'), 16), 1, 48, 74, .55)[0], voice(bars(bassline(r, 'rrorrror'), 16), 2, 43, 96, .6)[0],
                      drums({36: 'x...x.x.x...x.x.', 38: '....x.......x..x', 41: 'x..x..x.x..x..x.', 49: 'x...............'}, 16, 72)], 16 * 8 * EIGHTH), 16, 152


# ---------------------------------------------------------------- dragon
# "The Red Dragon" -- C minor, 126 bpm, 16 bars.  Choir, low brass, timpani.
def dragon():
    ch = ['C3,G3,C4,Eb4', 'C3,G3,C4,Eb4', 'Ab2,Eb3,Ab3,C4', 'G2,D3,G3,B3', 'C3,G3,C4,Eb4', 'F3,C4,F4', 'Db3,Ab3,Db4,F4', 'G2,D3,G3,B3',
          'Ab2,Eb3,Ab3,C4', 'Bb2,F3,Bb3,D4', 'C3,G3,C4,Eb4', 'C3,G3,C4,Eb4', 'F3,C4,F4', 'Db3,Ab3,Db4,F4', 'G2,D3,G3,B3', 'C3,G3,C4,Eb4']
    mel = bars('C4/3 D4/1 Eb4/4 ' 'G4/3 F4/1 Eb4/2 D4/2 ' 'C4/2 Eb4/2 Ab4/4 ' 'G4/6 B3/2 ' 'C4/1 D4/1 Eb4/1 F4/1 G4/4 ' 'Ab4/3 G4/1 F4/4 ' 'F4/2 Ab4/2 Db5/4 ' 'D5/4 B4/4 '
               'C5/3 Bb4/1 Ab4/4 ' 'D5/3 C5/1 Bb4/4 ' 'Eb5/2 D5/2 C5/2 G4/2 ' 'C5/3 D5/1 Eb5/4 ' 'F5/3 Eb5/1 C5/4 ' 'F5/2 Db5/2 Ab4/4 ' 'G4/2 B4/2 D5/2 F5/2 ' 'C5/8', 16)
    rt = roots(ch)
    return song(126, [voice(mel, 0, 57, 100, .9)[0], voice(pads(ch), 1, 52, 74, 1.)[0], voice(bars(bassline(rt, 'rr-rrr-r'), 16), 2, 43, 100, .6)[0], voice(bars(timp(rt, 'x--xx-xx'), 16), 3, 47, 98, .8)[0], voice(bars(chord_line(ch, 'x/1 r/2 x/1 r/2 x/1 r/1'), 16), 4, 61, 70, .5)[0],
                      drums({36: 'x.......x.......', 49: 'x...............', 41: 'x.....x.x.....x.', 38: '........x.....xx'}, 16, 76)], 16 * 8 * EIGHTH), 16, 126


def main():
    import hashlib
    songs = []
    for f in (title, town, tavern, forest, dungeon, battle, dragon):        # in the order of MUS_* in src/snd.h
        d, n, bpm = f()
        # the name carries a hash of the notes: SyncTERM keeps the file in its
        # cache for the BBS, and a changed tune must not be mistaken for the old one
        songs.append(('MUSIC_' + f.__name__.upper(), 'rdq3-%s-%s.mid' % (f.__name__, hashlib.sha256(d).hexdigest()[:8]), d, n * 4 * 60000 // bpm))
    here = os.path.dirname(os.path.abspath(__file__))
    out = ['/* Generated by tools/make_music.py -- do not edit.  Original compositions',
           ' * for RDQ3 (Standard MIDI Files, format 1). */', '#include "music.h"', '']
    for sym, name, data, ms in songs:
        out.append('static const unsigned char %s[%d] = {' % (sym, len(data)))
        for i in range(0, len(data), 16):
            out.append('    ' + ','.join('0x%02x' % b for b in data[i:i + 16]) + ',')
        out.append('};')
    out.append('')
    out.append('static const MusicTrack TRACKS[] = {')
    for sym, name, data, ms in songs:
        out.append('    { "%s", %s, sizeof %s, %d },' % (name, sym, sym, ms))
    out.append('};')
    out.append('')
    out.append('const MusicTrack *music_track(int track)')
    out.append('{')
    out.append('    if (track < 1 || track > (int)(sizeof TRACKS / sizeof TRACKS[0])) return 0;')
    out.append('    return &TRACKS[track - 1];')
    out.append('}')
    with open(os.path.join(here, '..', 'src', 'music_data.c'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    if '--mid' in sys.argv:
        d = sys.argv[sys.argv.index('--mid') + 1]
        os.makedirs(d, exist_ok=True)
        for sym, name, data, ms in songs:
            open(os.path.join(d, name), 'wb').write(data)
    for sym, name, data, ms in songs:
        print(name, len(data), 'bytes', ms, 'ms')


if __name__ == '__main__':
    main()
