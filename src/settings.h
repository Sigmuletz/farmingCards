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
    SET_FERTILIZER_TIME,
    SET_FERTILIZER_CROPS,
    SET_HARVEST_TIME,
    SET_WEEDING_TIME,
    SET_SHIFT_CARDS,
    SET_WEED_TIME,
    SET_DANDELION_CHANCE,
    SET_DANDELION_COINS,
    SET_START_COINS,
    SET_START_SOIL,
    SET_START_WATER,
    SET_WELL_TIME,
    SET_HOP_SPEED,
    SET_FARMER_CARRIES,
    SET_BUILD_TIME,
    SET_HAT_TIME,
    SET_HAT_WHEAT,
    SET_WAREHOUSE_CORN,
    SET_VAULT_WHEAT,
    SET_VAULT_CORN,
    SET_WELL_WHEAT,
    SET_WELL_CORN,
    SET_HOUSE_WHEAT,
    SET_HOUSE_APPLES,
    SET_MULE_DANDELIONS,
    SET_RABBIT_CARROTS,
    SET_HUNGER_TIME,
    SET_MULE_CARRIES,
    SET_MULE_REACH,
    SET_MULE_SPEED,
    SET_UNLOAD_TIME,
    SET_RABBIT_TIME,
    SET_RABBIT_HOLDS,
    SET_RABBIT_SPEED,
    SET_WAREHOUSE_STORAGE,
    SET_VAULT_STORAGE,
    // Market prices
    SET_UPGRADE_1,
    SET_UPGRADE_2,
    SET_SOIL_PRICE,
    SET_SUN_PRICE,
    SET_WHEAT_SEED_PRICE,       // In the same order as Crop
    SET_CORN_SEED_PRICE,
    SET_CARROT_SEED_PRICE,
    SET_APPLE_SEED_PRICE,
    SET_WATERING_CAN_COINS,     // In the same order as Tool
    SET_HOE_COINS,
    SET_SICKLE_COINS,
    SET_TOOL_REACH,
    SET_TOOL_PLOTS,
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
    SET_CARROT_GROW_TIME,
    SET_CARROT_TWO_SEEDS_CHANCE,
    SET_CARROT_THREE_SEEDS_CHANCE,
    SET_CARROT_YIELD,
    SET_CARROT_MOST_YIELD,
    SET_CARROT_START_SEEDS,
    SET_CARROT_COINS,
    SET_CARROT_SEED_COINS,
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
