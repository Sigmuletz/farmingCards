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

The board is bigger than the view. **Scroll** to zoom in and out at the pointer. Drag
empty grass to move the view, or hold a card at the edge of the view.

- Stacks on **soil** are plots, where crops grow. Drop soil next to soil and it snaps
  into place, with a fence around the whole **field**. Dragging a plot moves its
  field, and **Shift-drag** takes that plot out. Two fields that touch become one.
- **Humans** do the work. Drag one onto a stack to work there.
- **Buildings** stack on each other, and you can take a stack of them apart again.
- All other cards make **loose piles** of up to 20 cards, in any mix. Use them for
  recipes, or to tidy up your hand. Point at a card to see how many you would take.
  Dragging a card takes the ones on top of it
  along. Drop a pile on soil to use what fits, on the discard pile to sell it, or
  on your hand to take it back.

**Start:** 1 human, 1 soil, a well and 5 coins.

**Farming**

1. Put a human on the **well**. The human fetches 10 water, 1 every 3 seconds, and
   then steps aside. Put the human back for more.
2. Drag **soil** onto the board to start a plot. This is the only thing that needs
   no human. Empty soil can go back into your hand.
3. Buy a **wheat seed** or **corn seed** from the market for 1 coin. Stack it on the
   soil with a water, then put a human on top. Each card takes 1 second to apply.
4. Wheat and corn are ripe in 10 seconds, carrots in 15 and trees in 30 to 45.
   Put a human on a ripe plot to harvest it. You get 1 wheat or corn, 2 carrots or
   more from a tree, and at least 1 seed. The soil stays for the next crop.
5. **Sun** is optional. It makes crops on that plot grow twice as fast, for 3 crops.
   **Fertilizer** from a rabbit or cow adds 2 crops to the next harvest of that plot.
6. If nothing is planted for 1 minute, **weeds** grow on the soil. A human clears
   them in 2 seconds, with a 50% chance to find a **dandelion**. A rabbit, or a farmer with a hoe, does it without help.
7. Drag spare seeds and crops onto the **discard pile** for coins. For cards from
   your hand or from storage, the left half takes the ones you drag and the right
   half takes all of that type. If you have nothing left to grow or sell, you get a
   free wheat seed.

**Trees** grow on soil like the other crops, and also give wood.

| Tree | Ripe in | You get |
| --- | --- | --- |
| Apple | 30 seconds | 2 to 5 apples, and a 33% chance of 1 wood |
| Cherry | 45 seconds | 4 to 8 cherries, and a 33% chance of 1 wood |
| Oak, from an acorn | 40 seconds | 2 to 4 wood |

**Flax** is ripe in 20 seconds and gives 1 or 2 fiber.

A human who is done steps aside and waits for you on the board.

**The market** starts with wheat seeds, corn seeds and soil. The first upgrade costs
10 coins and adds carrots, apples and sun. The second costs 25 and adds
tools, cherry seeds, acorns and flax seeds. The third costs 60 and adds cows and horses.

**Recipes.** Pile up the cards on the board, then put a human on the pile.

| Makes | From | What it does |
| --- | --- | --- |
| Straw hat | 10 wheat | Makes a human a farmer |
| Bucket | 5 wood | Keeps 10 water for farmers |
| Warehouse | 10 corn | Stores up to 50 crops |
| Seed vault | 10 wheat, 5 corn | Stores up to 50 seeds |
| Well | 5 wheat, 5 corn | A second place to fetch water |
| House | 10 wheat, 5 apples | Brings 1 more human. Houses stack on each other |
| Mule | 10 dandelions | Carries up to 20 cards to storage |
| Rabbit | 10 carrots | Eats weeds, and turns carrots into fertilizer |
| Mill | 5 wheat, 10 wood | Grinds wheat into flour |
| Stable | 10 wood | An enclosure for 2 cows or horses |
| Bakery | 10 wood, 5 corn | A cook bakes flour into bread |
| Chef's hat | 5 fiber, 3 flour | Makes a human a cook |
| Cloth | 5 fiber | For the hats below. 10 fiber make 2 cloth at once, and so on |
| Work cap | 5 wood, 2 cloth | Makes a human a carpenter |
| Sawmill | 15 wood | A carpenter saws wood into boards |
| Quarry | 5 boards, 5 wood | Humans dig up stone, and miners also coal and iron |
| Miner's hat | 2 cloth, 5 stone | Makes a human a miner |
| Hammer | 5 wood, 5 stone | A miner digs up stone with it, and rarely a jewel |
| Pickaxe | 5 wood, 10 stone | A miner digs up coal and iron with it |
| Mason's hat | 2 cloth, 5 boards | Makes a human a mason |
| Brickyard | 5 boards, 5 stone | A mason makes stone into bricks |
| Smithy | 5 boards, 10 stone | A blacksmith makes iron tools |
| Smith's hat | 2 cloth, 5 iron | Makes a human a blacksmith |

**Tools** are cards. Drop one on a human, who then holds it in the lower part of the
card. A human holds 1 tool, and a farmer 2. Hoes and axes last for 10 uses, hammers and
pickaxes for 30.

- **Hoe**: for a farmer with seeds, who then plants all free soil first and clears weeds
  after that, to plant there too. Without seeds the farmer leaves weeds alone.
- **Axe**: gives 1 extra wood from every apple, cherry or oak tree that this human
  harvests. Other crops don't wear it.
- **Hammer** and **pickaxe**: for a miner in a quarry, see the crafts below. You make them yourself.

**Farmers.** Drop a straw hat on a human to make a farmer, who holds 2 tools. Drop
water and seeds on a farmer to start planting: the farmer plants and waters the
nearest plot, then hops on to the next one. Fertilizer you give a farmer goes on these
plots too. A farmer with nothing to plant or water
harvests what is ripe. Farmers without a hoe leave weeds and dandelions to you.
With one, a farmer plants free soil first, then waters, then clears weeds if there are seeds
left to plant, and harvests last. After 10 seconds
without work, a farmer rides a mule or horse that carries something to storage, also
when it isn't full.

**Carrying.** Every human carries up to 20 cards besides the tools: water,
fertilizer, seeds and crops. Drop them on the human. Put a human with crops on a
warehouse to store them. Mules and horses give nothing to farmers.

**Shaking.** Drag a human, a farmer, an animal or a bucket and shake it, and it drops all its cards
in piles on the board. This also works when it is hungry. Shake a human twice as long, without
a rest, and the tools drop too. A worn tool stays worn. Hats stay on.

**Mules** carry up to 20 crops and seeds. Keep one next to a field, and everything that is
harvested there jumps onto it. A **rope** from the field to a mule or horse shows that it is close
enough, also while you drag it. Without a mule the harvest goes to your hand. A
full mule gets a free human or farmer to ride it to the warehouse and the seed vault, and
back. Put a human on a mule to go earlier. Taking a human off the well or out of
other work is up to you.

**Rabbits** hop to weeds anywhere on the board, eat them in 2 seconds and go back to their
place. After that a rabbit rests for 1 minute before it eats weeds again. Weeds are food for them too, and the dandelions they find go to your hand. Each
time there is a 20% chance that the rabbit drops a fertilizer card next to the plot. They
also turn 1 carrot into 1 fertilizer in 30 seconds, which goes to your hand. A
rabbit keeps up to 5 more carrots and eats them one after the other. Stack fertilizer on
soil at any time before the crop is ripe, and put a human on it. Each plot takes 1 per
harvest.

**A bucket** up to 2 cards away from a well catches the water that is fetched there, up to 10. When a
planted plot needs water and a farmer has none, the farmer hops to the nearest bucket and
takes as much as the plots need. Buckets stack on each other, and each holds 10. Farmers take water from nowhere else by themselves. You
can put the bucket next to a field, drop water on it, or shake it to empty it. A human you
put on it takes the water, or pours in what the human carries.

**The mill** keeps up to 20 wheat. A human on it grinds 2 wheat into 1 flour in 5
seconds, until the wheat runs out. Flour gives 7 coins.

**The bakery** keeps up to 20 flour. Drop a chef's hat on a human to make a cook, the only
one who can bake. A cook goes to a bakery without help when there is flour in it, and bakes
2 flour into 1 bread in 5 seconds. Bread is worth 20 coins. A human wears 1 hat, so a farmer
can't be a cook too.

**The stable** has a fenced enclosure with 2 places. A cow costs 40 coins and a horse
60, and each needs its own place. Drop corn and carrots on the stable, up to 20 of
each, and the animals inside eat by themselves. Dragging the stable moves them along.

- **Cows** turn 1 corn into 2 fertilizer in 30 seconds. They always stay in an enclosure.
- **Horses** work like mules, but are faster and carry 30 cards. They also carry wood,
  which mules don't, and water and fertilizer. Drop a horse
  on a free place to bring it back.

**Hunger.** Animals get hungry 3 minutes after they ate. A hungry mule or horse still takes
cards, but it doesn't walk to storage until it eats. A human who carries a carrot feeds it
before the trip. Animals never die. Hungry animals jump now and then. Drop a carrot on an animal, or put a human
who carries carrots on it. A mule eats when the bar on its card is half empty. Humans don't get hungry.

**The crafts** come one after the other. Their recipes are on the second page of recipes.

1. A **carpenter** saws 2 wood into 1 board in a sawmill.
2. Every human can dig up stone in a **quarry**, 1 in 8 seconds. After 10 digs they leave, so
   drag them back for more. A **miner** needs 4 seconds. With a pickaxe a miner finds coal and
   iron instead of stone, and with a hammer stone and rarely (3%) a jewel, worth 100 coins.
3. A **mason** makes 2 stone into 1 brick in a brickyard. A brick is worth 12 coins.
4. A **blacksmith** turns 3 iron, 2 coal and a hoe or axe into an iron hoe or iron axe in a smithy.
   Iron tools last for 50 uses.

Drop the wood, stone, iron, coal and tools on the sawmill, the brickyard and the smithy yourself.
Carpenters, masons and blacksmiths then go there without help. Horses carry wood, boards, stone, bricks, coal and iron, but mules
don't.

**Storage.** Drop crops on a warehouse and seeds on a seed vault. **Shift-drag** the
building to pull out 5 cards. On its front card you pick the crop by its picture.
The boxes next to the discard pile show everything you stored. Drag a crop or seed
there to pull out 1, or Shift-drag for 5.

**Your hand** sorts itself by type and holds as many cards as you like, but they get
squeezed together. Let go of a card over the hand to put it back. Hold **Shift**
while you drag to take 5 of the same card.

Space pauses, and 1, 2 and 3 pick normal, fast and super speed. You can move cards
while paused.

## Tweak the numbers

In the web version, **Admin** opens a panel with every timing and value. Changes
apply right away and are saved in your browser. To change the defaults for
everyone, edit the table in `src/settings.c`. A new row there shows up in the
panel by itself. For testing, a button at the top of the panel adds 50 coins
and 10 of each crop. While the panel is open, everything in the market is free, also what
is still locked, and a click on a recipe puts what it makes on the board.

**Farm history** in the same panel draws every crop, its seeds and your coins
over game time. Pick what you own, what you gained in total or what you used in
total. **Used** also shows soil, water, sun and fertilizer cards and the plots worked with
each tool. Point at a graph to read the values at that moment. A new farm starts
a new history. It covers the whole game, with less detail the longer you play.

Triangles mark the moments you sold (up) or bought (down) something. Point at one
to see what it was. **Save as a big image** puts every graph and a list of sales
and purchases in one PNG file. On claude.ai that needs the page's `downloads`
capability. Without it, the image shows in the panel instead.

## Change the graphics

Every picture is a PNG file in `assets/sprites-outlined`. Replace a file and build again.
The first set of graphics is still in `assets/sprites`, and `SPRITE_SET` in
`CMakeLists.txt` picks the set that the game uses. There is also a template for
drawing them all on one sheet. See [assets/README.md](assets/README.md).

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
- `assets/sprites-outlined`: the pictures
- `assets/sprites`: the first set of pictures
- `tools/sprite_sheet.py`: cuts a sprite sheet into pictures
- `tools/sprites-outlined`: how to make more pictures in the same style
- `web/shell.html`: the web page around the game, with the admin panel
- `tests/test_farm.c`: tests for the farm rules
- `CMakeLists.txt`, `CMakePresets.json`: the build setup

raylib function reference: [cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html)
