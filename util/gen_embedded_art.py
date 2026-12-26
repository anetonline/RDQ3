#!/usr/bin/env python3
"""Converts art-src/*.ans into src/embedded_art_data.c.

Run this after editing any file under art-src/ and re-build. The
game itself never reads art-src/ at runtime -- everything is
embedded directly into the binary (see include/embedded_art.h).
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART_SRC = os.path.join(ROOT, "art-src")
OUT = os.path.join(ROOT, "src", "embedded_art_data.c")

# topic name -> source filename under art-src/
TOPICS = {
    "intro": "intro.ans",
    "main": "main.ans",
    "equipment": "weapon.ans",
    "achievements": "achievements.ans",
    "bank": "bank.ans",
    "boss": "boss.ans",
    "dragons": "dragons.ans",
    "dungeon": "dungeon.ans",
    "guilds": "guilds.ans",
    "hunt": "hunt.ans",
    "inn": "inn.ans",
    "joust": "joust.ans",
    "pvp": "pvp.ans",
    "train": "train.ans",
    "world": "world.ans",
    "tavern": "tavern.ans",
    "casino": "casino.ans",
    "itemshop": "itemshop.ans",
    "chargen": "chargen.ans",
    "cemetery": "cemetery.ans",
    "victory": "victory.ans",
}


def ready(data):
    """the art as the game sends it: no SAUCE record, and a line end wherever
    the artist's editor counted on the terminal to wrap after 80 columns (the
    game turns wrapping off, see show_art() in src/ui.c)"""
    data = data.split(b"\x1a")[0]
    out, col = b"", 0
    for m in re.finditer(rb"\x1b\[[0-9;?]*[A-Za-z]|\r?\n|.", data, re.S):
        t = m.group()
        if t[:1] == b"\x1b":
            if t[-1:] == b"C":
                col += int(t[2:-1] or 1)
            elif t[-1:] == b"H":
                col = 0
        elif t[-1:] == b"\n":
            col = 0
        else:
            if col == 80:
                out, col = out + b"\r\n", 0
            col += 1
        out += t
    return out


def c_ident(topic):
    return "art_" + "".join(ch if ch.isalnum() else "_" for ch in topic)


def main():
    missing = []
    entries = []
    lines = []
    lines.append('#include "../include/embedded_art.h"')
    lines.append("")

    for topic, fname in sorted(TOPICS.items()):
        path = os.path.join(ART_SRC, fname)
        if not os.path.exists(path):
            missing.append(fname)
            continue
        data = ready(open(path, "rb").read())
        ident = c_ident(topic)
        lines.append(f"static const unsigned char {ident}[] = {{")
        for i in range(0, len(data), 20):
            chunk = data[i:i + 20]
            lines.append("    " + ",".join(str(b) for b in chunk) + ",")
        lines.append("};")
        lines.append("")
        entries.append((topic, ident, len(data)))

    lines.append("const RDQ3EmbeddedArt g_rdq3_embedded_art[] = {")
    for topic, ident, length in entries:
        lines.append(f'    {{"{topic}", {ident}, {length}}},')
    lines.append("};")
    lines.append("")
    lines.append(
        f"const int g_rdq3_embedded_art_count = {len(entries)};"
    )
    lines.append("")

    if missing:
        print("WARNING: missing source files, skipped:", missing)

    with open(OUT, "w") as f:
        f.write("\n".join(lines))
    print(f"Wrote {OUT} with {len(entries)} embedded screens"
          f" ({sum(e[2] for e in entries)} bytes total).")


if __name__ == "__main__":
    main()
