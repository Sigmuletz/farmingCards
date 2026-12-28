#include "settings.h"

#include <math.h>

#define SETTING(key, group, label, unit, min, max, step, initial) \
    { key, group, label, unit, min, max, step, initial, initial }

static Setting settings[SET_COUNT] = {
    [SET_SPEED_NORMAL] = SETTING("speedNormal", "Game speed", "Normal", "x", 0.1, 100, 0.1, 1),
    [SET_SPEED_FAST]   = SETTING("speedFast",   "Game speed", "Fast",   "x", 0.1, 100, 0.1, 2),
    [SET_SPEED_SUPER]  = SETTING("speedSuper",  "Game speed", "Super",  "x", 0.1, 100, 0.1, 4),

    [SET_SOIL_TIME]  = SETTING("soilTime",  "Cards", "Time to apply soil",    "s", 0, 600, 0.1, 1),
    [SET_SEED_TIME]  = SETTING("seedTime",  "Cards", "Time to plant a seed",  "s", 0, 600, 0.1, 1),
    [SET_WATER_TIME] = SETTING("waterTime", "Cards", "Time to apply water",   "s", 0, 600, 0.1, 1),
    [SET_SUN_TIME]   = SETTING("sunTime",   "Cards", "Time to apply sun",     "s", 0, 600, 0.1, 1),
    [SET_SUN_BOOST]  = SETTING("sunBoost",  "Cards", "Growth speed with sun", "x", 1, 100, 0.1, 2),
    [SET_SUN_CROPS]  = SETTING("sunCrops",  "Cards", "Crops before sun runs out", "", 1, 99, 1, 3),
    [SET_FERTILIZER_TIME]  = SETTING("fertilizerTime",  "Cards", "Time to apply fertilizer", "s", 0, 600, 0.1, 1),
    [SET_FERTILIZER_CROPS] = SETTING("fertilizerCrops", "Cards", "Extra crops with fertilizer", "", 0, 99, 1, 2),
    [SET_HARVEST_TIME] = SETTING("harvestTime", "Cards", "Time to harvest",    "s", 0, 600, 0.1, 1),
    [SET_WEEDING_TIME] = SETTING("weedingTime", "Cards", "Time to clear weeds", "s", 0, 600, 0.1, 2),
    [SET_SHIFT_CARDS] = SETTING("shiftCards", "Cards", "Cards a Shift-drag takes", "", 1, 20, 1, 5),

    [SET_WEED_TIME]        = SETTING("weedTime",        "Weeds", "Time until weeds grow on unplanted soil", "s", 1, 3600, 1, 60),
    [SET_DANDELION_CHANCE] = SETTING("dandelionChance", "Weeds", "Chance of a dandelion", "%", 0, 100, 1, 50),
    [SET_DANDELION_COINS]  = SETTING("dandelionCoins",  "Weeds", "Coins for 1 dandelion", "", 0, 999, 1, 3),

    [SET_START_COINS] = SETTING("startCoins", "New farm", "Coins", "", 0, 9999, 1, 5),
    [SET_START_SOIL]  = SETTING("startSoil",  "New farm", "Soil",  "", 1, 64, 1, 1),
    [SET_START_WATER] = SETTING("startWater", "New farm", "Water", "", 0, 256, 1, 0),

    [SET_WELL_TIME]      = SETTING("wellTime",      "Humans", "Time to fetch 1 water",         "s", 0.1, 600, 0.1, 3),
    [SET_WELL_WATER]     = SETTING("wellWater",     "Humans", "Water before a human leaves the well", "", 1, 999, 1, 10),
    [SET_WELL_REACH]     = SETTING("wellReach",     "Humans", "Most cards between a well and a bucket", "", 0, 20, 1, 2),
    [SET_HOP_SPEED]      = SETTING("hopSpeed",      "Humans", "Hopping speed in pixels per second", "", 10, 5000, 10, 160),
    [SET_FARMER_CARRIES] = SETTING("farmerCarries", "Humans", "Cards a human carries", "", 1, 99, 1, 20),
    [SET_FARMER_IDLE]    = SETTING("farmerIdle",    "Humans", "Idle time before a farmer empties a mule or horse", "s", 0, 3600, 1, 10),

    [SET_BUILD_TIME]     = SETTING("buildTime",     "Recipes", "Time to build",             "s", 0, 600, 0.1, 10),
    [SET_HAT_TIME]       = SETTING("hatTime",       "Recipes", "Time to make a hat or bucket", "s", 0, 600, 0.1, 5),
    [SET_HAT_WHEAT]      = SETTING("hatWheat",      "Recipes", "Straw hat, wheat",  "", 0, 20, 1, 10),
    [SET_BUCKET_WOOD]    = SETTING("bucketWood",    "Recipes", "Bucket, wood",      "", 0, 20, 1, 5),
    [SET_WAREHOUSE_CORN] = SETTING("warehouseCorn", "Recipes", "Warehouse, corn",   "", 0, 20, 1, 10),
    [SET_VAULT_WHEAT]    = SETTING("vaultWheat",    "Recipes", "Seed vault, wheat", "", 0, 20, 1, 10),
    [SET_VAULT_CORN]     = SETTING("vaultCorn",     "Recipes", "Seed vault, corn",  "", 0, 20, 1, 5),
    [SET_WELL_WHEAT]     = SETTING("wellWheat",     "Recipes", "Well, wheat",       "", 0, 20, 1, 5),
    [SET_WELL_CORN]      = SETTING("wellCorn",      "Recipes", "Well, corn",        "", 0, 20, 1, 5),
    [SET_HOUSE_WHEAT]    = SETTING("houseWheat",    "Recipes", "House, wheat",      "", 0, 20, 1, 10),
    [SET_HOUSE_APPLES]   = SETTING("houseApples",   "Recipes", "House, apples",     "", 0, 20, 1, 5),
    [SET_MULE_DANDELIONS] = SETTING("muleDandelions", "Recipes", "Mule, dandelions", "", 0, 20, 1, 10),
    [SET_RABBIT_CARROTS]  = SETTING("rabbitCarrots",  "Recipes", "Rabbit, carrots",  "", 0, 20, 1, 10),
    [SET_MILL_WOOD]       = SETTING("millWood",       "Recipes", "Mill, wood",       "", 0, 20, 1, 10),
    [SET_MILL_WHEAT]      = SETTING("millWheat",      "Recipes", "Mill, wheat",      "", 0, 20, 1, 5),
    [SET_STABLE_WOOD]     = SETTING("stableWood",     "Recipes", "Stable, wood",     "", 0, 20, 1, 10),
    [SET_CHEF_FIBER]      = SETTING("chefFiber",      "Recipes", "Chef's hat, fiber", "", 0, 20, 1, 5),
    [SET_CHEF_FLOUR]      = SETTING("chefFlour",      "Recipes", "Chef's hat, flour", "", 0, 20, 1, 3),
    [SET_BAKERY_WOOD]     = SETTING("bakeryWood",     "Recipes", "Bakery, wood",      "", 0, 20, 1, 10),
    [SET_BAKERY_CORN]     = SETTING("bakeryCorn",     "Recipes", "Bakery, corn",      "", 0, 20, 1, 5),
    [SET_CLOTH_FIBER] = SETTING("clothFiber", "Recipes", "Cloth, fiber", "", 1, 20, 1, 5),
    [SET_CARPENTER_CLOTH] = SETTING("carpenterCloth", "Recipes", "Carpenter cap, cloth", "", 0, 20, 1, 2),
    [SET_CARPENTER_WOOD] = SETTING("carpenterWood", "Recipes", "Carpenter cap, wood", "", 0, 20, 1, 5),
    [SET_SAWMILL_WOOD] = SETTING("sawmillWood", "Recipes", "Sawmill, wood", "", 0, 20, 1, 15),
    [SET_QUARRY_BOARDS] = SETTING("quarryBoards", "Recipes", "Quarry, boards", "", 0, 20, 1, 5),
    [SET_QUARRY_WOOD] = SETTING("quarryWood", "Recipes", "Quarry, wood", "", 0, 20, 1, 5),
    [SET_MINER_CLOTH] = SETTING("minerCloth", "Recipes", "Miner's hat, cloth", "", 0, 20, 1, 2),
    [SET_MINER_STONE] = SETTING("minerStone", "Recipes", "Miner's hat, stone", "", 0, 20, 1, 5),
    [SET_MASON_CLOTH] = SETTING("masonCloth", "Recipes", "Mason's hat, cloth", "", 0, 20, 1, 2),
    [SET_MASON_BOARDS] = SETTING("masonBoards", "Recipes", "Mason's hat, boards", "", 0, 20, 1, 5),
    [SET_BRICKYARD_BOARDS] = SETTING("brickyardBoards", "Recipes", "Brickyard, boards", "", 0, 20, 1, 5),
    [SET_BRICKYARD_STONE] = SETTING("brickyardStone", "Recipes", "Brickyard, stone", "", 0, 20, 1, 5),
    [SET_SMITHY_BOARDS] = SETTING("smithyBoards", "Recipes", "Smithy, boards", "", 0, 20, 1, 5),
    [SET_SMITHY_STONE] = SETTING("smithyStone", "Recipes", "Smithy, stone", "", 0, 20, 1, 10),
    [SET_SMITH_CLOTH] = SETTING("smithCloth", "Recipes", "Smith's hat, cloth", "", 0, 20, 1, 2),
    [SET_SMITH_IRON] = SETTING("smithIron", "Recipes", "Smith's hat, iron", "", 0, 20, 1, 5),

    [SET_APPLE_WOOD_CHANCE]  = SETTING("appleWoodChance",  "Wood, flour and bread", "Apple tree, chance of 1 wood",  "%", 0, 100, 1, 33),
    [SET_CHERRY_WOOD_CHANCE] = SETTING("cherryWoodChance", "Wood, flour and bread", "Cherry tree, chance of 1 wood", "%", 0, 100, 1, 33),
    [SET_FLOUR_TIME]  = SETTING("flourTime",  "Wood, flour and bread", "Time to grind 1 flour", "s", 0.1, 600, 0.1, 5),
    [SET_FLOUR_WHEAT] = SETTING("flourWheat", "Wood, flour and bread", "Wheat for 1 flour",     "", 1, 99, 1, 2),
    [SET_FLOUR_COINS] = SETTING("flourCoins", "Wood, flour and bread", "Coins for 1 flour",     "", 0, 999, 1, 7),
    [SET_BREAD_TIME]  = SETTING("breadTime",  "Wood, flour and bread", "Time to bake 1 bread", "s", 0.1, 600, 0.1, 5),
    [SET_BREAD_FLOUR] = SETTING("breadFlour", "Wood, flour and bread", "Flour for 1 bread",    "", 1, 99, 1, 2),
    [SET_BREAD_COINS] = SETTING("breadCoins", "Wood, flour and bread", "Coins for 1 bread",    "", 0, 999, 1, 20),

    [SET_CLOTH_TIME]  = SETTING("clothTime",  "Crafts", "Time to make 1 cloth",  "s", 0, 600, 0.1, 5),
    [SET_CLOTH_COINS] = SETTING("clothCoins", "Crafts", "Coins for 1 cloth",     "", 0, 999, 1, 18),
    [SET_BOARD_TIME]  = SETTING("boardTime",  "Crafts", "Time to saw 1 board",   "s", 0.1, 600, 0.1, 5),
    [SET_BOARD_WOOD]  = SETTING("boardWood",  "Crafts", "Wood for 1 board",      "", 1, 99, 1, 2),
    [SET_BOARD_COINS] = SETTING("boardCoins", "Crafts", "Coins for 1 board",     "", 0, 999, 1, 10),
    [SET_STONE_TIME]  = SETTING("stoneTime",  "Crafts", "Time to dig in a quarry", "s", 0.1, 600, 0.1, 8),
    [SET_MINER_TIME]  = SETTING("minerTime",  "Crafts", "Time to dig, for a miner", "s", 0.1, 600, 0.1, 4),
    [SET_QUARRY_DIGS] = SETTING("quarryDigs", "Crafts", "Stone or iron before a human leaves the quarry", "", 1, 999, 1, 10),
    [SET_IRON_CHANCE] = SETTING("ironChance", "Crafts", "Chance that a miner digs up iron", "%", 0, 100, 1, 33),
    [SET_STONE_COINS] = SETTING("stoneCoins", "Crafts", "Coins for 1 stone",     "", 0, 999, 1, 3),
    [SET_BRICK_TIME]  = SETTING("brickTime",  "Crafts", "Time to make 1 brick",  "s", 0.1, 600, 0.1, 5),
    [SET_BRICK_STONE] = SETTING("brickStone", "Crafts", "Stone for 1 brick",     "", 1, 99, 1, 2),
    [SET_BRICK_COINS] = SETTING("brickCoins", "Crafts", "Coins for 1 brick",     "", 0, 999, 1, 12),
    [SET_IRON_COINS]  = SETTING("ironCoins",  "Crafts", "Coins for 1 iron",      "", 0, 999, 1, 8),
    [SET_FORGE_TIME]  = SETTING("forgeTime",  "Crafts", "Time to make an iron tool", "s", 0.1, 600, 0.1, 10),
    [SET_FORGE_IRON]  = SETTING("forgeIron",  "Crafts", "Iron for an iron tool", "", 1, 99, 1, 3),
    [SET_IRON_USES]   = SETTING("ironUses",   "Crafts", "Uses before an iron tool wears out", "", 1, 9999, 1, 50),

    [SET_HUNGER_TIME]  = SETTING("hungerTime",  "Animals", "Time until an animal is hungry",         "s", 1, 3600, 1, 180),
    [SET_MULE_CARRIES] = SETTING("muleCarries", "Animals", "Cards a mule carries",                   "", 1, 99, 1, 20),
    [SET_MULE_REACH]   = SETTING("muleReach",   "Animals", "Pixels from a field to a mule that gets the harvest", "", 0, 600, 10, 80),
    [SET_MULE_SPEED]   = SETTING("muleSpeed",   "Animals", "Mule speed in pixels per second",        "", 10, 5000, 10, 200),
    [SET_UNLOAD_TIME]  = SETTING("unloadTime",  "Animals", "Time to unload a mule",                  "s", 0, 600, 0.1, 1),
    [SET_RABBIT_TIME]  = SETTING("rabbitTime",  "Animals", "Time for a rabbit to make fertilizer",   "s", 0.1, 3600, 0.1, 30),
    [SET_RABBIT_HOLDS] = SETTING("rabbitHolds", "Animals", "Meals a rabbit or cow keeps to eat later", "", 1, 99, 1, 5),
    [SET_RABBIT_SPEED] = SETTING("rabbitSpeed", "Animals", "Rabbit speed in pixels per second",      "", 10, 5000, 10, 160),
    [SET_RABBIT_REST]  = SETTING("rabbitRest",  "Animals", "Rest of a rabbit after eating weeds",   "s", 0, 3600, 1, 60),
    [SET_RABBIT_FERTILIZER] = SETTING("rabbitFertilizer", "Animals", "Chance of a fertilizer from eating weeds", "%", 0, 100, 1, 20),
    [SET_COW_TIME]       = SETTING("cowTime",       "Animals", "Time for a cow to make fertilizer", "s", 0.1, 3600, 0.1, 30),
    [SET_COW_FERTILIZER] = SETTING("cowFertilizer", "Animals", "Fertilizer from 1 corn",            "", 0, 99, 1, 2),
    [SET_HORSE_CARRIES]  = SETTING("horseCarries",  "Animals", "Cards a horse carries",             "", 1, 99, 1, 30),
    [SET_HORSE_SPEED]    = SETTING("horseSpeed",    "Animals", "Horse speed in pixels per second",  "", 10, 5000, 10, 320),

    [SET_WAREHOUSE_STORAGE] = SETTING("warehouseStorage", "Storage", "Crops a warehouse can hold", "",  0, 9999, 1, 50),
    [SET_VAULT_STORAGE]     = SETTING("vaultStorage",     "Storage", "Seeds a seed vault can hold", "", 0, 9999, 1, 50),
    [SET_SITE_STORAGE]      = SETTING("siteStorage",      "Storage", "Of each crop, in a mill, bakery or stable", "", 1, 999, 1, 20),
    [SET_BUCKET_STORAGE]    = SETTING("bucketStorage",    "Storage", "Water in a bucket", "", 1, 999, 1, 10),

    [SET_UPGRADE_1]         = SETTING("upgrade1",        "Market", "First upgrade: carrots, apples, sun", "", 0, 9999, 1, 10),
    [SET_UPGRADE_2]         = SETTING("upgrade2",        "Market", "Second upgrade: tools, oak and cherry trees, flax", "", 0, 9999, 1, 25),
    [SET_UPGRADE_3]         = SETTING("upgrade3",        "Market", "Third upgrade: cows and horses", "", 0, 9999, 1, 60),
    [SET_SOIL_PRICE]        = SETTING("soilPrice",       "Market", "Soil",                      "", 0, 9999, 1, 3),
    [SET_SUN_PRICE]         = SETTING("sunPrice",        "Market", "Sun",                       "", 0, 9999, 1, 3),
    [SET_WHEAT_SEED_PRICE]  = SETTING("wheatSeedPrice",  "Market", "Wheat seed",                "", 0, 9999, 1, 1),
    [SET_CORN_SEED_PRICE]   = SETTING("cornSeedPrice",   "Market", "Corn seed",                 "", 0, 9999, 1, 1),
    [SET_CARROT_SEED_PRICE] = SETTING("carrotSeedPrice", "Market", "Carrot seed",               "", 0, 9999, 1, 3),
    [SET_APPLE_SEED_PRICE]  = SETTING("appleSeedPrice",  "Market", "Apple seed",                "", 0, 9999, 1, 15),
    [SET_CHERRY_SEED_PRICE] = SETTING("cherrySeedPrice", "Market", "Cherry seed",               "", 0, 9999, 1, 20),
    [SET_ACORN_PRICE]       = SETTING("acornPrice",      "Market", "Acorn",                     "", 0, 9999, 1, 10),
    [SET_FLAX_SEED_PRICE]   = SETTING("flaxSeedPrice",   "Market", "Flax seed",                 "", 0, 9999, 1, 5),
    [SET_HOE_COINS]          = SETTING("hoeCoins",         "Market", "Hoe",          "", 0, 9999, 1, 10),
    [SET_AXE_COINS]          = SETTING("axeCoins",         "Market", "Axe",          "", 0, 9999, 1, 10),
    [SET_COW_PRICE]          = SETTING("cowPrice",         "Market", "Cow",          "", 0, 9999, 1, 40),
    [SET_HORSE_PRICE]        = SETTING("horsePrice",       "Market", "Horse",        "", 0, 9999, 1, 60),

    [SET_HOE_USES] = SETTING("hoeUses", "Tools", "Weeds before a hoe wears out",  "", 1, 9999, 1, 10),
    [SET_AXE_USES] = SETTING("axeUses", "Tools", "Trees before an axe wears out", "", 1, 9999, 1, 10),
    [SET_AXE_WOOD] = SETTING("axeWood", "Tools", "Extra wood from a tree with an axe", "", 0, 99, 1, 1),

    [SET_WHEAT_GROW_TIME]   = SETTING("wheatGrowTime",   "Wheat", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_WHEAT_TWO_SEEDS_CHANCE]   = SETTING("wheatTwoSeedsChance",   "Wheat", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_WHEAT_THREE_SEEDS_CHANCE] = SETTING("wheatThreeSeedsChance", "Wheat", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_WHEAT_YIELD]      = SETTING("wheatYield",     "Wheat", "Least wheat per harvest", "", 0, 99, 1, 1),
    [SET_WHEAT_MOST_YIELD] = SETTING("wheatMostYield", "Wheat", "Most wheat per harvest",  "", 0, 99, 1, 1),
    [SET_WHEAT_START_SEEDS] = SETTING("wheatStartSeeds", "Wheat", "Seeds on a new farm",      "",  0, 256, 1, 0),
    [SET_WHEAT_COINS]      = SETTING("wheatCoins",     "Wheat", "Coins for 1 wheat",      "", 0, 999, 1, 2),
    [SET_WHEAT_SEED_COINS] = SETTING("wheatSeedCoins", "Wheat", "Coins for 1 wheat seed", "", 0, 999, 1, 1),

    [SET_CORN_GROW_TIME]   = SETTING("cornGrowTime",   "Corn", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_CORN_TWO_SEEDS_CHANCE]   = SETTING("cornTwoSeedsChance",   "Corn", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_CORN_THREE_SEEDS_CHANCE] = SETTING("cornThreeSeedsChance", "Corn", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_CORN_YIELD]      = SETTING("cornYield",     "Corn", "Least corn per harvest", "", 0, 99, 1, 1),
    [SET_CORN_MOST_YIELD] = SETTING("cornMostYield", "Corn", "Most corn per harvest",  "", 0, 99, 1, 1),
    [SET_CORN_START_SEEDS] = SETTING("cornStartSeeds", "Corn", "Seeds on a new farm",      "",  0, 256, 1, 0),
    [SET_CORN_COINS]      = SETTING("cornCoins",     "Corn", "Coins for 1 corn",      "", 0, 999, 1, 2),
    [SET_CORN_SEED_COINS] = SETTING("cornSeedCoins", "Corn", "Coins for 1 corn seed", "", 0, 999, 1, 1),

    [SET_CARROT_GROW_TIME]   = SETTING("carrotGrowTime",   "Carrot", "Time to mature",           "s", 0.1, 3600, 0.1, 15),
    [SET_CARROT_TWO_SEEDS_CHANCE]   = SETTING("carrotTwoSeedsChance",   "Carrot", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_CARROT_THREE_SEEDS_CHANCE] = SETTING("carrotThreeSeedsChance", "Carrot", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_CARROT_YIELD]      = SETTING("carrotYield",     "Carrot", "Least carrots per harvest", "", 0, 99, 1, 2),
    [SET_CARROT_MOST_YIELD] = SETTING("carrotMostYield", "Carrot", "Most carrots per harvest",  "", 0, 99, 1, 2),
    [SET_CARROT_START_SEEDS] = SETTING("carrotStartSeeds", "Carrot", "Seeds on a new farm",      "",  0, 256, 1, 0),
    [SET_CARROT_COINS]      = SETTING("carrotCoins",     "Carrot", "Coins for 1 carrot",      "", 0, 999, 1, 2),
    [SET_CARROT_SEED_COINS] = SETTING("carrotSeedCoins", "Carrot", "Coins for 1 carrot seed", "", 0, 999, 1, 2),

    [SET_APPLE_GROW_TIME] = SETTING("appleGrowTime", "Apple", "Time to mature", "s", 0.1, 3600, 0.1, 30),
    [SET_APPLE_TWO_SEEDS_CHANCE]   = SETTING("appleTwoSeedsChance",   "Apple", "Chance of 2 seeds", "%", 0, 100, 1, 50),
    [SET_APPLE_THREE_SEEDS_CHANCE] = SETTING("appleThreeSeedsChance", "Apple", "Chance of 3 seeds", "%", 0, 100, 1, 0),
    [SET_APPLE_YIELD]       = SETTING("appleYield",      "Apple", "Least apples per harvest", "", 0, 99, 1, 2),
    [SET_APPLE_MOST_YIELD]  = SETTING("appleMostYield",  "Apple", "Most apples per harvest",  "", 0, 99, 1, 5),
    [SET_APPLE_START_SEEDS] = SETTING("appleStartSeeds", "Apple", "Seeds on a new farm",      "", 0, 256, 1, 0),
    [SET_APPLE_COINS]       = SETTING("appleCoins",      "Apple", "Coins for 1 apple",        "", 0, 999, 1, 3),
    [SET_APPLE_SEED_COINS]  = SETTING("appleSeedCoins",  "Apple", "Coins for 1 apple seed",   "", 0, 999, 1, 5),

    [SET_CHERRY_GROW_TIME] = SETTING("cherryGrowTime", "Cherry", "Time to mature", "s", 0.1, 3600, 0.1, 45),
    [SET_CHERRY_TWO_SEEDS_CHANCE]   = SETTING("cherryTwoSeedsChance",   "Cherry", "Chance of 2 cherry seeds", "%", 0, 100, 1, 50),
    [SET_CHERRY_THREE_SEEDS_CHANCE] = SETTING("cherryThreeSeedsChance", "Cherry", "Chance of 3 cherry seeds", "%", 0, 100, 1, 0),
    [SET_CHERRY_YIELD]       = SETTING("cherryYield",      "Cherry", "Least cherries per harvest", "", 0, 99, 1, 4),
    [SET_CHERRY_MOST_YIELD]  = SETTING("cherryMostYield",  "Cherry", "Most cherries per harvest",  "", 0, 99, 1, 8),
    [SET_CHERRY_START_SEEDS] = SETTING("cherryStartSeeds", "Cherry", "Cherry seeds on a new farm", "", 0, 256, 1, 0),
    [SET_CHERRY_COINS]       = SETTING("cherryCoins",      "Cherry", "Coins for 1 cherry", "", 0, 999, 1, 3),
    [SET_CHERRY_SEED_COINS]  = SETTING("cherrySeedCoins",  "Cherry", "Coins for 1 cherry seed", "", 0, 999, 1, 7),

    [SET_OAK_GROW_TIME] = SETTING("oakGrowTime", "Oak", "Time to mature", "s", 0.1, 3600, 0.1, 40),
    [SET_OAK_TWO_SEEDS_CHANCE]   = SETTING("oakTwoSeedsChance",   "Oak", "Chance of 2 acorns", "%", 0, 100, 1, 50),
    [SET_OAK_THREE_SEEDS_CHANCE] = SETTING("oakThreeSeedsChance", "Oak", "Chance of 3 acorns", "%", 0, 100, 1, 0),
    [SET_OAK_YIELD]       = SETTING("oakYield",      "Oak", "Least wood per harvest", "", 0, 99, 1, 2),
    [SET_OAK_MOST_YIELD]  = SETTING("oakMostYield",  "Oak", "Most wood per harvest",  "", 0, 99, 1, 4),
    [SET_OAK_START_SEEDS] = SETTING("oakStartSeeds", "Oak", "Acorns on a new farm", "", 0, 256, 1, 0),
    [SET_OAK_COINS]       = SETTING("oakCoins",      "Oak", "Coins for 1 wood", "", 0, 999, 1, 4),
    [SET_OAK_SEED_COINS]  = SETTING("oakSeedCoins",  "Oak", "Coins for 1 acorn", "", 0, 999, 1, 4),

    [SET_FLAX_GROW_TIME] = SETTING("flaxGrowTime", "Flax", "Time to mature", "s", 0.1, 3600, 0.1, 20),
    [SET_FLAX_TWO_SEEDS_CHANCE]   = SETTING("flaxTwoSeedsChance",   "Flax", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_FLAX_THREE_SEEDS_CHANCE] = SETTING("flaxThreeSeedsChance", "Flax", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_FLAX_YIELD]       = SETTING("flaxYield",      "Flax", "Least fiber per harvest", "", 0, 99, 1, 1),
    [SET_FLAX_MOST_YIELD]  = SETTING("flaxMostYield",  "Flax", "Most fiber per harvest",  "", 0, 99, 1, 2),
    [SET_FLAX_START_SEEDS] = SETTING("flaxStartSeeds", "Flax", "Seeds on a new farm", "", 0, 256, 1, 0),
    [SET_FLAX_COINS]       = SETTING("flaxCoins",      "Flax", "Coins for 1 fiber", "", 0, 999, 1, 3),
    [SET_FLAX_SEED_COINS]  = SETTING("flaxSeedCoins",  "Flax", "Coins for 1 flax seed", "", 0, 999, 1, 2),
};

const Setting *SettingInfo(int id)
{
    return &settings[id];
}

double SettingGet(int id)
{
    return settings[id].value;
}

void SettingSet(int id, double value)
{
    if (id < 0 || id >= SET_COUNT || !isfinite(value)) return;

    Setting *s = &settings[id];
    if (s->step >= 1) value = round(value);
    s->value = fmin(fmax(value, s->min), s->max);
}
