#!/usr/bin/env bash
set -euo pipefail

# Packages one archive per platform from the 6 shippable build-*/
# directories. Run from the repo root after building whichever
# targets you want packaged -- a target whose build-*/ directory
# doesn't exist is skipped, not an error, so this also works for a
# partial release.

VER="${1:-rdq3_v2.1.3}"
RELROOT="release/$VER"
rm -rf "$RELROOT"
mkdir -p "$RELROOT"

declare -A STRIP_FOR=( [linux-x64-static]=strip [linux-arm64-pi]=aarch64-linux-gnu-strip [win64]=x86_64-w64-mingw32-strip [win32]=i686-w64-mingw32-strip )

package_platform() {
    local platform="$1" builddir="$2" gamebin="$3" archive_ext="$4"
    if [ ! -f "$builddir/$gamebin" ]; then
        echo "Skipping $platform (no $builddir/$gamebin)"
        return
    fi
    local pkgname="${VER}_${platform}"
    local pkgdir="$RELROOT/$pkgname"
    mkdir -p "$pkgdir/cfg" "$pkgdir/docs"

    # no data/ and no hub/: player files and hub credentials never ship
    cp -f "$builddir/$gamebin" "$pkgdir/"
    if command -v "${STRIP_FOR[$platform]:-}" >/dev/null 2>&1; then "${STRIP_FOR[$platform]}" "$pkgdir/$gamebin"; fi
    cp -f cfg/rdq3.cfg.example "$pkgdir/cfg/"
    cp -f docs/*.md "$pkgdir/docs/" 2>/dev/null || true
    cp -f third_party/OpenDoors/LICENSE "$pkgdir/docs/OPENDOORS-LICENSE.txt"
    cp -f LICENSE install-xtrn.ini "$pkgdir/"
    # Per-platform FILE_ID.DIZ so a file-area listing shows which OS/
    # architecture this specific archive is for, not just the
    # filename -- falls back to the generic one if a platform-specific
    # variant doesn't exist. Placed both inside the package folder
    # (for anyone browsing the extracted files) AND at the true root
    # of the archive itself, since some BBS auto-file-tagging scanners
    # only look for FILE_ID.DIZ unnested at the top of the archive.
    local diz="FILE_ID.DIZ.$platform"
    [ -f "$diz" ] || diz="FILE_ID.DIZ"
    cp -f "$diz" "$pkgdir/FILE_ID.DIZ" 2>/dev/null || true
    cp -f "$diz" "$RELROOT/FILE_ID.DIZ" 2>/dev/null || true

    ( cd "$RELROOT" && case "$archive_ext" in
        tar.gz) tar -czf "$pkgname.tar.gz" "$pkgname" "FILE_ID.DIZ" ;;
        zip) zip -qr "$pkgname.zip" "$pkgname" "FILE_ID.DIZ" ;;
      esac )
    echo "Packaged $RELROOT/$pkgname.$archive_ext"
}

package_platform "linux-x64-static" "build-static" "rdq3" "tar.gz"
package_platform "linux-arm64-pi"   "build-pi"     "rdq3" "tar.gz"
package_platform "win64"            "build-win"    "rdq3.exe" "zip"
package_platform "win32"            "build-win32"  "rdq3.exe" "zip"
# These two are built and played by GitHub (.github/workflows/build.yml), and
# arrive stripped (the macOS one signed).  See docs/BUILDING.md.
package_platform "freebsd-x64"      "build-freebsd" "rdq3" "tar.gz"
package_platform "macos"            "build-macos"   "rdq3" "tar.gz"

rm -f "$RELROOT/FILE_ID.DIZ"
echo "Release archives prepared under $RELROOT/"

# source: everything needed to build, nothing generated, no player data or hub keys
BASE="${VER}_source"
STAGE="$(mktemp -d)"
ln -s "$PWD" "$STAGE/$BASE"
( cd "$STAGE" && zip -qr "$OLDPWD/$RELROOT/${VER}_source.zip" "$BASE" \
    -x "$BASE/build*" "*/__pycache__/*" "$BASE/from-pc/*" "$BASE/release/*" "*/.git/*" "$BASE/third_party/OpenDoors/build/*" \
       "$BASE/hub/*" "$BASE/data/*" "$BASE/cfg/rdq3.cfg" "$BASE/*.dat" "$BASE/*.log" )
rm -rf "$STAGE"
echo "Packaged $RELROOT/${VER}_source.zip"
