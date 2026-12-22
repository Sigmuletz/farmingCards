// Every tunable number in the game. The admin panel is generated from this table.
#ifndef SETTINGS_H
#define SETTINGS_H

typedef enum {
    SET_SPEED_NORMAL,
    SET_SPEED_FAST,
    SET_SPEED_SUPER,
    SET_SOIL_TIME,
    SET_SEED_TIME,
    SET_WATER_TIME,
    SET_SUN_TIME,
    SET_SUN_BOOST,
    // Wheat and corn settings are in the same order, see CropSetting().
    SET_WHEAT_GROW_TIME,
    SET_WHEAT_SEEDS_MIN,
    SET_WHEAT_SEEDS_MAX,
    SET_WHEAT_YIELD,
    SET_WHEAT_START_SEEDS,
    SET_CORN_GROW_TIME,
    SET_CORN_SEEDS_MIN,
    SET_CORN_SEEDS_MAX,
    SET_CORN_YIELD,
    SET_CORN_START_SEEDS,
    SET_COUNT
} SettingId;

typedef struct {
    const char *key;    // Name used for saving, so keep it stable
    const char *group;
    const char *label;
    const char *unit;
    double min, max, step;
    double initial;
    double value;
} Setting;

const Setting *SettingInfo(int id);
double SettingGet(int id);
void SettingSet(int id, double value);  // Clamps to the allowed range

#endif
