#!/usr/bin/env bash
# Copies a built RDQ3 into Synchronet's xtrn folder.
#   util/install_synchronet.sh [/sbbs]
# Never touches an existing cfg/rdq3.cfg, data/ or hub/.
set -euo pipefail
cd "$(dirname "$0")/.."

SBBS_ROOT="${1:-/sbbs}"
DOOR_DIR="$SBBS_ROOT/xtrn/rdq3"
BIN=build-static/rdq3
[ -f "$BIN" ] || BIN=build/rdq3
[ -f "$BIN" ] || { echo "Build RDQ3 first (util/build_all.sh)"; exit 1; }

mkdir -p "$DOOR_DIR/cfg" "$DOOR_DIR/docs"
cp -f "$BIN" "$DOOR_DIR/rdq3"
cp -f cfg/rdq3.cfg.example "$DOOR_DIR/cfg/"
[ -f "$DOOR_DIR/cfg/rdq3.cfg" ] || cp cfg/rdq3.cfg.example "$DOOR_DIR/cfg/rdq3.cfg"
cp -f docs/*.md "$DOOR_DIR/docs/"

echo "Installed RDQ3 to $DOOR_DIR"
echo "Edit $DOOR_DIR/cfg/rdq3.cfg (bbs_name, admin_name), then add it in SCFG:"
echo "  Command line:      $DOOR_DIR/rdq3 -D %f"
echo "  Start-up dir:      $DOOR_DIR"
echo "  Native executable: Yes"
