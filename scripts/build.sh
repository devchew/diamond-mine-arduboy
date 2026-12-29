#!/usr/bin/env bash
# Builds Diamond Mine for the Arduboy FX:
#   DiamondMine/fxdata/fxdata.txt -> fxdata.h + the FX data (fxdata-build.py)
#   the sketch                   -> build/DiamondMine.hex (arduino-cli)
#   both                          -> build/DiamondMine.arduboy (for Ardens and the Arduboy tools)
# Needs arduino-cli (on PATH or from Arduino IDE 2.x), Python 3 with Pillow, curl and zip.
# The first run downloads the AVR core, the libraries and fxdata-build.py; the next ones only build.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH="$ROOT/DiamondMine"
FXDATA="$SKETCH/fxdata"
BUILD="$ROOT/build"
TOOLS="$BUILD/tools"

FQBN="arduino:avr:leonardo"
# Pinned versions: a new one is a deliberate change.
ARDUBOY2_VERSION="6.0.0"
ATMLIB_VERSION="2.2.2"
ARDUBOYFX_COMMIT="4d0270dd415ce459d3f79305a9733e9f73c05bf9"     # MrBlinky/ArduboyFX
PY_UTILS_COMMIT="455c71d444ae0d12e328f39d01b10c6112152296"      # MrBlinky/Arduboy-Python-Utilities

# arduino-cli: PATH first, then the copy bundled with Arduino IDE 2.x.
ARDUINO_CLI=""
if command -v arduino-cli >/dev/null 2>&1; then
  ARDUINO_CLI="arduino-cli"
else
  for c in \
    "/c/Program Files/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" \
    "/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"; do
    if [ -x "$c" ]; then ARDUINO_CLI="$c"; break; fi
  done
fi
if [ -z "$ARDUINO_CLI" ]; then
  echo "error: arduino-cli not found. Install Arduino IDE 2.x or put arduino-cli on PATH." >&2
  exit 1
fi

PYTHON="$(command -v python3 || command -v python || true)"
if [ -z "$PYTHON" ] || ! "$PYTHON" -c "import PIL" >/dev/null 2>&1; then
  echo "error: Python 3 with Pillow is needed (pip install pillow)." >&2
  exit 1
fi

mkdir -p "$TOOLS"

# ---- toolchain: the AVR core and the libraries, once ----
if ! "$ARDUINO_CLI" core list 2>/dev/null | grep -q '^arduino:avr '; then
  echo "== Installing the Arduino AVR core =="
  "$ARDUINO_CLI" core update-index
  "$ARDUINO_CLI" core install arduino:avr
fi
LIBS="$("$ARDUINO_CLI" lib list 2>/dev/null || true)"
if ! grep -q "^Arduboy2 *$ARDUBOY2_VERSION" <<<"$LIBS" || ! grep -q "^ATMlib *$ATMLIB_VERSION" <<<"$LIBS"; then
  echo "== Installing Arduboy2 $ARDUBOY2_VERSION and ATMlib $ATMLIB_VERSION =="
  "$ARDUINO_CLI" lib update-index
  "$ARDUINO_CLI" lib install "Arduboy2@$ARDUBOY2_VERSION" "ATMlib@$ATMLIB_VERSION"
fi
# ArduboyFX is not in the Library Manager: a pinned copy from GitHub, given to the compiler with --library.
FXLIB="$TOOLS/ArduboyFX-$ARDUBOYFX_COMMIT"
if [ ! -f "$FXLIB/src/ArduboyFX.h" ]; then
  echo "== Downloading ArduboyFX =="
  curl -fsSL "https://github.com/MrBlinky/ArduboyFX/archive/$ARDUBOYFX_COMMIT.tar.gz" | tar xz -C "$TOOLS"
fi
FXBUILD="$TOOLS/fxdata-build-$PY_UTILS_COMMIT.py"
if [ ! -f "$FXBUILD" ]; then
  echo "== Downloading fxdata-build.py =="
  curl -fsSL -o "$FXBUILD" "https://raw.githubusercontent.com/MrBlinky/Arduboy-Python-Utilities/$PY_UTILS_COMMIT/fxdata-build.py"
fi

# ---- FX data: fxdata.h next to the sketch, the data in build/ ----
echo "== Building the FX data =="
"$PYTHON" "$FXBUILD" "$FXDATA/fxdata.txt"
mv "$FXDATA/fxdata.bin" "$BUILD/fxdata.bin"           # data + save area: for the emulator, at the end of the flash
mv "$FXDATA/fxdata-data.bin" "$BUILD/fxdata-data.bin" # the parts on their own, for the .arduboy
mv "$FXDATA/fxdata-save.bin" "$BUILD/fxdata-save.bin"

# ---- the sketch, twice: the FX chip's select pin differs ----
# Arduboy FX: on SDA (PORTD1), the library's default. Arduboy FX-C and Arduboy Mini: on HWB (PORTE2), as
# their boards in MrBlinky's homemade package build it (-DCART_CS_HWB; the two share the pins, only their
# bootloaders differ, and the bootloader sets the pin up). One program for both.
echo "== Compiling for $FQBN (Arduboy FX) =="
"$ARDUINO_CLI" compile --fqbn "$FQBN" --library "$FXLIB" --build-path "$BUILD/sketch" \
  --warnings default "$SKETCH" 2>&1 | tee "$BUILD/compile.log"
cp "$BUILD/sketch/DiamondMine.ino.hex" "$BUILD/DiamondMine.hex"
echo "== Compiling for $FQBN (Arduboy FX-C, Arduboy Mini) =="
"$ARDUINO_CLI" compile --fqbn "$FQBN" --library "$FXLIB" --build-path "$BUILD/sketch-hwb" \
  --build-property "build.extra_flags={build.usb_flags} -DCART_CS_HWB" \
  --warnings default "$SKETCH" 2>&1 | tee "$BUILD/compile-hwb.log"
cp "$BUILD/sketch-hwb/DiamondMine.ino.hex" "$BUILD/DiamondMine-FXC-Mini.hex"

# ---- the .arduboy package: a zip with info.json, the hexes, the FX data and the cart image ----
# A binary for each device; the first is the one players such as Ardens run. cart.png (128x64) is the
# title screen, for the flash cart menus.
PKG="$BUILD/package"
rm -rf "$PKG" "$BUILD/DiamondMine.arduboy"
mkdir -p "$PKG"
cp "$BUILD/DiamondMine.hex" "$BUILD/DiamondMine-FXC-Mini.hex" "$BUILD/fxdata-data.bin" "$BUILD/fxdata-save.bin" "$PKG/"
cp "$FXDATA/title.png" "$PKG/cart.png"
cat >"$PKG/info.json" <<'EOF'
{
  "schemaVersion": 3,
  "title": "Diamond Mine",
  "description": "A small factory game about a very long plot of land: drills, belts, smelters, and diamonds at the far end.",
  "author": "DevChew",
  "version": "1.0",
  "genre": "Strategy",
  "url": "https://github.com/devchew/diamond-mine-arduboy",
  "binaries": [
    {
      "title": "Diamond Mine",
      "filename": "DiamondMine.hex",
      "device": "ArduboyFX",
      "flashdata": "fxdata-data.bin",
      "flashsave": "fxdata-save.bin",
      "cartimage": "cart.png"
    },
    {
      "title": "Diamond Mine",
      "filename": "DiamondMine-FXC-Mini.hex",
      "device": "ArduboyFXC",
      "flashdata": "fxdata-data.bin",
      "flashsave": "fxdata-save.bin",
      "cartimage": "cart.png"
    },
    {
      "title": "Diamond Mine",
      "filename": "DiamondMine-FXC-Mini.hex",
      "device": "ArduboyMini",
      "flashdata": "fxdata-data.bin",
      "flashsave": "fxdata-save.bin",
      "cartimage": "cart.png"
    }
  ]
}
EOF
(cd "$PKG" && zip -qX "$BUILD/DiamondMine.arduboy" info.json DiamondMine.hex DiamondMine-FXC-Mini.hex fxdata-data.bin fxdata-save.bin cart.png)

echo "== Done: build/DiamondMine.hex (FX), build/DiamondMine-FXC-Mini.hex, build/fxdata.bin, build/DiamondMine.arduboy =="
