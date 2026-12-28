# Graphics

Every picture in the game is a PNG file. There are two complete sets, with the same
file names:

| Set | Style |
| --- | --- |
| `sprites-outlined` | Detailed pixel art with dark outlines. **The game uses this one.** |
| `sprites` | The first set, with bigger pixels |

To switch, change `SPRITE_SET` in `CMakeLists.txt` to the name of the folder and build
the game again. To change a picture, replace the file, keep its name, and build again.

| Folder | What is in it | Size |
| --- | --- | --- |
| `crops` | Growing wheat, corn, carrots and apple, cherry and oak trees. 1 is a sprout and 5 is ripe. Also the weeds. | 128x128 |
| `items` | Harvested crops, seeds, soil, water, sun, fertilizer, hats, coin | 128x128 |
| `tools` | Hoe, axe, hammer, pickaxe, bucket | 128x128 |
| `people` | Human, farmer, cook, carpenter, miner, mason and blacksmith | 128x128 |
| `animals` | Mule, rabbit, cow and horse | 128x128 |
| `buildings` | Market, warehouse, seed vault, well, house, mill, bakery, sawmill, quarry, brickyard, smithy and stable. `-building` is half built. | 128x128 |
| `plot` | The sky and the ground behind a plant on a soil card | 186x216 and 186x66 |
| `cards` | Empty cards in the hand: `seed`, `crop`, and `basic` for all others | 240x312 |
| `cards` | The same cards on the board, with `small-` in front | 70x91 |
| `board` | The grass, which covers the whole board | 1600x976 |

- `sprites-outlined` was made with Krea 2 Turbo in ComfyUI. Its empty cards are the ones
  from `sprites`. To make more in the same style, see
  [tools/sprites-outlined](../tools/sprites-outlined/README.md).
- The mason, the hat and the brickyard are the carpenter, the work cap and the smithy in other
  colors. The coal is the stone. The bricks, jewel, hammer and pickaxe were drawn by a script.
- `sprites` is all pixel art, saved bigger than it is drawn. Icons are 32x32 pixels, saved
  4 times as big. Seeds and the coin are 16x16, saved 8 times as big, because the game
  shows them small. Empty cards are 60x78, saved 4 times as big.
- Pictures of another size are resized, so keep the same shape.
- The background of icons is transparent.
- Plants and harvested crops stand 8 pixels above the lower edge, and a ripe plant
  is about 104 pixels high.
- A pink block in the game means that a file is missing or broken.
- Text, buttons, the colored strips on cards, the fences and the panels are drawn by
  the code in `src/main.c`.

## Use one sprite sheet instead

- `sprite-sheet-template.png` is an empty sheet with a labeled box for each sprite.
  The marks beside a box show the line that plants stand on.
- `sprite-sheet.png` is the same sheet with the current graphics.

Draw inside the boxes, and keep the size of the sheet or make it a whole number of
times as big. Then cut it into sprites. You need Python 3 and Pillow
(`pip install pillow`):

```
python3 tools/sprite_sheet.py split my-sheet.png
```

Empty boxes keep the sprite you have, so you can replace a few at a time. The grass
isn't on the sheet, because it is too big. After changing single files, update
`sprite-sheet.png` with `python3 tools/sprite_sheet.py pack`.

These commands work on `sprites`. For the other set, add `--set sprites-outlined`. Its
sheet is `sprite-sheet-outlined.png`.
