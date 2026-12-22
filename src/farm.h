// The farm rules. Nothing here draws or reads input, so it can be tested alone.
#ifndef FARM_H
#define FARM_H

#include <stdbool.h>

#define FARM_SIZE 16

typedef enum { CROP_WHEAT, CROP_CORN, CROP_COUNT } Crop;

typedef enum {
    CARD_NONE = -1,
    CARD_SOIL,
    CARD_WHEAT_SEED,
    CARD_CORN_SEED,
    CARD_WATER,
    CARD_SUN,
    CARD_SHOVEL,    // Turns empty soil back into grass
    CARD_COUNT
} Card;

typedef enum {
    STAGE_GRASS,
    STAGE_SOIL,     // Ready for a seed
    STAGE_SEEDED,   // Waiting for water
    STAGE_GROWING,
    STAGE_RIPE      // Ready to harvest
} Stage;

typedef struct {
    Stage stage;
    Crop crop;          // Valid from STAGE_SEEDED on
    float growth;       // 0 to 1
    bool sunny;
    Card applying;      // Card being applied, or CARD_NONE
    float applyElapsed;
} Tile;

typedef struct {
    Tile tiles[FARM_SIZE][FARM_SIZE];   // [y][x]
    int seeds[CROP_COUNT];
    int harvested[CROP_COUNT];
    double time;                        // Game seconds since the farm started
    unsigned int random;
} Farm;

typedef struct {
    Crop crop;
    int seeds;
    int yield;
} Harvest;

void FarmReset(Farm *farm, unsigned int randomSeed);
void FarmUpdate(Farm *farm, float seconds);

// Returns NULL if the card can be placed, otherwise the reason it can't.
const char *FarmCheckCard(const Farm *farm, int x, int y, Card card);
bool FarmPlaceCard(Farm *farm, int x, int y, Card card);
bool FarmHarvest(Farm *farm, int x, int y, Harvest *result);

Crop CardCrop(Card card);               // Only for the seed cards
float CardApplyTime(Card card);
int CropSetting(Crop crop, int wheatSetting);

#endif
