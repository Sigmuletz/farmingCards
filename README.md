# Farming Cards

A card battler with a farming theme and growing crops. It is written in C with
[raylib](https://www.raylib.com/) 6.0 and runs in a web page.

The first farming loop is playable. Fighting is not designed yet.

## How to play

Your cards are fanned out in a hand below the 16x16 field. Point at a card to
raise it, then drag it onto the field. The game runs in real time.

1. **Soil** takes 1 second to apply.
2. **Wheat seed**, **corn seed** or **apple seed** goes on soil. You start with 3
   wheat and 3 corn seeds. Click the **market** to buy an apple seed for 15 coins.
3. **Water** takes 1 second to apply. Then wheat and corn mature in 10
   seconds, and an apple tree in 30. You can also water soil before the seed goes
   in, and the water waits for it.
4. **Sun** is optional and goes on a planted crop. It makes crops on that plot
   grow twice as fast, and stays for 3 crops. The number next to the small sun
   shows how many are left.
5. Click a ripe crop to harvest it, or hold the button and sweep over several.
   You get 1 wheat or corn and 1 seed, with a 33% chance of 2 seeds and a 15%
   chance of 3. An apple tree gives 2 to 5 apples and 1 or 2 seeds, and is gone
   after the harvest.
6. The soil stays for the next crop. Drag the **shovel** onto empty soil to
   remove it, together with any water and sun on it.
7. Drag spare seeds and crops onto the **discard pile** for coins. The left
   half takes one card and the right half takes all of them. Wheat and corn give
   2 coins each and their seeds give 1. Apples give 3 and apple seeds give 5. Your last seed of each crop always stays.
8. Every seed and every harvested crop is a card in your hand. The hand sorts
   itself by type. You can hold as many cards as you like, but they get squeezed
   together until they are hard to pick out. Let go of a card over the hand to
   put it back.
9. Drag a **warehouse** from the shop onto 2 empty squares, side by side, to take
   up to 50 crops out of your hand. It costs 10 corn and 10 coins and takes 10
   seconds to build. It can't be removed. Drag crops from the **Stored** box to discard
   them.
10. Tools cost 10 coins each. Click one to buy it, and click it again to turn it
    off or on. While it is on, one action covers a 2x2 block of plots:
    - **Watering can**: a water card waters 4 plots.
    - **Hoe**: a seed card plants 4 seeds, and uses 4.
    - **Sickle**: a click harvests 4 plots.

    Plots in the block that can't be used are skipped. A tool lasts for 20 plots,
    and only the plots it works on count. **Buy** on a tool you own adds 20 more.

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

To put the game online, upload `index.html`, `index.js` and `index.wasm` from
`build/web` to any static web host.

## Build for desktop

This is handy for debugging. It needs a C compiler instead of Emscripten.

```
cmake --preset desktop
cmake --build --preset desktop
```

The desktop build has no admin panel. It also builds the tests for the farm
rules, which you run with `ctest --test-dir build/desktop -C Release`.

## Layout

- `src/farm.c`: the farm rules
- `src/history.c`: samples of the farm over time, for the graphs
- `src/settings.c`: every timing and value
- `src/main.c`: drawing and input
- `web/shell.html`: the web page around the game, with the admin panel
- `tests/test_farm.c`: tests for the farm rules
- `CMakeLists.txt`, `CMakePresets.json`: the build setup

raylib function reference: [cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html)
