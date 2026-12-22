#include "farm.h"

#include "settings.h"

#include <stddef.h>

bool IsSeedCard(Card card)
{
    return card >= CARD_WHEAT_SEED && card <= CARD_APPLE_SEED;
}

bool IsCropCard(Card card)
{
    return card >= CARD_WHEAT && card <= CARD_APPLE;
}

Crop CardCrop(Card card)
{
    // Both groups of cards are in the same order as Crop.
    return (Crop)(card - (IsSeedCard(card) ? CARD_WHEAT_SEED : CARD_WHEAT));
}

Card CropCard(Crop crop)
{
    return (Card)(CARD_WHEAT + (int)crop);
}

Tool CardTool(Card card)
{
    if (card == CARD_WATER) return TOOL_WATERING_CAN;
    return IsSeedCard(card) ? TOOL_HOE : TOOL_NONE;
}

int ToolCoins(Tool tool)
{
    return (int)SettingGet(SET_WATERING_CAN_COINS + (int)tool);
}

int CropSetting(Crop crop, int wheatSetting)
{
    return wheatSetting + (int)crop*(SET_CORN_GROW_TIME - SET_WHEAT_GROW_TIME);
}

int CardCoins(Card card)
{
    if (IsSeedCard(card)) return (int)SettingGet(CropSetting(CardCrop(card), SET_WHEAT_SEED_COINS));
    if (IsCropCard(card)) return (int)SettingGet(CropSetting(CardCrop(card), SET_WHEAT_COINS));
    return 0;
}

float CardApplyTime(Card card)
{
    switch (card) {
        case CARD_SOIL: return (float)SettingGet(SET_SOIL_TIME);
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_APPLE_SEED: return (float)SettingGet(SET_SEED_TIME);
        case CARD_WATER: return (float)SettingGet(SET_WATER_TIME);
        case CARD_SUN: return (float)SettingGet(SET_SUN_TIME);
        case CARD_SHOVEL: return (float)SettingGet(SET_SHOVEL_TIME);
        case CARD_WAREHOUSE: return (float)SettingGet(SET_WAREHOUSE_TIME);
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

// Every amount from the least to the most is equally likely.
static int RollYield(Farm *farm, Crop crop)
{
    const int least = (int)SettingGet(CropSetting(crop, SET_WHEAT_YIELD));
    const int most = (int)SettingGet(CropSetting(crop, SET_WHEAT_MOST_YIELD));
    if (most <= least) return least;
    return least + RandomPercent(farm)*(most - least + 1)/100;
}

// Everything the farm gets goes through these, so the totals stay right.
static void GainCrops(Farm *farm, Crop crop, int count)
{
    farm->crops[crop] += count;
    farm->hand[crop] += count;      // Call FillWarehouses() after this
    farm->gained.crops[crop] += count;
}

static void GainSeeds(Farm *farm, Crop crop, int count)
{
    farm->seeds[crop] += count;
    farm->gained.seeds[crop] += count;
}

static void GainCoins(Farm *farm, int count)
{
    farm->coins += count;
    farm->gained.coins += count;
}

static void CountTrade(Trade *trade, int count, int coins)
{
    trade->count += count;
    trade->coins += coins;
}

void FarmReset(Farm *farm, unsigned int randomSeed)
{
    *farm = (Farm){ .random = randomSeed ? randomSeed : 1 };
    GainCoins(farm, (int)SettingGet(SET_START_COINS));

    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++)
            farm->tiles[y][x].applying = CARD_NONE;

    for (int crop = 0; crop < CROP_COUNT; crop++)
        GainSeeds(farm, crop, (int)SettingGet(CropSetting(crop, SET_WHEAT_START_SEEDS)));
}

static void FinishApplying(Tile *tile)
{
    switch (tile->applying) {
        case CARD_SOIL: tile->stage = STAGE_SOIL; break;
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_APPLE_SEED:
            tile->stage = tile->watered ? STAGE_GROWING : STAGE_SEEDED;
            tile->watered = false;
            break;
        case CARD_WATER:
            if (tile->stage == STAGE_SOIL) tile->watered = true;
            else tile->stage = STAGE_GROWING;
            break;
        case CARD_SUN: tile->sunCrops = (int)SettingGet(SET_SUN_CROPS); break;
        case CARD_SHOVEL:
        case CARD_WAREHOUSE:
            tile->stage = (tile->applying == CARD_SHOVEL) ? STAGE_GRASS : STAGE_WAREHOUSE;
            tile->watered = false;
            tile->sunCrops = 0;
            break;
        default: break;
    }
    tile->applying = CARD_NONE;
    tile->applyElapsed = 0;
}

static void StartApplying(Tile *tile, Card card)
{
    tile->applying = card;
    tile->applyElapsed = 0;
    if (CardApplyTime(card) <= 0) FinishApplying(tile);
}

static void Grow(Tile *tile, float seconds)
{
    if (tile->stage != STAGE_GROWING) return;

    const float boost = (tile->sunCrops > 0) ? (float)SettingGet(SET_SUN_BOOST) : 1;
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

static int CountCrops(const int crops[CROP_COUNT])
{
    int count = 0;
    for (int crop = 0; crop < CROP_COUNT; crop++) count += crops[crop];
    return count;
}

int FarmHandSize(const Farm *farm)
{
    return CountCrops(farm->hand);
}

int FarmStored(const Farm *farm)
{
    return CountCrops(farm->crops) - FarmHandSize(farm);
}

int FarmCapacity(const Farm *farm)
{
    int warehouses = 0;
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++)
            if (farm->tiles[y][x].stage == STAGE_WAREHOUSE && farm->tiles[y][x].part == 0) warehouses++;
    return warehouses*(int)SettingGet(SET_WAREHOUSE_STORAGE);
}

// Moves crops from the hand into free warehouse space, or back out if the warehouses got smaller in Admin.
static void FillWarehouses(Farm *farm)
{
    int room = FarmCapacity(farm) - FarmStored(farm);
    for (int crop = 0; crop < CROP_COUNT && room != 0; crop++) {
        int moved = room;
        if (moved > farm->hand[crop]) moved = farm->hand[crop];
        if (moved < farm->hand[crop] - farm->crops[crop]) moved = farm->hand[crop] - farm->crops[crop];
        farm->hand[crop] -= moved;
        room -= moved;
    }
}

// Crops leave the hand before the warehouses.
static void SpendCrops(Farm *farm, Crop crop, int count)
{
    farm->crops[crop] -= count;
    farm->hand[crop] = (farm->hand[crop] > count) ? farm->hand[crop] - count : 0;
    FillWarehouses(farm);
}

void FarmGive(Farm *farm, int coins, int cropsOfEach)
{
    GainCoins(farm, coins);
    for (int crop = 0; crop < CROP_COUNT; crop++) GainCrops(farm, crop, cropsOfEach);
    FillWarehouses(farm);
}

void FarmUpdate(Farm *farm, float seconds)
{
    farm->time += seconds;
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++)
            UpdateTile(&farm->tiles[y][x], seconds);
    FillWarehouses(farm);   // A warehouse may be finished now
}

int WarehouseLeft(int x)
{
    // On the last column the warehouse shifts left to stay on the field.
    return (x > FARM_SIZE - WAREHOUSE_TILES) ? FARM_SIZE - WAREHOUSE_TILES : x;
}

static const char *CheckWarehouse(const Farm *farm, int x, int y)
{
    for (int part = 0; part < WAREHOUSE_TILES; part++) {
        const Tile *tile = &farm->tiles[y][WarehouseLeft(x) + part];
        const bool empty = tile->stage == STAGE_GRASS || tile->stage == STAGE_SOIL;
        if (!empty || tile->applying != CARD_NONE) return "A warehouse needs 2 empty squares";
    }
    if (farm->crops[CROP_CORN] < (int)SettingGet(SET_WAREHOUSE_CORN)) return "Not enough corn for a warehouse";
    if (farm->coins < (int)SettingGet(SET_WAREHOUSE_COINS)) return "Not enough coins for a warehouse";
    return NULL;
}

const char *FarmCheckCard(const Farm *farm, int x, int y, Card card)
{
    if (x < 0 || y < 0 || x >= FARM_SIZE || y >= FARM_SIZE) return "Drop cards on the field";
    if (IsCropCard(card)) return "Crops go on the discard pile";

    if (card == CARD_WAREHOUSE) return CheckWarehouse(farm, x, y);

    const Tile *tile = &farm->tiles[y][x];
    if (tile->applying != CARD_NONE) return "Still busy with the last card";
    if (tile->stage == STAGE_RIPE) return "Harvest this crop first";
    if (tile->stage == STAGE_WAREHOUSE) return "There is a warehouse here";

    switch (card) {
        case CARD_SOIL:
            return (tile->stage == STAGE_GRASS) ? NULL : "There is soil here already";
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_APPLE_SEED:
            if (tile->stage == STAGE_GRASS) return "Seeds need soil first";
            if (tile->stage != STAGE_SOIL) return "There is a seed here already";
            return (farm->seeds[CardCrop(card)] > 0) ? NULL : "No seeds left";
        case CARD_WATER:
            if (tile->stage == STAGE_GRASS) return "Water needs soil first";
            return (tile->stage == STAGE_GROWING || tile->watered) ? "Already watered" : NULL;
        case CARD_SUN:
            if (tile->stage < STAGE_SEEDED) return "Plant a seed first";
            return (tile->sunCrops > 0) ? "Already sunny" : NULL;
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
    farm->cardsUsed[card]++;

    if (card == CARD_WAREHOUSE) {
        SpendCrops(farm, CROP_CORN, (int)SettingGet(SET_WAREHOUSE_CORN));
        farm->coins -= (int)SettingGet(SET_WAREHOUSE_COINS);
        CountTrade(&farm->trades.boughtCards[card], 1, (int)SettingGet(SET_WAREHOUSE_COINS));
        for (int part = 0; part < WAREHOUSE_TILES; part++) {
            Tile *tile = &farm->tiles[y][WarehouseLeft(x) + part];
            tile->part = part;
            StartApplying(tile, card);
        }
        return true;
    }

    Tile *tile = &farm->tiles[y][x];
    if (IsSeedCard(card)) {
        tile->crop = CardCrop(card);
        farm->seeds[tile->crop]--;
    }
    StartApplying(tile, card);
    return true;
}

const char *FarmCheckBuyTool(const Farm *farm, Tool tool)
{
    return (farm->coins >= ToolCoins(tool)) ? NULL : "Not enough coins for this tool";
}

bool FarmBuyTool(Farm *farm, Tool tool)
{
    if (FarmCheckBuyTool(farm, tool) != NULL) return false;
    farm->coins -= ToolCoins(tool);
    CountTrade(&farm->trades.boughtTools[tool], 1, ToolCoins(tool));
    if (farm->tools[tool] == TOOL_FOR_SALE) {
        farm->tools[tool] = TOOL_ON;
        farm->toolPlots[tool] = 0;
    }
    farm->toolPlots[tool] += (int)SettingGet(SET_TOOL_PLOTS);
    return true;
}

void FarmToggleTool(Farm *farm, Tool tool)
{
    if (farm->tools[tool] == TOOL_FOR_SALE) return;
    farm->tools[tool] = (farm->tools[tool] == TOOL_ON) ? TOOL_OFF : TOOL_ON;
}

const char *FarmCheckBuyAppleSeed(const Farm *farm)
{
    return (farm->coins >= (int)SettingGet(SET_APPLE_SEED_PRICE)) ? NULL : "Not enough coins for an apple seed";
}

bool FarmBuyAppleSeed(Farm *farm)
{
    if (FarmCheckBuyAppleSeed(farm) != NULL) return false;
    farm->coins -= (int)SettingGet(SET_APPLE_SEED_PRICE);
    CountTrade(&farm->trades.boughtCards[CARD_APPLE_SEED], 1, (int)SettingGet(SET_APPLE_SEED_PRICE));
    GainSeeds(farm, CROP_APPLE, 1);
    return true;
}

// Every tile the tool worked on counts, so a small action costs less than a full block.
static void WearTool(Farm *farm, Tool tool, int tiles)
{
    if (tool == TOOL_NONE || farm->tools[tool] != TOOL_ON) return;
    farm->toolPlots[tool] -= tiles;
    farm->toolPlotsUsed[tool] += tiles;
    if (farm->toolPlots[tool] <= 0) farm->tools[tool] = TOOL_FOR_SALE;
}

Block FarmBlock(const Farm *farm, int x, int y, Tool tool)
{
    const bool on = tool != TOOL_NONE && farm->tools[tool] == TOOL_ON;
    const int size = on ? (int)SettingGet(SET_TOOL_SIZE) : 1;
    // At the right and bottom edges the block shifts to stay on the field.
    const int last = FARM_SIZE - size;
    return (Block){ (x > last) ? last : x, (y > last) ? last : y, size };
}

void FarmBlockTile(Block block, int x, int y, int index, int *tileX, int *tileY)
{
    const int first = (y - block.y)*block.size + x - block.x;
    if (index == 0) index = first;
    else if (index <= first) index--;
    *tileX = block.x + index%block.size;
    *tileY = block.y + index/block.size;
}

int FarmToolReach(const Farm *farm, Tool tool)
{
    return (tool != TOOL_NONE && farm->tools[tool] == TOOL_ON) ? farm->toolPlots[tool] : 1;
}

const char *FarmCheckBlock(const Farm *farm, int x, int y, Card card)
{
    // The tile under the pointer gives the reason if no tile can take the card.
    const char *problem = FarmCheckCard(farm, x, y, card);
    if (problem == NULL || x < 0 || y < 0 || x >= FARM_SIZE || y >= FARM_SIZE) return problem;

    const Block block = FarmBlock(farm, x, y, CardTool(card));
    for (int row = block.y; row < block.y + block.size; row++)
        for (int column = block.x; column < block.x + block.size; column++)
            if (FarmCheckCard(farm, column, row, card) == NULL) return NULL;
    return problem;
}

int FarmPlaceBlock(Farm *farm, int x, int y, Card card)
{
    if (FarmCheckBlock(farm, x, y, card) != NULL) return 0;

    // The tile under the pointer goes first, in case the seeds or the tool run out before the last one.
    const Tool tool = CardTool(card);
    const Block block = FarmBlock(farm, x, y, tool);
    const int reach = FarmToolReach(farm, tool);
    int placed = 0;
    for (int i = 0; i < block.size*block.size && placed < reach; i++) {
        int column, row;
        FarmBlockTile(block, x, y, i, &column, &row);
        if (FarmPlaceCard(farm, column, row, card)) placed++;
    }
    WearTool(farm, tool, placed);
    return placed;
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
        .yield = RollYield(farm, crop),
    };
    GainSeeds(farm, crop, result->seeds);
    GainCrops(farm, crop, result->yield);
    FillWarehouses(farm);

    // The soil stays until it is removed with the shovel, and the sun until it runs out.
    // The next crop needs its own seed and water.
    const int sunCrops = (tile->sunCrops > 0) ? tile->sunCrops - 1 : 0;
    *tile = (Tile){ .stage = STAGE_SOIL, .applying = CARD_NONE, .sunCrops = sunCrops };
    return true;
}

int FarmHarvestBlock(Farm *farm, Block block, int x, int y, Harvest results[CROP_COUNT])
{
    for (int crop = 0; crop < CROP_COUNT; crop++) results[crop] = (Harvest){ .crop = crop };

    const int reach = FarmToolReach(farm, TOOL_SICKLE);
    int harvested = 0;
    for (int i = 0; i < block.size*block.size && harvested < reach; i++) {
        int column, row;
        Harvest harvest;
        FarmBlockTile(block, x, y, i, &column, &row);
        if (!FarmHarvest(farm, column, row, &harvest)) continue;
        results[harvest.crop].seeds += harvest.seeds;
        results[harvest.crop].yield += harvest.yield;
        harvested++;
    }
    WearTool(farm, TOOL_SICKLE, harvested);
    return harvested;
}

int FarmDiscardable(const Farm *farm, Card card)
{
    if (IsCropCard(card)) return farm->crops[CardCrop(card)];
    // The last seed stays, because wheat and corn can't be bought back.
    if (IsSeedCard(card) && farm->seeds[CardCrop(card)] > 1) return farm->seeds[CardCrop(card)] - 1;
    return 0;
}

const char *FarmCheckDiscard(const Farm *farm, Card card)
{
    if (!IsSeedCard(card) && !IsCropCard(card)) return "Only seeds and crops give coins";
    if (FarmDiscardable(farm, card) > 0) return NULL;
    return IsSeedCard(card) ? "Keep your last seed to plant" : "Nothing to discard";
}

int FarmDiscard(Farm *farm, Card card, int count)
{
    const int available = FarmDiscardable(farm, card);
    if (count > available) count = available;
    if (count <= 0) return 0;

    if (IsSeedCard(card)) farm->seeds[CardCrop(card)] -= count;
    else SpendCrops(farm, CardCrop(card), count);

    const int earned = count*CardCoins(card);
    GainCoins(farm, earned);
    CountTrade(&farm->trades.sold[card], count, earned);
    return earned;
}
