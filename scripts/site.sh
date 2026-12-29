#!/usr/bin/env bash
# Puts the web page together in _site/ (after scripts/build.sh): web/, the game's files and the Ardens web
# player, served from the same place. Same origin: the page's pad and buttons send the player key presses,
# and the player loads the game from here, not through its proxy (api.combee.net).
#   bash scripts/site.sh [version]    (version: in the game's file name; default: the commit, or "dev")
# Then e.g.: cd _site && python3 -m http.server
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
SITE="$ROOT/_site"
VERSION="${1:-$(git -C "$ROOT" rev-parse --short=8 HEAD 2>/dev/null || echo dev)}"

# Pinned: a new one is a deliberate change (check the patch below still applies).
ARDENS_VERSION="v0.25.16"
ARDENS_SHA256="9a55728f0382da110cef9b864c73ebf3ae9a22214227ee029f8fe525042a9a42"
ARDENS_ZIP="$BUILD/tools/Ardens_web_wasm-$ARDENS_VERSION.zip"

if [ ! -f "$BUILD/DiamondMine.arduboy" ]; then
  echo "error: build/DiamondMine.arduboy is missing: run scripts/build.sh first." >&2
  exit 1
fi

mkdir -p "$BUILD/tools"
if [ ! -f "$ARDENS_ZIP" ]; then
  echo "== Downloading the Ardens web player $ARDENS_VERSION =="
  curl -fsSL -o "$ARDENS_ZIP.part" "https://github.com/tiberiusbrown/Ardens/releases/download/$ARDENS_VERSION/Ardens_web_wasm.zip"
  mv "$ARDENS_ZIP.part" "$ARDENS_ZIP"
fi
if command -v sha256sum >/dev/null 2>&1; then SUM="$(sha256sum "$ARDENS_ZIP")"; else SUM="$(shasum -a 256 "$ARDENS_ZIP")"; fi
if [ "${SUM%% *}" != "$ARDENS_SHA256" ]; then
  echo "error: $ARDENS_ZIP is not the pinned release (sha256 ${SUM%% *})." >&2
  exit 1
fi

rm -rf "$SITE"
mkdir -p "$SITE"
cp -R "$ROOT/web/." "$SITE/"
unzip -q -o "$ARDENS_ZIP" player.html ArdensPlayer.js ArdensPlayer.wasm -d "$SITE"

# The player fetches ?file=<url> through api.combee.net; here it takes the file from this site.
python3 - "$SITE/player.html" <<'EOF'
import sys
p = sys.argv[1]
s = open(p, encoding="utf-8").read()
old = "const fetchURL = 'https://api.combee.net/arduboyGet?url=' + fname;"
if s.count(old) != 1:
    sys.exit("error: player.html has changed: its fetch is not where the patch expects it")
open(p, "w", encoding="utf-8").write(s.replace(old, "const fetchURL = decodeURIComponent(fname);"))
EOF

cp "$BUILD/DiamondMine.arduboy" "$BUILD/DiamondMine.hex" "$BUILD/DiamondMine-FXC-Mini.hex" "$SITE/"
cp "$BUILD/fxdata.bin" "$SITE/DiamondMine-fxdata.bin"
# For the player: a new file name for every build, so no cache keeps an old one.
cp "$BUILD/DiamondMine.arduboy" "$SITE/DiamondMine-$VERSION.arduboy"
python3 - "$SITE/index.html" "$VERSION" <<'EOF'
import sys
p, v = sys.argv[1], sys.argv[2]
s = open(p, encoding="utf-8").read()
open(p, "w", encoding="utf-8").write(s.replace("__VERSION__", v))
EOF

echo "== Done: $SITE (game DiamondMine-$VERSION.arduboy) =="
