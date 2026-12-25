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
    SET_SUN_CROPS,
    SET_SHOVEL_TIME,
    SET_SHIFT_CARDS,
    SET_WEED_TIME,
    SET_DANDELION_CHANCE,
    SET_DANDELION_COINS,
    SET_START_COINS,
    // Both buildings have the same settings in the same order, see BuildingSetting().
    SET_WAREHOUSE_CORN,
    SET_WAREHOUSE_COINS,
    SET_WAREHOUSE_TIME,
    SET_WAREHOUSE_STORAGE,
    SET_VAULT_WHEAT,
    SET_VAULT_COINS,
    SET_VAULT_TIME,
    SET_VAULT_STORAGE,
    // Tool prices are in the same order as Tool in farm.h.
    SET_WATERING_CAN_COINS,
    SET_HOE_COINS,
    SET_SICKLE_COINS,
    SET_TOOL_REACH,
    SET_TOOL_PLOTS,
    SET_APPLE_SEED_PRICE,
    // The settings of each crop are in the same order, see CropSetting().
    SET_WHEAT_GROW_TIME,
    SET_WHEAT_TWO_SEEDS_CHANCE,
    SET_WHEAT_THREE_SEEDS_CHANCE,
    SET_WHEAT_YIELD,
    SET_WHEAT_MOST_YIELD,
    SET_WHEAT_START_SEEDS,
    SET_WHEAT_COINS,
    SET_WHEAT_SEED_COINS,
    SET_CORN_GROW_TIME,
    SET_CORN_TWO_SEEDS_CHANCE,
    SET_CORN_THREE_SEEDS_CHANCE,
    SET_CORN_YIELD,
    SET_CORN_MOST_YIELD,
    SET_CORN_START_SEEDS,
    SET_CORN_COINS,
    SET_CORN_SEED_COINS,
    SET_APPLE_GROW_TIME,
    SET_APPLE_TWO_SEEDS_CHANCE,
    SET_APPLE_THREE_SEEDS_CHANCE,
    SET_APPLE_YIELD,
    SET_APPLE_MOST_YIELD,
    SET_APPLE_START_SEEDS,
    SET_APPLE_COINS,
    SET_APPLE_SEED_COINS,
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
