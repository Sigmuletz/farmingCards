#include "settings.h"

#include <math.h>

#define SETTING(key, group, label, unit, min, max, step, initial) \
    { key, group, label, unit, min, max, step, initial, initial }

static Setting settings[SET_COUNT] = {
    [SET_SPEED_NORMAL] = SETTING("speedNormal", "Game speed", "Normal", "x", 0.1, 100, 0.1, 1),
    [SET_SPEED_FAST]   = SETTING("speedFast",   "Game speed", "Fast",   "x", 0.1, 100, 0.1, 2),
    [SET_SPEED_SUPER]  = SETTING("speedSuper",  "Game speed", "Super",  "x", 0.1, 100, 0.1, 4),

    [SET_SOIL_TIME]  = SETTING("soilTime",  "Cards", "Time to apply soil",    "s", 0, 600, 0.1, 1),
    [SET_SEED_TIME]  = SETTING("seedTime",  "Cards", "Time to plant a seed",  "s", 0, 600, 0.1, 0),
    [SET_WATER_TIME] = SETTING("waterTime", "Cards", "Time to apply water",   "s", 0, 600, 0.1, 1),
    [SET_SUN_TIME]   = SETTING("sunTime",   "Cards", "Time to apply sun",     "s", 0, 600, 0.1, 0),
    [SET_SUN_BOOST]  = SETTING("sunBoost",  "Cards", "Growth speed with sun", "x", 1, 100, 0.1, 2),
    [SET_SUN_CROPS]  = SETTING("sunCrops",  "Cards", "Crops before sun runs out", "", 1, 99, 1, 3),
    [SET_SHOVEL_TIME] = SETTING("shovelTime", "Cards", "Time to remove soil", "s", 0, 600, 0.1, 0),

    [SET_START_COINS] = SETTING("startCoins", "Coins", "Coins on a new farm", "", 0, 9999, 1, 0),

    [SET_WAREHOUSE_CORN]    = SETTING("warehouseCorn",    "Warehouse", "Cost in corn",      "",  0, 9999, 1, 10),
    [SET_WAREHOUSE_COINS]   = SETTING("warehouseCoins",   "Warehouse", "Cost in coins",     "",  0, 9999, 1, 10),
    [SET_WAREHOUSE_TIME]    = SETTING("warehouseTime",    "Warehouse", "Time to build",     "s", 0, 600, 0.1, 10),
    [SET_WAREHOUSE_STORAGE] = SETTING("warehouseStorage", "Warehouse", "Crops it can hold", "",  0, 9999, 1, 50),

    [SET_WATERING_CAN_COINS] = SETTING("wateringCanCoins", "Tools", "Watering can price in coins", "", 0, 9999, 1, 10),
    [SET_HOE_COINS]          = SETTING("hoeCoins",         "Tools", "Hoe price in coins",          "", 0, 9999, 1, 10),
    [SET_SICKLE_COINS]       = SETTING("sickleCoins",      "Tools", "Sickle price in coins",       "", 0, 9999, 1, 10),
    [SET_TOOL_SIZE]          = SETTING("toolSize",         "Tools", "Plots per side (2 is 2x2)",   "", 1, 16, 1, 2),
    [SET_TOOL_PLOTS]         = SETTING("toolPlots",        "Tools", "Plots before a tool wears out", "", 1, 9999, 1, 20),

    [SET_WHEAT_GROW_TIME]   = SETTING("wheatGrowTime",   "Wheat", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_WHEAT_TWO_SEEDS_CHANCE]   = SETTING("wheatTwoSeedsChance",   "Wheat", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_WHEAT_THREE_SEEDS_CHANCE] = SETTING("wheatThreeSeedsChance", "Wheat", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_WHEAT_YIELD]       = SETTING("wheatYield",      "Wheat", "Wheat per harvest",        "",  0, 99, 1, 1),
    [SET_WHEAT_START_SEEDS] = SETTING("wheatStartSeeds", "Wheat", "Seeds on a new farm",      "",  0, 256, 1, 3),
    [SET_WHEAT_COINS]      = SETTING("wheatCoins",     "Wheat", "Coins for 1 wheat",      "", 0, 999, 1, 2),
    [SET_WHEAT_SEED_COINS] = SETTING("wheatSeedCoins", "Wheat", "Coins for 1 wheat seed", "", 0, 999, 1, 1),

    [SET_CORN_GROW_TIME]   = SETTING("cornGrowTime",   "Corn", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_CORN_TWO_SEEDS_CHANCE]   = SETTING("cornTwoSeedsChance",   "Corn", "Chance of 2 seeds", "%", 0, 100, 1, 33),
    [SET_CORN_THREE_SEEDS_CHANCE] = SETTING("cornThreeSeedsChance", "Corn", "Chance of 3 seeds", "%", 0, 100, 1, 15),
    [SET_CORN_YIELD]       = SETTING("cornYield",      "Corn", "Corn per harvest",         "",  0, 99, 1, 1),
    [SET_CORN_START_SEEDS] = SETTING("cornStartSeeds", "Corn", "Seeds on a new farm",      "",  0, 256, 1, 3),
    [SET_CORN_COINS]      = SETTING("cornCoins",     "Corn", "Coins for 1 corn",      "", 0, 999, 1, 2),
    [SET_CORN_SEED_COINS] = SETTING("cornSeedCoins", "Corn", "Coins for 1 corn seed", "", 0, 999, 1, 1),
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
