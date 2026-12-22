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

    [SET_WHEAT_GROW_TIME]   = SETTING("wheatGrowTime",   "Wheat", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_WHEAT_SEEDS_MIN]   = SETTING("wheatSeedsMin",   "Wheat", "Fewest seeds per harvest", "",  0, 99, 1, 1),
    [SET_WHEAT_SEEDS_MAX]   = SETTING("wheatSeedsMax",   "Wheat", "Most seeds per harvest",   "",  0, 99, 1, 3),
    [SET_WHEAT_YIELD]       = SETTING("wheatYield",      "Wheat", "Wheat per harvest",        "",  0, 99, 1, 1),
    [SET_WHEAT_START_SEEDS] = SETTING("wheatStartSeeds", "Wheat", "Seeds on a new farm",      "",  0, 256, 1, 3),

    [SET_CORN_GROW_TIME]   = SETTING("cornGrowTime",   "Corn", "Time to mature",           "s", 0.1, 3600, 0.1, 10),
    [SET_CORN_SEEDS_MIN]   = SETTING("cornSeedsMin",   "Corn", "Fewest seeds per harvest", "",  0, 99, 1, 1),
    [SET_CORN_SEEDS_MAX]   = SETTING("cornSeedsMax",   "Corn", "Most seeds per harvest",   "",  0, 99, 1, 3),
    [SET_CORN_YIELD]       = SETTING("cornYield",      "Corn", "Corn per harvest",         "",  0, 99, 1, 1),
    [SET_CORN_START_SEEDS] = SETTING("cornStartSeeds", "Corn", "Seeds on a new farm",      "",  0, 256, 1, 3),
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
