// The farm rules. Nothing here draws or reads input, so it can be tested alone.
#ifndef FARM_H
#define FARM_H

#include <stdbool.h>

// The board has no grid. Cards lie anywhere on it, in stacks that never overlap. Sizes are in pixels.
#define BOARD_WIDTH 588
#define BOARD_HEIGHT 580
#define BOARD_CARD_WIDTH 70
#define BOARD_CARD_HEIGHT 91
#define STACK_STEP 13       // How much of each card peeks out above the next one
#define STACK_GAP 4         // Between two stacks
#define PLOT_CARDS 4        // The most cards on a plot, which always keeps room for them
#define MAX_STACK_CARDS 20
#define MAX_STACKS 64       // More than fit on the board

typedef enum {
    CROP_WHEAT,
    CROP_CORN,
    CROP_APPLE,
    CROP_PLANTED_COUNT,     // The crops above grow from seeds. The ones below don't have any.
    CROP_DANDELION = CROP_PLANTED_COUNT,    // Found under weeds
    CROP_COUNT
} Crop;

typedef enum {
    CARD_NONE = -1,
    CARD_SOIL,
    CARD_WHEAT_SEED,
    CARD_CORN_SEED,
    CARD_APPLE_SEED,
    CARD_WATER,
    CARD_SUN,
    CARD_SHOVEL,    // Clears weeds, or takes empty soil off the board
    CARD_WHEAT,     // Harvested crops, worth coins on the discard pile
    CARD_CORN,
    CARD_APPLE,
    CARD_DANDELION,
    CARD_WAREHOUSE,     // Buildings, paid for with crops and coins. This one stores crops.
    CARD_SEED_VAULT,    // Stores spare seeds
    CARD_COUNT
} Card;

// A tool that is on makes its action also cover the nearest plots. It wears out after a number of plots.
// Buying one that you already own adds to the plots it has left.
typedef enum {
    TOOL_NONE = -1,
    TOOL_WATERING_CAN,  // Water cards
    TOOL_HOE,           // Seed cards
    TOOL_SICKLE,        // Harvesting
    TOOL_COUNT
} Tool;

typedef enum { TOOL_FOR_SALE, TOOL_OFF, TOOL_ON } ToolState;

// The state of one building card
typedef struct {
    float built;            // Seconds of work on it, or INFINITY if it is finished
    int stored[CROP_COUNT]; // Crops in a warehouse, or seeds in a seed vault
} Building;

// Cards on top of each other, from the bottom up. What the bottom card is decides what the stack does:
// - Soil makes it a plot. Seed, water and sun go on it in any order, one of each, and are applied in turn.
// - A building makes it a stack of buildings, which are all built at the same time.
// - Anything else makes it a loose pile, which only keeps the cards.
typedef struct {
    float x, y;         // Top left corner of the bottom card
    Card cards[MAX_STACK_CARDS];
    int count;          // 0 if this place in Farm.stacks is free
    int applied;        // Cards that are finished, from the bottom. The next one is being applied. Only used on a plot.
    float applyElapsed;
    Building buildings[MAX_STACK_CARDS];    // Only used in a stack of buildings, one for each card
    float growth;       // 0 to 1, when the crop is ripe
    int sunCrops;       // Crops the sun still speeds up, counting the one that is growing
    float fallow;       // Seconds that finished soil has been without a seed, or INFINITY if weeds grow on it
} Stack;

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
    Stack stacks[MAX_STACKS];           // A stack keeps its index for as long as it exists
    int seeds[CROP_COUNT];              // Not planted yet, in hand, in loose piles and in seed vaults
    int crops[CROP_COUNT];              // Harvested and not used yet, in hand, in loose piles and in warehouses
    int coins;
    ToolState tools[TOOL_COUNT];
    int toolPlots[TOOL_COUNT];          // Plots left, for the tools you own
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

void FarmReset(Farm *farm, unsigned int randomSeed);
void FarmUpdate(Farm *farm, float seconds);

bool StackIsPlot(const Stack *stack);
bool StackIsPile(const Stack *stack);
bool StackIsBuildings(const Stack *stack);
bool StackIsRipe(const Stack *stack);
bool StackHasWeeds(const Stack *stack);     // Nothing can be done on this plot until the shovel clears it
bool StackHas(const Stack *stack, Card card);
Card StackSeed(const Stack *stack);         // The seed card on a plot, or CARD_NONE
Card StackApplying(const Stack *stack);     // The card being applied on a plot, or CARD_NONE
float StackProgress(const Stack *stack, int index);     // 0 to 1, when that card is finished
bool StackIsGrowing(const Stack *stack);    // Has a seed and water, and isn't ripe
float StackHeight(const Stack *stack);      // The room it takes on the board

// The corner of the free place closest to x, y for a stack of that height. One stack can be ignored, or -1.
// Returns false if the board is full.
bool FarmFindRoom(const Farm *farm, float *x, float *y, float height, int ignored);

// Each check returns NULL if it can be done, otherwise the reason it can't.
const char *FarmCheckHave(const Farm *farm, Card card);                 // Can you play this card from the hand or shop?
const char *FarmCheckPlace(const Farm *farm, Card card);                // Can it start a stack? Ignores the room.
const char *FarmCheckStack(const Farm *farm, int stack, Card card);     // Can it go on this stack?

int FarmPlaceCard(Farm *farm, float x, float y, Card card);     // Starts a stack near x, y and returns it, or -1

// The stacks an action on this stack covers, itself first and then the nearest plots if the tool is on.
// The action is stacking a card, or harvesting for CARD_NONE. Returns how many, 0 if it can't be done.
int FarmTargets(const Farm *farm, int stack, Card card, int targets[MAX_STACKS]);
int FarmStackCard(Farm *farm, int stack, Card card);            // Returns how many stacks took a card
bool FarmHarvest(Farm *farm, int stack, Harvest *result);       // Only this plot
int FarmHarvestAround(Farm *farm, int stack, Harvest results[CROP_COUNT]);  // With the sickle. Totals for each crop.

// Moving what lies on the board. In piles and buildings, first is the lowest card that moves, and the ones above it
// come along. Plots always move as a whole.
int FarmMoveCards(Farm *farm, int stack, int first, float x, float y);      // Returns the stack they are in now, or -1
const char *FarmCheckRestack(const Farm *farm, int stack, int first, int target);
int FarmRestackCards(Farm *farm, int stack, int first, int target);         // Cards that don't fit stay. Returns how many moved.
void FarmTakeCards(Farm *farm, int stack, int first);                       // Back into the hand
int FarmDiscardCards(Farm *farm, int stack, int first);                     // Returns the coins earned

// Where your seeds and crops are. What isn't on the board or stored is in the hand.
int FarmOnBoard(const Farm *farm, Card card);   // Cards of this type in loose piles
int FarmStored(const Farm *farm, Card card);    // Cards of this type in all buildings
int FarmInHand(const Farm *farm, Card card);

const char *FarmCheckBuyTool(const Farm *farm, Tool tool);      // Like FarmCheckHave
bool FarmBuyTool(Farm *farm, Tool tool);    // A tool you didn't own yet is on
void FarmToggleTool(Farm *farm, Tool tool); // Does nothing for a tool you don't own

// The market sells apple seeds. Prices are fixed.
const char *FarmCheckBuyAppleSeed(const Farm *farm);            // Like FarmCheckHave
bool FarmBuyAppleSeed(Farm *farm);

// Warehouses store crops and seed vaults store seeds, but only what you put in. Stacking a crop or seed on buildings
// stores it in the highest one that has room. Taking it out brings it back into the hand.
Card StorageBuilding(Card card);                                // The building that stores this card, or CARD_NONE
int BuildingStored(const Stack *stack, int index);              // Everything in this building
int FarmCapacity(const Farm *farm, Card building);              // What all finished buildings of this type can hold
// These work on one building, or on all of them if stack is -1. They return how many cards moved.
int FarmTakeStored(Farm *farm, int stack, int index, Card card, int count);
int FarmStore(Farm *farm, int stack, int index, Card card, int count);      // From the hand

void FarmGive(Farm *farm, int coins, int cropsOfEach);  // For testing

// The discard pile turns seeds and harvested crops from the hand into coins.
const char *FarmCheckDiscard(const Farm *farm, Card card);  // Like FarmCheckHave
int FarmDiscardable(const Farm *farm, Card card);           // How many can go now
int FarmDiscard(Farm *farm, Card card, int count);          // Returns the coins earned

bool IsSeedCard(Card card);
bool IsCropCard(Card card);
bool IsBuildingCard(Card card);
Crop BuildingCrop(Card card);           // The crop it is paid with
int BuildingSetting(Card card, int warehouseSetting);
Tool CardTool(Card card);               // The tool that spreads this card, or TOOL_NONE
int ToolCoins(Tool tool);               // Price
Crop CardCrop(Card card);               // Only for the seed and crop cards
Card CropCard(Crop crop);               // The card of a harvested crop
int CardCoins(Card card);               // Coins for discarding one
float CardApplyTime(Card card);
int CropSetting(Crop crop, int wheatSetting);

#endif
