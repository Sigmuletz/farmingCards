#!/usr/bin/env python3
"""Puts the sprites on one sheet, or cuts a sheet back into sprites.

  python3 tools/sprite_sheet.py pack             assets/sprites -> assets/sprite-sheet.png
  python3 tools/sprite_sheet.py template         an empty sheet -> assets/sprite-sheet-template.png
  python3 tools/sprite_sheet.py split SHEET.png  SHEET.png -> assets/sprites

Add --set sprites-outlined at the end for the sprites in that folder instead. Its
sheet is assets/sprite-sheet-outlined.png.

The boxes of a sheet you split have to be where the template has them. Boxes that
are empty keep the sprite you have. A sheet that is 2, 3 or more times as big
works too. Needs Pillow: pip install pillow
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ASSETS = Path(__file__).resolve().parent.parent / "assets"
SPRITES = ASSETS / "sprites"

# Each row of the sheet: a title, the size of its boxes and the sprites in them.
ROWS = [
    ("Wheat, from sprout to ripe", (128, 128), [f"crops/wheat-{i}" for i in range(1, 6)]),
    ("Corn, from sprout to ripe", (128, 128), [f"crops/corn-{i}" for i in range(1, 6)]),
    ("Carrot, from sprout to ripe", (128, 128), [f"crops/carrot-{i}" for i in range(1, 6)]),
    ("Apple tree, from sprout to ripe", (128, 128), [f"crops/apple-{i}" for i in range(1, 6)]),
    ("Cherry tree, from sprout to ripe", (128, 128), [f"crops/cherry-{i}" for i in range(1, 6)]),
    ("Oak tree, from sprout to ripe", (128, 128), [f"crops/oak-{i}" for i in range(1, 6)]),
    ("Flax, from sprout to ripe", (128, 128), [f"crops/flax-{i}" for i in range(1, 6)]),
    ("Weeds", (128, 128), ["crops/weeds"]),
    ("Harvested crops", (128, 128), ["items/wheat", "items/corn", "items/carrot", "items/apple",
                                       "items/cherry", "items/wood", "items/fiber", "items/dandelion", "items/flour", "items/bread"]),
    ("Materials", (128, 128), ["items/cloth", "items/board", "items/stone", "items/iron", "items/brick", "items/coal", "items/jewel"]),
    ("Seeds", (128, 128), ["items/wheat-seed", "items/corn-seed", "items/carrot-seed", "items/apple-seed", "items/cherry-seed", "items/acorn", "items/flax-seed"]),
    ("Other cards and coin", (128, 128), ["items/soil", "items/water", "items/sun", "items/fertilizer", "items/coin"]),
    ("Hats", (128, 128), ["items/straw-hat", "items/chef-hat", "items/carpenter-hat", "items/miner-hat", "items/smith-hat", "items/mason-hat"]),
    ("Tools", (128, 128), ["tools/hoe", "tools/axe", "tools/iron-hoe", "tools/iron-axe", "tools/bucket", "tools/hammer", "tools/pickaxe"]),
    ("People", (128, 128), ["people/human", "people/farmer", "people/cook", "people/carpenter", "people/miner", "people/blacksmith", "people/mason"]),
    ("Animals", (128, 128), ["animals/mule", "animals/rabbit", "animals/cow", "animals/horse"]),
    ("Buildings, finished and half built", (128, 128), ["buildings/market", "buildings/warehouse", "buildings/warehouse-building",
                                                         "buildings/seed-vault", "buildings/seed-vault-building"]),
    ("Other buildings", (128, 128), ["buildings/well", "buildings/house", "buildings/mill", "buildings/bakery", "buildings/stable"]),
    ("Workshops", (128, 128), ["buildings/sawmill", "buildings/quarry", "buildings/smithy", "buildings/brickyard"]),
    ("Plot: sky behind the plant", (186, 216), ["plot/sky", "plot/sky-sunny"]),
    ("Plot: ground under the plant", (186, 66), ["plot/ground-dry", "plot/ground-wet"]),
    ("Empty cards", (240, 312), ["cards/basic", "cards/seed", "cards/crop"]),
    ("Empty cards on the board", (70, 91), ["cards/small-basic", "cards/small-seed", "cards/small-crop"]),
]
STANDING = ("crops/", "items/wheat", "items/corn", "items/carrot", "items/apple", "items/cherry", "items/wood", "items/fiber", "items/dandelion", "items/flour", "items/bread")  # These stand on a line 8 pixels above the lower edge.

MARGIN = 24
GAP = 32
TITLE = 30
LABEL = 22

BACKGROUND = (58, 64, 74, 255)
FRAME = (255, 0, 255, 255)
TEXT = (235, 235, 235, 255)


def layout():
    """Returns the size of the sheet, the titles with their places and the box of every sprite."""
    width = 0
    y = MARGIN
    titles, boxes = [], {}
    for title, (w, h), names in ROWS:
        titles.append((title, (MARGIN, y)))
        y += TITLE
        x = MARGIN
        for name in names:
            boxes[name] = (x, y, x + w, y + h)
            x += w + GAP
        width = max(width, x - GAP + MARGIN)
        y += h + LABEL + GAP//2
    return (width, y), titles, boxes


def draw_sheet(with_sprites):
    size, titles, boxes = layout()
    sheet = Image.new("RGBA", size, BACKGROUND)
    draw = ImageDraw.Draw(sheet)
    title_font, label_font = ImageFont.load_default(16), ImageFont.load_default(12)
    for title, place in titles:
        draw.text(place, title, TEXT, title_font)
    for name, (left, top, right, bottom) in boxes.items():
        # All guides are outside the box, so they never end up in a sprite.
        draw.rectangle((left - 1, top - 1, right, bottom), fill=(0, 0, 0, 0), outline=FRAME)
        draw.text((left, bottom + 4), name.split("/")[1], TEXT, label_font)
        middle = (left + right)//2
        draw.line((middle, top - 6, middle, top - 2), FRAME)
        if name.startswith(STANDING) and not name.endswith("-seed"):
            draw.line((left - 9, bottom - 8, left - 2, bottom - 8), FRAME, 2)
            draw.line((right + 1, bottom - 8, right + 8, bottom - 8), FRAME, 2)
        if with_sprites:
            sprite = Image.open(SPRITES / f"{name}.png").convert("RGBA")
            sheet.paste(sprite.resize((right - left, bottom - top), Image.Resampling.LANCZOS)
                        if sprite.size != (right - left, bottom - top) else sprite, (left, top))
    return sheet


def split(path):
    sheet = Image.open(path).convert("RGBA")
    size, _, boxes = layout()
    scale = sheet.width//size[0]
    if scale < 1 or sheet.size != (size[0]*scale, size[1]*scale):
        sys.exit(f"The sheet is {sheet.width}x{sheet.height}. It has to be {size[0]}x{size[1]}, or a whole number of times as big.")
    changed = 0
    for name, box in boxes.items():
        sprite = sheet.crop([side*scale for side in box])
        if sprite.getchannel("A").getextrema()[1] == 0:
            continue
        sprite.save(SPRITES / f"{name}.png", optimize=True)
        changed += 1
    print(f"Wrote {changed} of {len(boxes)} sprites to {SPRITES}")


def main():
    global SPRITES
    command = sys.argv[1:]
    sheet = ASSETS / "sprite-sheet.png"
    if len(command) > 2 and command[-2] == "--set":
        SPRITES = ASSETS / command[-1]
        sheet = ASSETS / f"{command[-1].replace('sprites', 'sprite-sheet', 1)}.png"
        command = command[:-2]
        if not SPRITES.is_dir():
            sys.exit(f"There is no folder {SPRITES}")
    if command == ["pack"]:
        draw_sheet(True).save(sheet, optimize=True)
    elif command == ["template"]:
        draw_sheet(False).save(ASSETS / "sprite-sheet-template.png", optimize=True)
    elif len(command) == 2 and command[0] == "split":
        split(command[1])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
