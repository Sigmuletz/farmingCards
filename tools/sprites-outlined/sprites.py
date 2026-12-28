"""What each sprite shows. ROWS hold several sprites in one picture, so they match each other.

  python sprites.py workflow.json 0,1 [items/bread ...]    versions 0 and 1 of these sprites, or of all

Add new entries at the end of ROWS, ONE or SCENES: the seed of a sprite comes from its place.
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # For the Python that comes with ComfyUI
from graph import graph, STYLE_A

STAGE = ("five separate growth stages of {} in one horizontal row from left to right, evenly spaced with wide empty gaps between them, "
         "all standing on the same invisible line and drawn large: first {}, then {}, then {}, then {}, and last {}. No soil, no pots")
SPROUT = "a tiny green sprout with two round leaves"
ROWS = {  # name: (subject,)
 "crops/wheat": (STAGE.format("a wheat plant", SPROUT, "a tuft of green grass blades", "a green wheat plant with small green ears", "a tall wheat plant with pale yellow ears", "a tall ripe golden wheat plant with heavy golden ears"),),
 "crops/corn": (STAGE.format("a corn plant", SPROUT, "a small green corn plant with arching leaves", "a taller green corn plant with a tassel", "a tall green corn plant with one small yellow cob", "a tall ripe corn plant with two big bright yellow corn cobs"),),
 "crops/carrot": (STAGE.format("a carrot plant", SPROUT, "a small tuft of feathery green carrot leaves", "a bigger bunch of feathery green carrot leaves", "a bunch of feathery green leaves with a bit of orange carrot top at the base", "a big bunch of feathery green leaves on top of a thick bright orange carrot"),),
 "crops/apple": (STAGE.format("an apple tree", SPROUT, "a small young tree with a thin trunk", "a medium green tree", "a big round green tree with small white blossoms", "a big round green apple tree full of large ripe red apples"),),
 "crops/cherry": (STAGE.format("a cherry tree", SPROUT, "a small young tree with a thin brown trunk and pale pastel pink leaves", "a medium tree with pale pastel pink leaves and a brown trunk", "a big round tree with pale pastel pink leaves and a brown trunk", "a big round tree with pale pastel pink leaves, a brown trunk and pairs of ripe dark red cherries"),),
 "crops/oak": (STAGE.format("an oak tree", SPROUT, "a small young olive green tree with a thin trunk", "a medium olive green oak tree", "a big wide olive green oak tree with a thick brown trunk", "a big wide olive green oak tree with a thick brown trunk and many brown acorns"),),
 "crops/flax": (STAGE.format("a flax plant", SPROUT, "a few thin green stems", "a taller bunch of thin green stems with narrow leaves", "a tall bunch of thin green stems with small blue buds", "a tall bunch of thin green stems with many open bright blue flowers"),),
 "people": ("six villagers in one horizontal row from left to right, evenly spaced with wide empty gaps between them, all standing upright, front view, full body, "
            "the same friendly chibi person with a big head and brown hair, the same size and pose, only the hat and the clothes differ: "
            "first with no hat, a red shirt and blue overalls, then a farmer with a wide yellow straw hat, a red shirt and blue overalls, "
            "then a cook with a tall white chef hat and a white apron, then a carpenter with a green flat cap and brown overalls, "
            "then a miner with a yellow mining helmet with a lamp and grey overalls, and last a blacksmith with a brown leather cap with round blue goggles and a dark brown leather apron",),
 "tools": ("four separate farm tools in one horizontal row from left to right, evenly spaced with wide empty gaps between them, all leaning diagonally, each with a long straight thin wooden handle: "
           "first a garden hoe, its small flat rectangular light grey stone blade fixed at a right angle to the top end of the handle, then a wood axe with a red painted head and a light grey edge, "
           "then a garden hoe, its small flat rectangular shiny blue steel blade fixed at a right angle to the top end of the handle, and last a wood axe with a shiny blue steel head",),
 "seeds": ("seven separate large seeds in one horizontal row from left to right, evenly spaced with wide empty gaps between them: first a plump golden wheat grain, then a bright yellow corn kernel, "
           "then a slim striped light brown carrot seed, then a dark brown teardrop shaped apple seed, then a round beige cherry pit, then a brown acorn with a cap, and last a flat glossy reddish brown flax seed",),
}
ROW_SPRITES = {"people": ["human", "farmer", "cook", "carpenter", "miner", "blacksmith"], "tools": ["hoe", "axe", "iron-hoe", "iron-axe"],
               "seeds": ["wheat-seed", "corn-seed", "carrot-seed", "apple-seed", "cherry-seed", "acorn", "flax-seed"]}
BIG = "one single {}, drawn large"
FRONT = "one single {}, front view, the whole building, drawn large"
ONE = {
 "crops/weeds": BIG.format("wild bushy weed plant with spiky green leaves and two purple thistle flowers"),
 "items/wheat": BIG.format("sheaf of ripe golden wheat ears tied together with a red ribbon"),
 "items/corn": BIG.format("yellow corn cob with open green husk leaves, upright"),
 "items/carrot": BIG.format("orange carrot with a green leafy top, upright, pointing down"),
 "items/apple": BIG.format("red apple with a stem and a green leaf"),
 "items/cherry": BIG.format("pair of dark red cherries joined by green stems with a leaf"),
 "items/wood": BIG.format("pile of three brown wooden logs with visible tree rings on the cut ends"),
 "items/fiber": BIG.format("bundle of pale cream flax fibers tied in the middle with a blue ribbon"),
 "items/dandelion": BIG.format("yellow dandelion flower with a green stem and jagged green leaves"),
 "items/flour": BIG.format("open cloth sack full of white flour with a small wheat ear symbol on the front"),
 "items/bread": BIG.format("golden brown loaf of bread with three cuts on the crust, lying sideways"),
 "items/cloth": BIG.format("roll of cream colored linen cloth with a blue stripe, partly unrolled"),
 "items/board": BIG.format("neat stack of three light brown sawn wooden planks"),
 "items/stone": BIG.format("grey stone boulder"),
 "items/iron": BIG.format("pyramid stack of three shiny blue grey iron ingots"),
 "items/soil": BIG.format("square block of dark brown tilled farm soil with furrows, seen slightly from above"),
 "items/water": BIG.format("shiny blue water drop"),
 "items/sun": BIG.format("bright yellow sun with a friendly smiling face and pointed orange rays"),
 "items/fertilizer": BIG.format("closed brown burlap sack tied with a rope, with a green sprout symbol on the front"),
 "items/coin": BIG.format("round shiny gold coin with a plain raised rim, seen from the front"),
 "items/straw-hat": BIG.format("wide yellow straw hat with a red band"),
 "items/chef-hat": BIG.format("tall puffy white chef hat with light blue grey shading"),
 "items/carpenter-hat": BIG.format("green flat work cap with a short brim"),
 "items/miner-hat": BIG.format("yellow mining helmet with a round lamp on the front"),
 "items/smith-hat": BIG.format("brown leather cap with round blue goggles on the front"),
 "tools/bucket": BIG.format("wooden bucket with iron bands and a rope handle, full of blue water"),
 "animals/mule": BIG.format("grey brown mule with long ears, facing left, side view, full body, carrying a red blanket and a woven basket on its back"),
 "animals/rabbit": BIG.format("fluffy white and light grey rabbit with long ears with pink insides, sitting, front view, full body"),
 "animals/cow": BIG.format("black and white dairy cow with a pink nose, standing, facing left, side view, full body"),
 "animals/horse": BIG.format("chestnut brown horse with a dark mane and a blue saddle, standing, facing left, side view, full body"),
 "buildings/market": FRONT.format("small wooden market stall with a red and white striped awning and crates of fruit and vegetables"),
 "buildings/warehouse": FRONT.format("red wooden barn with white trim, a grey roof and a big double door with white crosses"),
 "buildings/warehouse-building": FRONT.format("half built barn, an open frame of brown wooden beams in the shape of a barn without walls, with a few red boards at the bottom"),
 "buildings/seed-vault": FRONT.format("grey stone vault building with a flat roof and a big round golden vault door with a golden seed symbol in the middle"),
 "buildings/seed-vault-building": FRONT.format("half built low grey stone wall, unfinished, with wooden scaffolding around it"),
 "buildings/well": FRONT.format("round grey stone water well with a red tiled roof on two wooden posts, a hanging wooden bucket and blue water"),
 "buildings/house": FRONT.format("small cozy white cottage with a blue roof, a brick chimney, a brown door and two windows"),
 "buildings/mill": FRONT.format("white windmill tower with four big wooden sails covered with white cloth and a brown door"),
 "buildings/bakery": FRONT.format("small cozy bakery cottage with an orange roof, a brick chimney and a hanging wooden sign with a picture of a bread loaf"),
 "buildings/sawmill": FRONT.format("open wooden sawmill workshop with a blue grey roof, a big round steel saw blade in the middle and logs"),
 "buildings/quarry": FRONT.format("grey rock quarry cliff cut in steps with a big pickaxe leaning on it and loose stones").replace(", the whole building", ""),
 "buildings/smithy": FRONT.format("small stone blacksmith workshop with a dark grey roof, a chimney, a glowing forge fire in the front opening and an anvil beside it"),
 "buildings/stable": FRONT.format("wide wooden horse stable with a green roof and two open stalls with half doors and hay"),
}
SCENE = "a background for a farming game, filling the whole picture from edge to edge: {}. Pixel art with visible square pixels, soft dithered shading and warm cozy colors, no outlines, no animals, no people, no buildings, no text"
SCENES = {
 "plot/sky": ("a light blue sky with a few small white clouds above soft rolling green hills, calm and low in contrast", 832, 960),
 "plot/sky-sunny": ("a warm golden yellow sunny sky with a few small clouds above soft rolling yellow green hills, calm and low in contrast", 832, 960),
 "plot/ground-dry": ("a flat side view of light brown dry tilled farm soil in horizontal layers with small stones, seen from the side", 1216, 432),
 "plot/ground-wet": ("a flat side view of very dark brown wet tilled farm soil in horizontal layers with small stones, seen from the side", 1216, 432),
 "board/grass": ("an even meadow of muted medium green grass seen from straight above, very low in contrast, with irregularly scattered tiny grass tufts in a slightly darker green", 1600, 976),
}
def jobs(offsets, only=None):
    out = []
    for i, (k, v) in enumerate(ROWS.items()): out += [(k, v[0], 1000+i*10+o, 1536, 512) for o in offsets]
    for i, (k, v) in enumerate(ONE.items()): out += [(k, v, 2000+i*10+o, 768, 768) for o in offsets]
    return [j for j in out if not only or j[0] in only]
if __name__ == "__main__":  # sprites.py out.json 0,1 [name ...]
    off = [int(x) for x in sys.argv[2].split(",")]
    g = graph(jobs(off, sys.argv[3:]), "farm_krea2/raw")
    for i, (k, (t, w, h)) in enumerate(SCENES.items()):
        if sys.argv[3:] and k not in sys.argv[3:]: continue
        for o in off:
            s = graph([(k, "", 3000+i*10+o, w, h)], "farm_krea2/raw")
            for a, b in s.items():
                if b["class_type"] == "CLIPTextEncode": b["inputs"]["text"] = SCENE.format(t)
            g.update(s)
    json.dump(g, open(sys.argv[1], "w"), indent=1); print(sum(v["class_type"] == "SaveImage" for v in g.values()))
