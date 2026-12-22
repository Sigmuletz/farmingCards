#include "farm.h"

#include "settings.h"

#include <stddef.h>

Crop CardCrop(Card card)
{
    return (card == CARD_CORN_SEED) ? CROP_CORN : CROP_WHEAT;
}

int CropSetting(Crop crop, int wheatSetting)
{
    return wheatSetting + (int)crop*(SET_CORN_GROW_TIME - SET_WHEAT_GROW_TIME);
}

float CardApplyTime(Card card)
{
    switch (card) {
        case CARD_SOIL: return (float)SettingGet(SET_SOIL_TIME);
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED: return (float)SettingGet(SET_SEED_TIME);
        case CARD_WATER: return (float)SettingGet(SET_WATER_TIME);
        case CARD_SUN: return (float)SettingGet(SET_SUN_TIME);
        case CARD_SHOVEL: return (float)SettingGet(SET_SHOVEL_TIME);
        default: return 0;
    }
}

// 0 to 99, each equally likely
static int RandomPercent(Farm *farm)
{
    // xorshift32
    farm->random ^= farm->random << 13;
    farm->random ^= farm->random >> 17;
    farm->random ^= farm->random << 5;
    return (int)(farm->random % 100);
}

// A harvest always gives at least 1 seed. If the chances add up to more than 100%, 3 seeds goes first.
static int RollSeeds(Farm *farm, Crop crop)
{
    const int three = (int)SettingGet(CropSetting(crop, SET_WHEAT_THREE_SEEDS_CHANCE));
    const int two = (int)SettingGet(CropSetting(crop, SET_WHEAT_TWO_SEEDS_CHANCE));
    const int roll = RandomPercent(farm);
    if (roll < three) return 3;
    return (roll < three + two) ? 2 : 1;
}

void FarmReset(Farm *farm, unsigned int randomSeed)
{
    *farm = (Farm){ .random = randomSeed ? randomSeed : 1 };

    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++)
            farm->tiles[y][x].applying = CARD_NONE;

    for (int crop = 0; crop < CROP_COUNT; crop++)
        farm->seeds[crop] = (int)SettingGet(CropSetting(crop, SET_WHEAT_START_SEEDS));
}

static void FinishApplying(Tile *tile)
{
    switch (tile->applying) {
        case CARD_SOIL: tile->stage = STAGE_SOIL; break;
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED: tile->stage = STAGE_SEEDED; break;
        case CARD_WATER: tile->stage = STAGE_GROWING; break;
        case CARD_SUN: tile->sunny = true; break;
        case CARD_SHOVEL: tile->stage = STAGE_GRASS; break;
        default: break;
    }
    tile->applying = CARD_NONE;
    tile->applyElapsed = 0;
}

static void Grow(Tile *tile, float seconds)
{
    if (tile->stage != STAGE_GROWING) return;

    const float boost = tile->sunny ? (float)SettingGet(SET_SUN_BOOST) : 1;
    tile->growth += seconds*boost/(float)SettingGet(CropSetting(tile->crop, SET_WHEAT_GROW_TIME));

    if (tile->growth >= 1) {
        tile->growth = 1;
        tile->stage = STAGE_RIPE;
        tile->applying = CARD_NONE;
        tile->applyElapsed = 0;
    }
}

static void UpdateTile(Tile *tile, float seconds)
{
    if (tile->applying != CARD_NONE) {
        const float left = CardApplyTime(tile->applying) - tile->applyElapsed;
        if (seconds < left) {
            tile->applyElapsed += seconds;
        } else {
            // Split the step where the card finishes, so growth doesn't depend on the frame rate.
            const float before = (left > 0) ? left : 0;
            Grow(tile, before);
            FinishApplying(tile);
            seconds -= before;
        }
    }
    Grow(tile, seconds);
}

void FarmUpdate(Farm *farm, float seconds)
{
    farm->time += seconds;
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++)
            UpdateTile(&farm->tiles[y][x], seconds);
}

const char *FarmCheckCard(const Farm *farm, int x, int y, Card card)
{
    if (x < 0 || y < 0 || x >= FARM_SIZE || y >= FARM_SIZE) return "Drop cards on the field";

    const Tile *tile = &farm->tiles[y][x];
    if (tile->applying != CARD_NONE) return "Still busy with the last card";
    if (tile->stage == STAGE_RIPE) return "Harvest this crop first";

    switch (card) {
        case CARD_SOIL:
            return (tile->stage == STAGE_GRASS) ? NULL : "There is soil here already";
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
            if (tile->stage == STAGE_GRASS) return "Seeds need soil first";
            if (tile->stage != STAGE_SOIL) return "There is a seed here already";
            return (farm->seeds[CardCrop(card)] > 0) ? NULL : "No seeds left";
        case CARD_WATER:
            if (tile->stage < STAGE_SEEDED) return "Plant a seed first";
            return (tile->stage == STAGE_SEEDED) ? NULL : "Already watered";
        case CARD_SUN:
            if (tile->stage < STAGE_SEEDED) return "Plant a seed first";
            return tile->sunny ? "Already sunny" : NULL;
        case CARD_SHOVEL:
            if (tile->stage == STAGE_GRASS) return "There is no soil to remove";
            return (tile->stage == STAGE_SOIL) ? NULL : "Only empty soil can be removed";
        default:
            return "No card";
    }
}

bool FarmPlaceCard(Farm *farm, int x, int y, Card card)
{
    if (FarmCheckCard(farm, x, y, card) != NULL) return false;

    Tile *tile = &farm->tiles[y][x];
    if (card == CARD_WHEAT_SEED || card == CARD_CORN_SEED) {
        tile->crop = CardCrop(card);
        farm->seeds[tile->crop]--;
    }
    tile->applying = card;
    tile->applyElapsed = 0;
    if (CardApplyTime(card) <= 0) FinishApplying(tile);
    return true;
}

bool FarmHarvest(Farm *farm, int x, int y, Harvest *result)
{
    if (x < 0 || y < 0 || x >= FARM_SIZE || y >= FARM_SIZE) return false;

    Tile *tile = &farm->tiles[y][x];
    if (tile->stage != STAGE_RIPE) return false;

    const Crop crop = tile->crop;
    *result = (Harvest){
        .crop = crop,
        .seeds = RollSeeds(farm, crop),
        .yield = (int)SettingGet(CropSetting(crop, SET_WHEAT_YIELD)),
    };
    farm->seeds[crop] += result->seeds;
    farm->harvested[crop] += result->yield;

    // The soil stays until it is removed with the shovel. The next crop needs its own seed, water and sun.
    *tile = (Tile){ .stage = STAGE_SOIL, .applying = CARD_NONE };
    return true;
}
