// The farm rules. Nothing here draws or reads input, so it can be tested alone.
#ifndef FARM_H
#define FARM_H

#include <stdbool.h>

#define FARM_SIZE 16
#define WAREHOUSE_TILES 2   // Side by side

typedef enum { CROP_WHEAT, CROP_CORN, CROP_APPLE, CROP_COUNT } Crop;

typedef enum {
    CARD_NONE = -1,
    CARD_SOIL,
    CARD_WHEAT_SEED,
    CARD_CORN_SEED,
    CARD_APPLE_SEED,
    CARD_WATER,
    CARD_SUN,
    CARD_SHOVEL,    // Turns empty soil back into grass
    CARD_WHEAT,     // Harvested crops can only be discarded for coins
    CARD_CORN,
    CARD_APPLE,
    CARD_WAREHOUSE, // A building, paid for with corn and coins
    CARD_COUNT
} Card;

// A tool that is on makes its action cover a block of tiles. It wears out after a number of tiles.
// Buying one that you already own adds to the tiles it has left.
typedef enum {
    TOOL_NONE = -1,
    TOOL_WATERING_CAN,  // Water cards
    TOOL_HOE,           // Seed cards
    TOOL_SICKLE,        // Harvesting
    TOOL_COUNT
} Tool;

typedef enum { TOOL_FOR_SALE, TOOL_OFF, TOOL_ON } ToolState;

typedef enum {
    STAGE_GRASS,
    STAGE_SOIL,     // Ready for a seed
    STAGE_SEEDED,   // Waiting for water
    STAGE_GROWING,
    STAGE_RIPE,     // Ready to harvest
    STAGE_WAREHOUSE
} Stage;

typedef struct {
    Stage stage;
    Crop crop;          // Valid from STAGE_SEEDED on
    float growth;       // 0 to 1
    bool watered;       // Water waiting in STAGE_SOIL for the next seed
    int sunCrops;       // Crops the sun still speeds up, counting the one that is growing
    Card applying;      // Card being applied, or CARD_NONE
    float applyElapsed;
    int part;           // Which square of a warehouse this is, from the left. Also set while building.
} Tile;

// Everything the farm can own
typedef struct {
    int crops[CROP_COUNT];
    int seeds[CROP_COUNT];
    int coins;
} Goods;

typedef struct {
    int count;
    int coins;
} Trade;

// Everything sold and bought since the farm started
typedef struct {
    Trade sold[CARD_COUNT];
    Trade boughtCards[CARD_COUNT];
    Trade boughtTools[TOOL_COUNT];
} Trades;

typedef struct {
    Tile tiles[FARM_SIZE][FARM_SIZE];   // [y][x]
    int seeds[CROP_COUNT];
    int crops[CROP_COUNT];              // Harvested and not used yet, in hand and in warehouses
    int hand[CROP_COUNT];               // The part of crops that no warehouse has room for
    int coins;
    ToolState tools[TOOL_COUNT];
    int toolPlots[TOOL_COUNT];          // Tiles left, for the tools you own
    double time;                        // Game seconds since the farm started
    unsigned int random;

    // Totals since the farm started, for the graph. What was used is gained minus owned.
    Goods gained;                       // Counts what the farm started with
    int cardsUsed[CARD_COUNT];
    int toolPlotsUsed[TOOL_COUNT];
    Trades trades;
} Farm;

typedef struct {
    Crop crop;
    int seeds;
    int yield;
} Harvest;

// A square group of tiles that one action covers
typedef struct {
    int x, y;   // Top left tile
    int size;   // Tiles per side
} Block;

void FarmReset(Farm *farm, unsigned int randomSeed);
void FarmUpdate(Farm *farm, float seconds);

// Returns NULL if the card can be placed, otherwise the reason it can't.
const char *FarmCheckCard(const Farm *farm, int x, int y, Card card);
bool FarmPlaceCard(Farm *farm, int x, int y, Card card);
bool FarmHarvest(Farm *farm, int x, int y, Harvest *result);

const char *FarmCheckBuyTool(const Farm *farm, Tool tool);      // Like FarmCheckCard
bool FarmBuyTool(Farm *farm, Tool tool);    // A tool you didn't own yet is on
void FarmToggleTool(Farm *farm, Tool tool); // Does nothing for a tool you don't own

// The market sells apple seeds. Prices are fixed.
const char *FarmCheckBuyAppleSeed(const Farm *farm);            // Like FarmCheckCard
bool FarmBuyAppleSeed(Farm *farm);

// The tiles that an action on tile x, y covers. It is 1 tile unless the tool is on.
Block FarmBlock(const Farm *farm, int x, int y, Tool tool);

// The tiles of a block in the order an action reaches them, for index 0 to size*size - 1. Tile x, y goes first.
void FarmBlockTile(Block block, int x, int y, int index, int *tileX, int *tileY);
int FarmToolReach(const Farm *farm, Tool tool);     // The most tiles one action can change now

// Like FarmCheckCard and FarmPlaceCard, for every tile the card covers. Tiles that can't take the card are skipped.
const char *FarmCheckBlock(const Farm *farm, int x, int y, Card card);  // NULL if at least 1 tile can take it
int FarmPlaceBlock(Farm *farm, int x, int y, Card card);                // Returns how many tiles took it

// Harvests the ripe tiles in a block, as many as the sickle can still cut, and returns how many there were.
// Tile x, y goes first. results has the total for each crop.
int FarmHarvestBlock(Farm *farm, Block block, int x, int y, Harvest results[CROP_COUNT]);

// There is no limit on crops. Warehouses fill up first and the rest crowds the hand.
int FarmHandSize(const Farm *farm);
int FarmStored(const Farm *farm);       // Crops in warehouses
int FarmCapacity(const Farm *farm);     // Crops all warehouses can hold

void FarmGive(Farm *farm, int coins, int cropsOfEach);  // For testing

int WarehouseLeft(int x);               // First column of a warehouse dropped on column x

// The discard pile turns seeds and harvested crops into coins.
const char *FarmCheckDiscard(const Farm *farm, Card card);  // Like FarmCheckCard
int FarmDiscardable(const Farm *farm, Card card);           // How many can go now
int FarmDiscard(Farm *farm, Card card, int count);          // Returns the coins earned

bool IsSeedCard(Card card);
bool IsCropCard(Card card);
Tool CardTool(Card card);               // The tool that spreads this card, or TOOL_NONE
int ToolCoins(Tool tool);               // Price
Crop CardCrop(Card card);               // Only for the seed and crop cards
Card CropCard(Crop crop);               // The card of a harvested crop
int CardCoins(Card card);               // Coins for discarding one
float CardApplyTime(Card card);
int CropSetting(Crop crop, int wheatSetting);

#endif
