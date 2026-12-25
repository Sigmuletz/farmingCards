# Farming Cards

A card battler with a farming theme and growing crops. It is written in C with
[raylib](https://www.raylib.com/) 6.0 and runs in a web page.

**[Play it in your browser](https://sigmuletz.github.io/farmingCards/)**

The first farming loop is playable. Fighting is not designed yet.

## How to play

Your cards are fanned out in a hand below the board. Point at a card to raise it,
then drag it onto the board. The game runs in real time.

**The board** has no grid. Put cards down anywhere, and drop a card on another one
to stack it. It snaps into place, and every card below keeps peeking out at the
top. Stacks never overlap, so a card dropped too close to one lands beside it.

- Stacks on **soil** are plots, where crops grow. Drag a plot to move all of it.
- **Buildings** stack on each other. They are all built at the same time, and you
  can take a stack of them apart again.
- All other cards make **loose piles** of up to 20 cards, in any mix. Use them to
  tidy up your hand or to prepare a set of cards. Dragging a card takes the ones
  on top of it along. Drop a pile on soil to use what fits, on the discard pile to
  sell it, or on your hand to take it back.

**Farming**

1. **Soil** starts a plot and takes 1 second to apply.
2. Stack a **wheat seed**, **corn seed** or **apple seed** on it. You start with 3
   wheat and 3 corn seeds. Click the **market** to buy an apple seed for 15 coins.
3. Stack **water** on it, which takes 1 second to apply. Then wheat and corn mature
   in 10 seconds, and an apple tree in 30.
4. **Sun** is optional. It makes crops on that plot grow twice as fast, and stays
   for 3 crops. Its card shows how many are left.
5. A plot takes one seed, one water and one sun, in any order. You don't have to
   wait in between: the cards are applied one after the other, from the bottom.
6. Click a ripe crop to harvest it, or hold the button and sweep over several.
   You get 1 wheat or corn and 1 seed, with a 33% chance of 2 seeds and a 15%
   chance of 3. An apple tree gives 2 to 5 apples and 1 or 2 seeds, and is gone
   after the harvest.
7. The soil stays for the next crop. Drag the **shovel** onto a plot without a
   seed to remove it, together with any water and sun on it. If nothing is planted
   for 1 minute, **weeds** grow on the soil and nothing else can go on it. Only the
   shovel clears them. The soil stays, and there is a 50% chance to find a
   **dandelion**.
8. Drag spare seeds and crops onto the **discard pile** for coins. For cards from
   your hand or from storage, the left half takes the ones you drag and the right
   half takes all of that type.
   Wheat and corn give 2 coins each and their seeds give 1. Apples and dandelions
   give 3 and apple seeds give 5. Your last seed of each crop always stays.
9. Every seed and every harvested crop is a card in your hand. The hand sorts
   itself by type. You can hold as many cards as you like, but they get squeezed
   together until they are hard to pick out. Let go of a card over the hand to
   put it back. Hold **Shift** while you drag to take 5 of the same seed or crop.
10. Drag a **warehouse** from the shop onto the board to store up to 50 crops. It
    costs 10 corn and 10 coins. A **seed vault** costs 10 wheat and 10 coins and
    stores up to 50 seeds. Both take 10 seconds to build and can't be removed.
    - Nothing goes in by itself. Drop crops or seeds on the building to store
      them, from your hand or from a pile on the board.
    - **Shift-drag** the building to pull out 5 cards. On its front card you pick
      the crop by its picture. Dragging without Shift moves the building.
    - The boxes in the shop show everything you stored. Drag a crop or seed there
      to pull out 1, or Shift-drag for 5.

    Let go of the cards over your hand, the board or the discard pile. Anywhere
    else they go back into storage.
11. Tools cost 10 coins each. Click one to buy it, and click it again to turn it
    off or on. While it is on, one action covers 4 plots: the one you use it on
    and the 3 nearest others that can take it.
    - **Watering can**: a water card waters 4 plots.
    - **Hoe**: a seed card plants 4 seeds, and uses 4 from your hand.
    - **Sickle**: a click harvests 4 plots.

    A tool lasts for 20 plots, and only the plots it works on count. **Buy** on a
    tool you own adds 20 more. Tools only spread cards that come from your hand.

Space pauses, and 1, 2 and 3 pick normal, fast and super speed. You can place
cards and harvest while paused. Soil, water, sun and shovel cards never run out,
so a new one comes back to your hand each time.

## Tweak the numbers

In the web version, **Admin** opens a panel with every timing and value. Changes
apply right away and are saved in your browser. To change the defaults for
everyone, edit the table in `src/settings.c`. A new row there shows up in the
panel by itself. For testing, a button at the top of the panel adds 50 coins
and 10 of each crop.

**Farm history** in the same panel draws every crop, its seeds and your coins
over game time. Pick what you own, what you gained in total or what you used in
total. **Used** also shows soil, water and sun cards and the plots worked with
each tool. Point at a graph to read the values at that moment. A new farm starts
a new history. It covers the whole game, with less detail the longer you play.

Triangles mark the moments you sold (up) or bought (down) something. Point at one
to see what it was. **Save as a big image** puts every graph and a list of sales
and purchases in one PNG file. On claude.ai that needs the page's `downloads`
capability. Without it, the image shows in the panel instead.

## Change the graphics

Every picture is a PNG file in `assets/sprites`. Replace a file and build again. There
is also a template for drawing them all on one sheet. See
[assets/README.md](assets/README.md).

## Build for the web

You need Git, [CMake](https://cmake.org/) 3.25 or newer,
[Ninja](https://ninja-build.org/), Python 3 and the
[Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html).
The build was tested with Emscripten 7.0.5.

1. Activate Emscripten in your terminal, from the `emsdk` folder:
   - Windows Command Prompt: `emsdk_env.bat`
   - Linux or macOS: `source ./emsdk_env.sh`
2. In this repository, build the game. The first build also downloads raylib.

   ```
   cmake --preset web
   cmake --build --preset web
   ```

3. Start a local web server, then open <http://localhost:8000>. Opening
   `index.html` directly from disk does not work.

   ```
   python -m http.server 8000 -d build/web
   ```

Every push to `main` builds the game and puts it on GitHub Pages, with
`.github/workflows/pages.yml`. In the repository settings, under **Pages**, the
source has to be **GitHub Actions**. To host it somewhere else, upload
`index.html`, `index.js` and `index.wasm` from `build/web` to any static web host.

## Build for desktop

This is handy for debugging. It needs a C compiler instead of Emscripten.

```
cmake --preset desktop
cmake --build --preset desktop
```

The desktop build has no admin panel. It also builds the tests for the farm
rules, which you run with `ctest --test-dir build/desktop -C Release`.

## Layout

- `src/farm.c`: the farm rules, and where stacks fit on the board
- `src/history.c`: samples of the farm over time, for the graphs
- `src/settings.c`: every timing and value
- `src/main.c`: drawing and input
- `src/sprites.c`: loads the pictures
- `assets/sprites`: the pictures
- `tools/sprite_sheet.py`: cuts a sprite sheet into pictures
- `web/shell.html`: the web page around the game, with the admin panel
- `tests/test_farm.c`: tests for the farm rules
- `CMakeLists.txt`, `CMakePresets.json`: the build setup

raylib function reference: [cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html)
