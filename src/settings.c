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
    [SET_HOP_SPEED]      = SETTING("hopSpeed",      "Humans", "Hopping speed in pixels per second", "", 10, 5000, 10, 160),
    [SET_FARMER_CARRIES] = SETTING("farmerCarries", "Humans", "Cards a human carries", "", 1, 99, 1, 20),

    [SET_BUILD_TIME]     = SETTING("buildTime",     "Recipes", "Time to build",             "s", 0, 600, 0.1, 10),
    [SET_HAT_TIME]       = SETTING("hatTime",       "Recipes", "Time to make a straw hat",  "s", 0, 600, 0.1, 5),
    [SET_HAT_WHEAT]      = SETTING("hatWheat",      "Recipes", "Straw hat, wheat",  "", 0, 20, 1, 10),
    [SET_WAREHOUSE_CORN] = SETTING("warehouseCorn", "Recipes", "Warehouse, corn",   "", 0, 20, 1, 10),
    [SET_VAULT_WHEAT]    = SETTING("vaultWheat",    "Recipes", "Seed vault, wheat", "", 0, 20, 1, 10),
    [SET_VAULT_CORN]     = SETTING("vaultCorn",     "Recipes", "Seed vault, corn",  "", 0, 20, 1, 5),
    [SET_WELL_WHEAT]     = SETTING("wellWheat",     "Recipes", "Well, wheat",       "", 0, 20, 1, 5),
    [SET_WELL_CORN]      = SETTING("wellCorn",      "Recipes", "Well, corn",        "", 0, 20, 1, 5),
    [SET_HOUSE_WHEAT]    = SETTING("houseWheat",    "Recipes", "House, wheat",      "", 0, 20, 1, 10),
    [SET_HOUSE_APPLES]   = SETTING("houseApples",   "Recipes", "House, apples",     "", 0, 20, 1, 5),
    [SET_MULE_DANDELIONS] = SETTING("muleDandelions", "Recipes", "Mule, dandelions", "", 0, 20, 1, 10),
    [SET_RABBIT_CARROTS]  = SETTING("rabbitCarrots",  "Recipes", "Rabbit, carrots",  "", 0, 20, 1, 10),

    [SET_HUNGER_TIME]  = SETTING("hungerTime",  "Animals", "Time until an animal is hungry",         "s", 1, 3600, 1, 180),
    [SET_MULE_CARRIES] = SETTING("muleCarries", "Animals", "Cards a mule carries",                   "", 1, 99, 1, 20),
    [SET_MULE_REACH]   = SETTING("muleReach",   "Animals", "Pixels from a field to a mule that gets the harvest", "", 0, 600, 10, 80),
    [SET_MULE_SPEED]   = SETTING("muleSpeed",   "Animals", "Mule speed in pixels per second",        "", 10, 5000, 10, 200),
    [SET_UNLOAD_TIME]  = SETTING("unloadTime",  "Animals", "Time to unload a mule",                  "s", 0, 600, 0.1, 1),
    [SET_RABBIT_TIME]  = SETTING("rabbitTime",  "Animals", "Time for a rabbit to make fertilizer",   "s", 0.1, 3600, 0.1, 30),
    [SET_RABBIT_HOLDS] = SETTING("rabbitHolds", "Animals", "Carrots a rabbit keeps to eat later",    "", 1, 99, 1, 5),
    [SET_RABBIT_SPEED] = SETTING("rabbitSpeed", "Animals", "Rabbit speed in pixels per second",      "", 10, 5000, 10, 160),

    [SET_WAREHOUSE_STORAGE] = SETTING("warehouseStorage", "Storage", "Crops a warehouse can hold", "",  0, 9999, 1, 50),
    [SET_VAULT_STORAGE]     = SETTING("vaultStorage",     "Storage", "Seeds a seed vault can hold", "", 0, 9999, 1, 50),

    [SET_UPGRADE_1]         = SETTING("upgrade1",        "Market", "First upgrade: carrots, apples, sun", "", 0, 9999, 1, 10),
    [SET_UPGRADE_2]         = SETTING("upgrade2",        "Market", "Second upgrade: tools",     "", 0, 9999, 1, 25),
    [SET_SOIL_PRICE]        = SETTING("soilPrice",       "Market", "Soil",                      "", 0, 9999, 1, 3),
    [SET_SUN_PRICE]         = SETTING("sunPrice",        "Market", "Sun",                       "", 0, 9999, 1, 3),
    [SET_WHEAT_SEED_PRICE]  = SETTING("wheatSeedPrice",  "Market", "Wheat seed",                "", 0, 9999, 1, 1),
    [SET_CORN_SEED_PRICE]   = SETTING("cornSeedPrice",   "Market", "Corn seed",                 "", 0, 9999, 1, 1),
    [SET_CARROT_SEED_PRICE] = SETTING("carrotSeedPrice", "Market", "Carrot seed",               "", 0, 9999, 1, 3),
    [SET_APPLE_SEED_PRICE]  = SETTING("appleSeedPrice",  "Market", "Apple seed",                "", 0, 9999, 1, 15),
    [SET_WATERING_CAN_COINS] = SETTING("wateringCanCoins", "Market", "Watering can", "", 0, 9999, 1, 10),
    [SET_HOE_COINS]          = SETTING("hoeCoins",         "Market", "Hoe",          "", 0, 9999, 1, 10),
    [SET_SICKLE_COINS]       = SETTING("sickleCoins",      "Market", "Sickle",       "", 0, 9999, 1, 10),

    [SET_TOOL_REACH] = SETTING("toolReach", "Tools", "Plots per action",              "", 1, 64, 1, 4),
    [SET_TOOL_PLOTS] = SETTING("toolPlots", "Tools", "Plots before a tool wears out", "", 1, 9999, 1, 20),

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
