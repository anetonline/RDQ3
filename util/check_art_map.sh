#!/usr/bin/env bash
set -euo pipefail

# Checks art-src/ (the embedded-art SOURCE tree -- see
# util/gen_embedded_art.py, which is the authoritative topic->file
# mapping) has every expected screen before you regenerate
# src/embedded_art_data.c. The game itself never reads this
# directory at runtime; everything is embedded in the binary.

echo "Checking RDQ3 embedded-art source files (art-src/)..."
for f in intro.ans main.ans weapon.ans achievements.ans bank.ans \
         boss.ans dragons.ans dungeon.ans guilds.ans hunt.ans \
         inn.ans joust.ans pvp.ans \
         train.ans world.ans tavern.ans casino.ans itemshop.ans \
         chargen.ans cemetery.ans; do
  if [ -f "art-src/$f" ]; then
    echo "OK  : $f"
  else
    echo "MISS: $f"
  fi
done
