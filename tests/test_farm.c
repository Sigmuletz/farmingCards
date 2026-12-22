// Checks the farm rules without a window. Prints each failure and returns 1 if any.
#include "farm.h"
#include "history.h"
#include "settings.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

#define CHECK(condition) \
    do { if (!(condition)) { printf("FAILED line %d: %s\n", __LINE__, #condition); failures++; } } while (0)

static void Run(Farm *farm, float seconds)
{
    const int frames = (int)lroundf(seconds*60);
    for (int i = 0; i < frames; i++) FarmUpdate(farm, 1.0f/60);
}

static void ResetSettings(void)
{
    for (int i = 0; i < SET_COUNT; i++) SettingSet(i, SettingInfo(i)->initial);
}

static void TestGrowing(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 1);
    const Tile *tile = &farm.tiles[0][0];

    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WATER));
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_SOIL));
    Run(&farm, 0.9f);
    CHECK(tile->stage == STAGE_GRASS);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    Run(&farm, 0.2f);
    CHECK(tile->stage == STAGE_SOIL);

    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    CHECK(farm.seeds[CROP_WHEAT] == 2);
    Run(&farm, 30);
    CHECK(tile->stage == STAGE_SEEDED);     // No growth without water

    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WATER));
    Run(&farm, 10.9f);
    CHECK(tile->stage == STAGE_GROWING);
    CHECK(!FarmHarvest(&farm, 0, 0, &harvest));
    Run(&farm, 0.2f);
    CHECK(tile->stage == STAGE_RIPE);

    CHECK(FarmHarvest(&farm, 0, 0, &harvest));
    CHECK(harvest.crop == CROP_WHEAT && harvest.yield == 1);
    CHECK(farm.crops[CROP_WHEAT] == 1 && farm.crops[CROP_CORN] == 0);
    CHECK(farm.seeds[CROP_WHEAT] == 2 + harvest.seeds);
    CHECK(tile->stage == STAGE_SOIL);
}

static void TestSun(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    const Tile *tile = &farm.tiles[3][2];

    FarmPlaceCard(&farm, 2, 3, CARD_SOIL);
    Run(&farm, 1.1f);
    CHECK(!FarmPlaceCard(&farm, 2, 3, CARD_SUN));
    FarmPlaceCard(&farm, 2, 3, CARD_CORN_SEED);
    FarmPlaceCard(&farm, 2, 3, CARD_WATER);
    FarmUpdate(&farm, 5);                   // 1 s of water, then 4 s of growth
    CHECK(fabsf(tile->growth - 0.4f) < 0.001f);
    CHECK(FarmPlaceCard(&farm, 2, 3, CARD_SUN));
    CHECK(!FarmPlaceCard(&farm, 2, 3, CARD_SUN));
    Run(&farm, 2.9f);
    CHECK(tile->stage == STAGE_GROWING);
    Run(&farm, 0.2f);                       // The remaining 6 s took 3 s
    CHECK(tile->stage == STAGE_RIPE);
}

static void TestWaterBeforeSeed(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 1);
    Tile *tile = &farm.tiles[0][0];

    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WATER));         // Not on grass
    tile->stage = STAGE_SOIL;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WATER));
    Run(&farm, 30);
    CHECK(tile->stage == STAGE_SOIL && tile->watered);      // Waits for a seed
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WATER));

    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    CHECK(tile->stage == STAGE_GROWING);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WATER));
    Run(&farm, 10.1f);
    CHECK(FarmHarvest(&farm, 0, 0, &harvest));

    // The water is used up by one crop.
    CHECK(!tile->watered);
    FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED);
    CHECK(tile->stage == STAGE_SEEDED);

    // Removing the soil removes its water and sun.
    *tile = (Tile){ .stage = STAGE_SOIL, .applying = CARD_NONE, .watered = true, .sunCrops = 2 };
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_SHOVEL));
    CHECK(tile->stage == STAGE_GRASS && !tile->watered && tile->sunCrops == 0);
}

static void TestSunLasts(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 1);
    farm.seeds[CROP_WHEAT] = 9;
    Tile *tile = &farm.tiles[0][0];
    tile->stage = STAGE_SOIL;

    // One sun card speeds up 3 crops, and the fourth grows at the normal speed.
    for (int crop = 0; crop < 4; crop++) {
        CHECK(tile->sunCrops == ((crop == 0) ? 0 : 3 - crop));
        FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED);
        CHECK(FarmPlaceCard(&farm, 0, 0, CARD_SUN) == (crop == 0 || crop == 3));
        if (crop == 3) tile->sunCrops = 0;
        FarmPlaceCard(&farm, 0, 0, CARD_WATER);
        Run(&farm, 6.1f);
        CHECK(tile->stage == ((crop < 3) ? STAGE_RIPE : STAGE_GROWING));
        FarmHarvest(&farm, 0, 0, &harvest);
    }

    SettingSet(SET_SUN_CROPS, 1);
    *tile = (Tile){ .stage = STAGE_SEEDED, .applying = CARD_NONE };
    FarmPlaceCard(&farm, 0, 0, CARD_SUN);
    CHECK(tile->sunCrops == 1);
    ResetSettings();
}

static void TestSeedsPerHarvest(void)
{
    Farm farm;
    FarmReset(&farm, 12345);
    int counts[5] = { 0 };

    for (int i = 0; i < 3000; i++) {
        Harvest harvest;
        farm.tiles[0][0] = (Tile){ .stage = STAGE_RIPE, .crop = CROP_CORN, .applying = CARD_NONE };
        FarmHarvest(&farm, 0, 0, &harvest);
        CHECK(harvest.seeds >= 1 && harvest.seeds <= 3);
        if (harvest.seeds >= 1 && harvest.seeds <= 3) counts[harvest.seeds]++;
    }
    // 52%, 33% and 15%, give or take 3 points
    CHECK(abs(counts[1] - 1560) < 90);
    CHECK(abs(counts[2] - 990) < 90);
    CHECK(abs(counts[3] - 450) < 90);
}

static void TestSettings(void)
{
    Farm farm;
    SettingSet(SET_CORN_GROW_TIME, 2);
    SettingSet(SET_SOIL_TIME, 0);
    SettingSet(SET_CORN_START_SEEDS, 7.4);
    FarmReset(&farm, 1);
    CHECK(farm.seeds[CROP_CORN] == 7 && farm.seeds[CROP_WHEAT] == 3);

    FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    CHECK(farm.tiles[0][0].stage == STAGE_SOIL);
    FarmPlaceCard(&farm, 0, 0, CARD_CORN_SEED);
    FarmPlaceCard(&farm, 0, 0, CARD_WATER);
    Run(&farm, 3.1f);
    CHECK(farm.tiles[0][0].stage == STAGE_RIPE);

    SettingSet(SET_CORN_GROW_TIME, -5);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);
    SettingSet(SET_CORN_GROW_TIME, NAN);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);

    // Chances over 100% in total favour 3 seeds.
    Harvest harvest;
    SettingSet(SET_CORN_TWO_SEEDS_CHANCE, 100);
    SettingSet(SET_CORN_THREE_SEEDS_CHANCE, 100);
    FarmHarvest(&farm, 0, 0, &harvest);
    CHECK(harvest.seeds == 3);
    ResetSettings();
}

static void TestShovel(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    Tile *tile = &farm.tiles[0][0];

    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_SHOVEL));
    tile->stage = STAGE_SOIL;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_SHOVEL));
    CHECK(tile->stage == STAGE_GRASS);

    tile->stage = STAGE_SOIL;
    FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_SHOVEL));    // Never destroys a crop
    CHECK(tile->stage == STAGE_SEEDED);

    SettingSet(SET_SHOVEL_TIME, 1);
    tile->stage = STAGE_SOIL;
    FarmPlaceCard(&farm, 0, 0, CARD_SHOVEL);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    Run(&farm, 1.1f);
    CHECK(tile->stage == STAGE_GRASS);
    ResetSettings();
}

static void TestLastSeed(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.seeds[CROP_WHEAT] = 0;
    farm.tiles[0][0].stage = STAGE_SOIL;
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED));
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_CORN_SEED));
    CHECK(!FarmPlaceCard(&farm, FARM_SIZE, 0, CARD_SOIL));
}

static void TestDiscard(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    CHECK(farm.coins == 0);

    // Cards that never run out would be endless coins.
    CHECK(FarmCheckDiscard(&farm, CARD_SOIL) != NULL && FarmDiscard(&farm, CARD_SOIL, 1) == 0);
    CHECK(FarmCheckDiscard(&farm, CARD_WHEAT) != NULL && FarmDiscard(&farm, CARD_WHEAT, 1) == 0);

    farm.crops[CROP_WHEAT] = 5;
    farm.crops[CROP_CORN] = 4;
    CHECK(FarmCheckDiscard(&farm, CARD_WHEAT) == NULL);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_WHEAT));
    CHECK(FarmDiscard(&farm, CARD_WHEAT, 1) == 2);
    CHECK(farm.crops[CROP_WHEAT] == 4 && farm.crops[CROP_CORN] == 4 && farm.coins == 2);
    CHECK(FarmDiscard(&farm, CARD_WHEAT, 99) == 8);
    CHECK(farm.crops[CROP_WHEAT] == 0 && farm.coins == 10);
    CHECK(FarmDiscard(&farm, CARD_CORN, -1) == 0 && farm.crops[CROP_CORN] == 4);

    // One seed of each crop always stays.
    CHECK(FarmDiscardable(&farm, CARD_CORN_SEED) == 2);
    CHECK(FarmDiscard(&farm, CARD_CORN_SEED, 3) == 2);
    CHECK(farm.seeds[CROP_CORN] == 1 && farm.seeds[CROP_WHEAT] == 3 && farm.coins == 12);
    CHECK(FarmCheckDiscard(&farm, CARD_CORN_SEED) != NULL && FarmDiscard(&farm, CARD_CORN_SEED, 1) == 0);

    SettingSet(SET_CORN_COINS, 7);
    SettingSet(SET_WHEAT_SEED_COINS, 5);
    SettingSet(SET_START_COINS, 20);
    CHECK(FarmDiscard(&farm, CARD_CORN, 1) == 7);
    CHECK(FarmDiscard(&farm, CARD_WHEAT_SEED, 1) == 5);
    FarmReset(&farm, 1);
    CHECK(farm.coins == 20 && farm.crops[CROP_CORN] == 0);
    ResetSettings();
}

static void TestWarehouse(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    CHECK(FarmCapacity(&farm) == 0);

    // Both prices are needed, and a refusal costs nothing.
    farm.crops[CROP_CORN] = 9;
    farm.coins = 25;
    CHECK(!FarmPlaceCard(&farm, 3, 0, CARD_WAREHOUSE));
    farm.crops[CROP_CORN] = 12;
    farm.coins = 9;
    CHECK(!FarmPlaceCard(&farm, 3, 0, CARD_WAREHOUSE));
    farm.coins = 25;
    farm.tiles[0][4].stage = STAGE_SEEDED;
    CHECK(!FarmPlaceCard(&farm, 3, 0, CARD_WAREHOUSE));     // The second square is taken
    CHECK(!FarmPlaceCard(&farm, 3, FARM_SIZE, CARD_WAREHOUSE));
    CHECK(farm.crops[CROP_CORN] == 12 && farm.coins == 25);

    farm.tiles[0][4].stage = STAGE_SOIL;
    CHECK(FarmPlaceCard(&farm, 3, 0, CARD_WAREHOUSE));
    CHECK(farm.crops[CROP_CORN] == 2 && farm.coins == 15);
    CHECK(!FarmPlaceCard(&farm, 4, 0, CARD_WHEAT_SEED));
    Run(&farm, 9.9f);
    CHECK(FarmCapacity(&farm) == 0 && FarmHandSize(&farm) == 2);
    Run(&farm, 0.2f);
    CHECK(FarmCapacity(&farm) == 50 && FarmHandSize(&farm) == 0);
    CHECK(farm.tiles[0][3].stage == STAGE_WAREHOUSE && farm.tiles[0][4].stage == STAGE_WAREHOUSE);
    for (int card = 0; card < CARD_COUNT; card++) CHECK(!FarmPlaceCard(&farm, 4, 0, card));

    // The last column shifts the warehouse left, and a second one adds up.
    farm.crops[CROP_CORN] = 10;
    CHECK(FarmPlaceCard(&farm, FARM_SIZE - 1, 5, CARD_WAREHOUSE));
    CHECK(farm.tiles[5][FARM_SIZE - 2].applying == CARD_WAREHOUSE);
    Run(&farm, 10.1f);
    CHECK(FarmCapacity(&farm) == 100);
}

static void HarvestCrop(Farm *farm, Crop crop)
{
    Harvest harvest;
    farm->tiles[0][0] = (Tile){ .stage = STAGE_RIPE, .crop = crop, .applying = CARD_NONE };
    CHECK(FarmHarvest(farm, 0, 0, &harvest));
}

static void TestHand(void)
{
    Farm farm;
    FarmReset(&farm, 1);

    // No limit without a warehouse
    for (int i = 0; i < 300; i++) HarvestCrop(&farm, CROP_WHEAT);
    CHECK(FarmHandSize(&farm) == 300 && FarmStored(&farm) == 0);

    FarmDiscard(&farm, CARD_WHEAT, 260);
    for (int i = 0; i < 20; i++) HarvestCrop(&farm, CROP_CORN);
    CHECK(farm.hand[CROP_WHEAT] == 40 && farm.hand[CROP_CORN] == 20);

    // A finished warehouse takes 50 of the 60 crops
    farm.tiles[5][5] = (Tile){ .stage = STAGE_WAREHOUSE, .applying = CARD_NONE, .part = 0 };
    farm.tiles[5][6] = (Tile){ .stage = STAGE_WAREHOUSE, .applying = CARD_NONE, .part = 1 };
    FarmUpdate(&farm, 0.01f);
    CHECK(farm.hand[CROP_WHEAT] == 0 && farm.hand[CROP_CORN] == 10 && FarmStored(&farm) == 50);
    HarvestCrop(&farm, CROP_WHEAT);
    CHECK(farm.hand[CROP_WHEAT] == 1 && FarmStored(&farm) == 50);

    // The hand is used first, and free space fills from the hand
    FarmDiscard(&farm, CARD_CORN, 4);
    CHECK(farm.hand[CROP_CORN] == 6 && FarmStored(&farm) == 50);
    FarmDiscard(&farm, CARD_WHEAT, 5);
    CHECK(farm.crops[CROP_WHEAT] == 36 && farm.crops[CROP_CORN] == 16);
    CHECK(FarmHandSize(&farm) == 2 && FarmStored(&farm) == 50);

    FarmGive(&farm, 50, 10);
    CHECK(farm.coins >= 50 && farm.crops[CROP_WHEAT] == 46 && farm.crops[CROP_CORN] == 26 && farm.crops[CROP_APPLE] == 10);
    CHECK(FarmHandSize(&farm) == 32 && FarmStored(&farm) == 50);
    FarmDiscard(&farm, CARD_WHEAT, 10);
    FarmDiscard(&farm, CARD_CORN, 10);

    // A smaller warehouse gives crops back and never loses any
    SettingSet(SET_WAREHOUSE_STORAGE, 5);
    FarmUpdate(&farm, 0.01f);
    CHECK(FarmStored(&farm) == 5 && FarmHandSize(&farm) == 57);
    SettingSet(SET_WAREHOUSE_STORAGE, 0);
    FarmUpdate(&farm, 0.01f);
    CHECK(FarmStored(&farm) == 0 && farm.hand[CROP_WHEAT] == 36 && farm.hand[CROP_CORN] == 16);
    ResetSettings();
}

static void TestBuyingTools(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.coins = 9;
    CHECK(!FarmBuyTool(&farm, TOOL_HOE));
    FarmToggleTool(&farm, TOOL_HOE);                        // Can't switch on a tool you don't own
    CHECK(farm.coins == 9 && farm.tools[TOOL_HOE] == TOOL_FOR_SALE);

    farm.coins = 25;
    CHECK(FarmBuyTool(&farm, TOOL_HOE));
    CHECK(farm.coins == 15 && farm.tools[TOOL_HOE] == TOOL_ON);
    CHECK(farm.tools[TOOL_WATERING_CAN] == TOOL_FOR_SALE && farm.tools[TOOL_SICKLE] == TOOL_FOR_SALE);
    CHECK(farm.toolPlots[TOOL_HOE] == 20);

    // Another one adds up, and doesn't switch the tool on.
    FarmToggleTool(&farm, TOOL_HOE);
    CHECK(FarmBuyTool(&farm, TOOL_HOE) && farm.coins == 5);
    CHECK(farm.toolPlots[TOOL_HOE] == 40 && farm.tools[TOOL_HOE] == TOOL_OFF);
    CHECK(!FarmBuyTool(&farm, TOOL_HOE) && farm.toolPlots[TOOL_HOE] == 40);

    farm.coins = 15;
    SettingSet(SET_SICKLE_COINS, 15);
    CHECK(FarmBuyTool(&farm, TOOL_SICKLE) && farm.coins == 0);
    ResetSettings();
}

static void TestToolBlocks(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++) farm.tiles[y][x].stage = STAGE_SOIL;
    farm.seeds[CROP_WHEAT] = 9;
    for (int tool = 0; tool < TOOL_COUNT; tool++) farm.toolPlots[tool] = 99;

    // One square without the tools, four with them.
    CHECK(FarmPlaceBlock(&farm, 0, 0, CARD_WHEAT_SEED) == 1);
    farm.tools[TOOL_HOE] = TOOL_ON;
    CHECK(FarmPlaceBlock(&farm, 4, 4, CARD_WHEAT_SEED) == 4 && farm.seeds[CROP_WHEAT] == 4);
    CHECK(farm.tiles[5][5].stage == STAGE_SEEDED && farm.tiles[4][6].stage == STAGE_SOIL);
    CHECK(FarmPlaceBlock(&farm, 4, 4, CARD_WHEAT_SEED) == 0 && farm.seeds[CROP_WHEAT] == 4);
    CHECK(FarmPlaceBlock(&farm, 5, 5, CARD_WHEAT_SEED) == 3);   // Skips the planted square

    // The last seed goes to the square under the pointer, also when the edge shifts the block.
    CHECK(FarmPlaceBlock(&farm, FARM_SIZE - 1, FARM_SIZE - 1, CARD_WHEAT_SEED) == 1);
    CHECK(farm.tiles[FARM_SIZE - 1][FARM_SIZE - 1].stage == STAGE_SEEDED && farm.seeds[CROP_WHEAT] == 0);
    CHECK(FarmPlaceBlock(&farm, 10, 10, CARD_WHEAT_SEED) == 0);
    CHECK(FarmPlaceBlock(&farm, FARM_SIZE, 0, CARD_CORN_SEED) == 0 && FarmPlaceBlock(&farm, -1, 0, CARD_CORN_SEED) == 0);

    CHECK(FarmPlaceBlock(&farm, 4, 4, CARD_WATER) == 1);        // The hoe doesn't spread water
    farm.tools[TOOL_WATERING_CAN] = TOOL_ON;
    CHECK(FarmPlaceBlock(&farm, 4, 4, CARD_WATER) == 3);
    Run(&farm, 1.1f);
    CHECK(FarmPlaceBlock(&farm, 4, 4, CARD_SUN) == 1);          // No tool spreads sun

    Block block = FarmBlock(&farm, FARM_SIZE - 1, 3, TOOL_SICKLE);
    CHECK(block.x == FARM_SIZE - 1 && block.y == 3 && block.size == 1);
    farm.tools[TOOL_SICKLE] = TOOL_ON;
    block = FarmBlock(&farm, FARM_SIZE - 1, 3, TOOL_SICKLE);
    CHECK(block.x == FARM_SIZE - 2 && block.y == 3 && block.size == 2);
    SettingSet(SET_TOOL_SIZE, 16);
    block = FarmBlock(&farm, 7, 7, TOOL_SICKLE);
    CHECK(block.x == 0 && block.y == 0 && block.size == 16);
    ResetSettings();
}

static void TestToolWear(void)
{
    Farm farm;
    Harvest harvests[CROP_COUNT];
    FarmReset(&farm, 1);
    farm.coins = 30;
    farm.seeds[CROP_WHEAT] = 99;
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++) farm.tiles[y][x].stage = STAGE_SOIL;

    // Only the plots it works on count.
    FarmBuyTool(&farm, TOOL_HOE);
    CHECK(FarmPlaceBlock(&farm, 0, 0, CARD_WHEAT_SEED) == 4 && farm.toolPlots[TOOL_HOE] == 16);
    CHECK(FarmPlaceBlock(&farm, 0, 0, CARD_WHEAT_SEED) == 0 && farm.toolPlots[TOOL_HOE] == 16);
    CHECK(FarmPlaceBlock(&farm, 1, 0, CARD_WHEAT_SEED) == 2 && farm.toolPlots[TOOL_HOE] == 14);
    farm.tiles[0][0].stage = STAGE_SOIL;
    CHECK(FarmPlaceBlock(&farm, 0, 0, CARD_WHEAT_SEED) == 1 && farm.toolPlots[TOOL_HOE] == 13);
    FarmToggleTool(&farm, TOOL_HOE);
    CHECK(FarmPlaceBlock(&farm, 0, 4, CARD_WHEAT_SEED) == 1 && farm.toolPlots[TOOL_HOE] == 13);
    FarmToggleTool(&farm, TOOL_HOE);

    // With fewer plots left than the block has, the one under the pointer goes first.
    for (int i = 0; i < 3; i++) FarmPlaceBlock(&farm, i*2, 8, CARD_WHEAT_SEED);
    CHECK(farm.toolPlots[TOOL_HOE] == 1);
    CHECK(FarmPlaceBlock(&farm, FARM_SIZE - 1, FARM_SIZE - 1, CARD_WHEAT_SEED) == 1);
    CHECK(farm.tiles[FARM_SIZE - 1][FARM_SIZE - 1].stage == STAGE_SEEDED);
    CHECK(farm.tools[TOOL_HOE] == TOOL_FOR_SALE);
    CHECK(FarmPlaceBlock(&farm, 8, 8, CARD_WHEAT_SEED) == 1);

    SettingSet(SET_TOOL_PLOTS, 3);
    CHECK(FarmBuyTool(&farm, TOOL_SICKLE) && farm.toolPlots[TOOL_SICKLE] == 3);
    farm.tiles[12][0] = (Tile){ .stage = STAGE_RIPE, .crop = CROP_WHEAT, .applying = CARD_NONE };
    farm.tiles[12][1] = farm.tiles[13][0] = farm.tiles[12][0];
    farm.tiles[13][1] = (Tile){ .stage = STAGE_RIPE, .crop = CROP_CORN, .applying = CARD_NONE };
    CHECK(FarmHarvestBlock(&farm, FarmBlock(&farm, 0, 12, TOOL_SICKLE), 1, 13, harvests) == 3);
    CHECK(harvests[CROP_WHEAT].yield == 2 && harvests[CROP_CORN].yield == 1);
    CHECK(farm.tiles[13][0].stage == STAGE_RIPE && farm.tools[TOOL_SICKLE] == TOOL_FOR_SALE);
    CHECK(FarmHarvestBlock(&farm, FarmBlock(&farm, 0, 13, TOOL_SICKLE), 0, 13, harvests) == 1);
    ResetSettings();
}

static void TestApples(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 12345);
    Tile *tile = &farm.tiles[0][0];
    CHECK(farm.seeds[CROP_APPLE] == 0);

    // The market
    farm.coins = 14;
    CHECK(!FarmBuyAppleSeed(&farm) && farm.coins == 14 && farm.seeds[CROP_APPLE] == 0);
    farm.coins = 31;
    CHECK(FarmBuyAppleSeed(&farm) && FarmBuyAppleSeed(&farm) && !FarmBuyAppleSeed(&farm));
    CHECK(farm.coins == 1 && farm.seeds[CROP_APPLE] == 2);
    CHECK(farm.gained.seeds[CROP_APPLE] == 2);

    // 1 s of water, then 30 s of growth. The tree is gone after the harvest.
    tile->stage = STAGE_SOIL;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_APPLE_SEED));
    CHECK(tile->crop == CROP_APPLE && farm.seeds[CROP_APPLE] == 1);
    FarmPlaceCard(&farm, 0, 0, CARD_WATER);
    Run(&farm, 30.9f);
    CHECK(tile->stage == STAGE_GROWING);
    Run(&farm, 0.2f);
    CHECK(FarmHarvest(&farm, 0, 0, &harvest));
    CHECK(tile->stage == STAGE_SOIL && farm.crops[CROP_APPLE] == harvest.yield);
    CHECK(farm.seeds[CROP_APPLE] == 1 + harvest.seeds);
    CHECK(farm.gained.crops[CROP_APPLE] == harvest.yield && farm.gained.seeds[CROP_APPLE] == 2 + harvest.seeds);

    // 2 to 5 apples and 1 or 2 seeds, each equally often
    int apples[6] = { 0 };
    int seeds[3] = { 0 };
    for (int i = 0; i < 4000; i++) {
        *tile = (Tile){ .stage = STAGE_RIPE, .crop = CROP_APPLE, .applying = CARD_NONE };
        FarmHarvest(&farm, 0, 0, &harvest);
        const bool inRange = harvest.yield >= 2 && harvest.yield <= 5 && harvest.seeds >= 1 && harvest.seeds <= 2;
        CHECK(inRange);
        if (!inRange) continue;
        apples[harvest.yield]++;
        seeds[harvest.seeds]++;
    }
    for (int i = 2; i <= 5; i++) CHECK(abs(apples[i] - 1000) < 120);
    CHECK(abs(seeds[1] - 2000) < 150);

    farm.coins = 0;
    CHECK(CropCard(CROP_APPLE) == CARD_APPLE && CardCrop(CARD_APPLE) == CROP_APPLE);
    CHECK(FarmDiscard(&farm, CARD_APPLE, 2) == 6 && FarmDiscard(&farm, CARD_APPLE_SEED, 1) == 5);

    // With the most below the least, the least counts.
    SettingSet(SET_APPLE_MOST_YIELD, 1);
    *tile = (Tile){ .stage = STAGE_RIPE, .crop = CROP_APPLE, .applying = CARD_NONE };
    FarmHarvest(&farm, 0, 0, &harvest);
    CHECK(harvest.yield == 2);
    ResetSettings();
}

// Owning plus using has to match gaining, whatever happens on the farm.
static void TestTotals(void)
{
    static History history;
    Farm farm;
    Harvest harvest;
    SettingSet(SET_START_COINS, 5);
    FarmReset(&farm, 1);
    HistoryReset(&history, &farm);
    CHECK(history.samples[0].owned.seeds[CROP_WHEAT] == 3 && history.samples[0].used.seeds[CROP_WHEAT] == 0);
    CHECK(history.samples[0].gained.coins == 5 && history.samples[0].used.coins == 0);

    FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    CHECK(!FarmPlaceCard(&farm, 0, 0, CARD_SOIL));      // A card that can't be placed doesn't count
    Run(&farm, 1.1f);
    FarmPlaceCard(&farm, 0, 0, CARD_WHEAT_SEED);
    FarmPlaceCard(&farm, 0, 0, CARD_WATER);
    Run(&farm, 11.1f);
    CHECK(FarmHarvest(&farm, 0, 0, &harvest));

    Sample sample = HistorySample(&farm);
    CHECK(sample.cardsUsed[CARD_SOIL] == 1 && sample.cardsUsed[CARD_WATER] == 1 && sample.cardsUsed[CARD_SUN] == 0);
    CHECK(sample.gained.crops[CROP_WHEAT] == 1 && sample.owned.crops[CROP_WHEAT] == 1);
    CHECK(sample.gained.seeds[CROP_WHEAT] == 3 + harvest.seeds && sample.used.seeds[CROP_WHEAT] == 1);

    FarmDiscard(&farm, CARD_WHEAT, 1);
    FarmGive(&farm, 50, 10);
    FarmPlaceCard(&farm, 5, 5, CARD_WAREHOUSE);
    FarmBuyTool(&farm, TOOL_WATERING_CAN);
    for (int x = 0; x < 2; x++) FarmPlaceCard(&farm, x, 8, CARD_SOIL);
    Run(&farm, 1.1f);
    CHECK(FarmPlaceBlock(&farm, 0, 8, CARD_WATER) == 2);

    sample = HistorySample(&farm);
    CHECK(sample.gained.crops[CROP_WHEAT] == 11 && sample.used.crops[CROP_WHEAT] == 1);
    CHECK(sample.used.crops[CROP_CORN] == 10 && sample.owned.crops[CROP_CORN] == 0);
    CHECK(sample.gained.coins == 57 && sample.used.coins == 20 && sample.owned.coins == 37);
    CHECK(sample.toolPlotsUsed[TOOL_WATERING_CAN] == 2);

    // Gifts, planting and failed trades are not trades.
    FarmDiscard(&farm, CARD_CORN_SEED, 2);
    CHECK(FarmDiscard(&farm, CARD_CORN_SEED, 1) == 0);
    CHECK(FarmBuyAppleSeed(&farm) && FarmBuyAppleSeed(&farm) && !FarmBuyAppleSeed(&farm));
    const Trades trades = HistorySample(&farm).trades;
    CHECK(trades.sold[CARD_WHEAT].count == 1 && trades.sold[CARD_WHEAT].coins == 2);
    CHECK(trades.sold[CARD_CORN_SEED].count == 2 && trades.sold[CARD_CORN_SEED].coins == 2);
    CHECK(trades.sold[CARD_WHEAT_SEED].count == 0 && trades.boughtTools[TOOL_HOE].count == 0);
    CHECK(trades.boughtCards[CARD_WAREHOUSE].count == 1 && trades.boughtCards[CARD_WAREHOUSE].coins == 10);
    CHECK(trades.boughtTools[TOOL_WATERING_CAN].count == 1 && trades.boughtTools[TOOL_WATERING_CAN].coins == 10);
    CHECK(trades.boughtCards[CARD_APPLE_SEED].count == 2 && trades.boughtCards[CARD_APPLE_SEED].coins == 30);
    ResetSettings();
}

static void TestHistoryLength(void)
{
    static History history;
    Farm farm;
    FarmReset(&farm, 1);
    HistoryReset(&history, &farm);

    for (int second = 1; second < HISTORY_SAMPLES; second++) {
        FarmUpdate(&farm, 0.5f);
        HistoryUpdate(&history, &farm);     // Too soon for a sample
        FarmUpdate(&farm, 0.5f);
        HistoryUpdate(&history, &farm);
    }
    CHECK(history.count == HISTORY_SAMPLES && history.interval == 1);

    // A long game keeps its start and stays in order.
    for (int second = 0; second < 5000; second++) {
        FarmUpdate(&farm, 1);
        HistoryUpdate(&history, &farm);
        CHECK(history.count <= HISTORY_SAMPLES);
    }
    CHECK(history.samples[0].time == 0);
    CHECK(history.interval == 32 && history.count > HISTORY_SAMPLES/2);
    for (int i = 1; i < history.count; i++)
        CHECK(history.samples[i].time - history.samples[i - 1].time == history.interval);
    CHECK(farm.time - history.samples[history.count - 1].time < history.interval);
}

int main(void)
{
    TestGrowing();
    TestSun();
    TestSunLasts();
    TestWaterBeforeSeed();
    TestSeedsPerHarvest();
    TestSettings();
    TestShovel();
    TestLastSeed();
    TestDiscard();
    TestWarehouse();
    TestHand();
    TestBuyingTools();
    TestToolBlocks();
    TestToolWear();
    TestApples();
    TestTotals();
    TestHistoryLength();
    printf(failures ? "%d checks failed\n" : "All farm checks passed\n", failures);
    return failures ? 1 : 0;
}
