# Diamond Mine for Arduboy FX

![The title screen](screenshots/title.png)

A small factory game about a very long plot of land, for the [Arduboy FX](https://www.arduboy.com/).
A demake of [Diamond Mine for CHGame](https://github.com/devchew/diamond-mine): the same game, the same
plot, prices and contracts, on a 128×64 black-and-white screen.

**[Play it in your browser](https://devchew.github.io/diamond-mine-arduboy/)** or
**[download the latest release](https://github.com/devchew/diamond-mine-arduboy/releases/latest)**

## The game

You are an engineer and you have just bought a plot of land: narrow, but very, very long. You can only afford its
first few metres, and the diamonds lie at its far end.

Put drills on ore, lay belts to the loading bay, and it sells everything it gets. Spend the money on more machines,
faster belts and the next rows of land, and dig your way down to the diamonds. Selling the first one wins the game.

| | |
|:---:|:---:|
| ![A mine: drills, belts, a splitter, a crusher, a smelter](screenshots/gameplay.png) | ![The shop](screenshots/shop.png) |
| The mine on the left, the panel on the right | The shop, with the menu below it |

- **Drills** mine the ore under them: coal, iron, copper, silver and diamonds.
- **Belts** carry it to one of the three ramps of the loading bay, top right.
- **Smelters** turn ore into bars, which are worth much more.
- **Crushers** prepare silver ore, which cannot be smelted as it is.
- **Splitters** share one belt out to the left and the right.
- **Contracts** pay a bonus for a delivery, and finishing them unlocks more in the shop.
- **Dynamite** clears the rocks that block your land. The shop sells it late in the game.

The panel shows your money, the tool A uses (and how many are left), the contract with a progress bar, and what is
under the cursor. The mine keeps working while you are in the shop.

![A message](screenshots/dialog.png)

## Controls

The Arduboy has no START or SELECT, so B doubles as a modifier: tapped, it turns; held, it picks or opens the shop.

| Button | In the game | In the shop and menu | In a message |
|---|---|---|---|
| D-pad | move the cursor (left and right go round the plot) | choose | |
| A | build, remove or blast with the tool | buy / pick | next / OK |
| hold A + D-pad | lay a line of belts, or remove along the way | | |
| B (tap) | turn the machine under the cursor; on empty ground, the next tool | close | |
| hold B + left / right | pick the tool: belt, splitter, drill, smelter, crusher, dynamite, remove | | |
| hold B (½ s) | open the shop and menu | | |

Up and down repeat faster the longer they are held. In the browser: arrows, `Z` for A, `X` for B, or the
console's pad and buttons.

## Shop and menu

One screen. The shop rows come first: belt, splitter, drill, smelter, crusher, dynamite, faster belts, land. They
open with the first $25; until then they say `??? OPENS AT $25`, and a machine not unlocked yet says `??? LOCKED`.
A `-` before the price: too dear for now. Under them, the menu:

- **Save game** saves at once. The game also saves itself when you close the shop, and once a minute while something changes.
- **Alt mode** shows what the machines are doing: a progress bar, and a dot when the output is stuck.
- **Swap A/B** swaps the two buttons everywhere.
- **Sound** turns all sound on or off, **Music** only the tune.
- **New game** starts over. Press A twice to confirm.

## Building

`bash scripts/build.sh` builds everything into `build/`:

| File | What it is |
|---|---|
| `build/DiamondMine.hex` | the program for the Arduboy FX (FX chip select on SDA, PORTD1) |
| `build/DiamondMine-FXC-Mini.hex` | the program for the Arduboy FX-C and the Arduboy Mini (FX chip select on HWB, PORTE2: `-DCART_CS_HWB`, as their boards in the homemade package build it) |
| `build/fxdata.bin` | the FX data (pictures, texts) with the save area after it, for an emulator or the FX tools |
| `build/DiamondMine.arduboy` | everything in one package for Ardens, the uploaders and flash carts: a binary for each device (`ArduboyFX`, `ArduboyFXC`, `ArduboyMini`) with `fxdata-data.bin`, `fxdata-save.bin` and `cart.png`, the title screen as the cart image. Players that run one binary take the first, the FX one |

It needs:

- **arduino-cli**, on `PATH` or the copy inside Arduino IDE 2.x;
- **Python 3 with Pillow** (`pip install pillow`), **curl** and **zip**.

The first run installs the Arduino AVR core, Arduboy2 and ATMlib, and downloads ArduboyFX and `fxdata-build.py`
(Mr.Blinky's Arduboy-Python-Utilities) at pinned commits into `build/tools/`. It then turns
`DiamondMine/fxdata/fxdata.txt` and its PNGs into `DiamondMine/fxdata/fxdata.h` and the FX data, compiles the sketch
twice for `arduino:avr:leonardo` (FX, and FX-C / Mini) and packs the `.arduboy`. The size reports are in `build/compile.log` and `build/compile-hwb.log`: the game
uses about 26 KB of the 28 KB of flash and 2.2 KB of the 2.5 KB of RAM.

`fxdata.h` is generated: open the sketch in the Arduino IDE only after one build.

### Where things are

```
DiamondMine/DiamondMine.ino, config.h   the main loop, screen layout, buttons, FPS
DiamondMine/src/game     items, money, contracts, story, shop prices, save, sound
DiamondMine/src/map      the plot and the land bought, scrolling
DiamondMine/src/entities the machines: drill, belt, splitter, smelter / crusher, ramp
DiamondMine/src/ui       controls, cursor and panel, messages and toasts, shop and menu, title
DiamondMine/src/audio    the tune (ATMlib format) and ATMlib's options
DiamondMine/fxdata       fxdata.txt and the PNGs: edit them in any image editor
```

Pictures: white is lit, black is dark, transparent is left as it is. A picture with no transparent pixel is stored
without a mask (see the comment in `fxdata.txt`). Texts are in `fxdata.txt` too, in capitals (the 3×5 font has no small
letters); a message is its title, then at most 5 lines of 29 characters, a toast one line of 23.

## Running it in VS Code

Install the recommended extension, **Arduboy Emulator** (`devchew.arduboy-emulator`); `arduboy.ini` points it at
`build/DiamondMine.hex`. Build with **Cmd/Ctrl+Shift+B** (the task runs `scripts/build.sh`) and open the emulator.

The extension loads the hex only, without the FX data. Drag `build/fxdata.bin` onto the emulator window once: Ardens
keeps the FX data when it loads a new hex for a program that uses the FX chip, so after that each build reloads
by itself. Without the FX data the game shows a black screen and lights the LED red.

Or open `build/DiamondMine.arduboy` in [Ardens](https://github.com/tiberiusbrown/Ardens) (desktop or the
[web player](https://tiberiusbrown.github.io/Ardens/player.html)): it carries everything.

## Releases and the web page

Two GitHub Actions workflows build the game with `scripts/build.sh`:

- **Release game** (`.github/workflows/release.yml`): after a push to `master` that changes `DiamondMine/` or
  `scripts/build.sh`, or by hand, it publishes release `v1.0.<run>` with `DiamondMine-<tag>.hex`, `DiamondMine-<tag>-FXC-Mini.hex`,
  `DiamondMine-<tag>-fxdata.bin` and `DiamondMine-<tag>.arduboy`.
- **Deploy game to Pages** (`.github/workflows/page.yml`): after every push to `master`, or by hand, it deploys
  the site made by `scripts/site.sh`: `web/`, the game files and the Ardens web player (a pinned release, checked
  by its SHA-256), all from the same place. The player loads the game from the site, and the page's pad and A / B
  buttons send it key presses. To try it locally: `bash scripts/build.sh && bash scripts/site.sh`, then
  `cd _site && python3 -m http.server` and open http://localhost:8000.
  In the repository's **Settings → Pages**, set **Source** to **GitHub Actions** once.

## How it differs from the original

The gameplay is the original's: the same items, prices, machines, contracts, story, plot, land prices and win.
What changed is what the Arduboy needed:

- **Screen.** Cells of 12 px instead of 16: the plot's 8 columns take 96 px on the left, scrolling up and down
  with the cursor; the 32 px panel on the right takes the place of the hotbar, the top bar and the info box. A 3×5
  font in capitals. Messages open in a box over the mine; the shop and menu share one screen.
- **Buttons.** B is also the modifier, standing in for SELECT and START (see Controls). The Controls, Shop and
  Dynamite messages say so, for either way round of Swap A/B.
- **Memory.** The machines live in the map's cells (4 bytes a cell) instead of a list of 20-byte entities, and the
  plot comes from flash with a bit a blown-up rock, so it all fits in 2.5 KB of RAM. Pictures, texts and the save are
  in the FX flash.
- **Speed.** The original ran its logic at 60 frames a second and drew at 30. Here everything runs at 30 with the
  speeds doubled, so the timings are the same in seconds and a full mine still keeps up with the music.
- **Sound.** The original tune, unchanged, played by ATMlib (its channel 2 is a saw instead of a triangle); the
  sound effects are the original's, written straight to ATMlib's oscillators.
- **LED.** A contract done and the win blink the RGB LED green.

## Credits

- Game and the original: [devchew/diamond-mine](https://github.com/devchew/diamond-mine).
- The look (pictures, the 3×5 font, the screens' layout) and the web page's design come from an earlier
  Arduboy demake of the game, made from its `feature/story-mvp` branch.
- [Arduboy2](https://github.com/MLXXXp/Arduboy2) (BSD-3-Clause) and [ArduboyFX](https://github.com/MrBlinky/ArduboyFX)
  (CC0) by Mr.Blinky, who also wrote `fxdata-build.py`.
- [ATMlib](https://t-arg.github.io/ATMlib) by TEAM a.r.g. (BSD-3-Clause).
- [Ardens](https://github.com/tiberiusbrown/Ardens) by Peter Brown (MIT), the emulator in the browser and in VS Code.
