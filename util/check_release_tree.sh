#!/usr/bin/env bash
# Lists what a release needs and whether it's there.
cd "$(dirname "$0")/.."
echo "== RDQ3 release tree check =="
for p in build-static/rdq3 build-pi/rdq3 build-win/rdq3.exe build-win32/rdq3.exe cfg/rdq3.cfg.example \
         docs/INSTALLATION.md docs/PLAYING.md docs/INTERBBS_SETUP.md docs/BUILDING.md README.md FILE_ID.DIZ install-xtrn.ini \
         third_party/OpenDoors/LICENSE util/make_release.sh; do
  if [ -e "$p" ]; then echo "OK  : $p"; else echo "MISS: $p"; fi
done
