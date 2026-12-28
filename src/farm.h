// The farm rules. Nothing here draws or reads input, so it can be tested alone.
#ifndef FARM_H
#define FARM_H

#include <stdbool.h>

// The board has no grid. Cards lie anywhere on it, in stacks that never overlap. Sizes are in pixels.
#define BOARD_WIDTH 1600
#define BOARD_HEIGHT 976
#define BOARD_CARD_WIDTH 70
#define BOARD_CARD_HEIGHT 91
#define STACK_STEP 13       // How much of each card peeks out above the next one
#define STACK_GAP 4         // Between two stacks
#define PLOT_CARDS 4        // The most cards on a plot, which always keeps room for them
#define PLOT_WIDTH (BOARD_CARD_WIDTH + STACK_GAP)   // From one plot of a field to the next one
#define PLOT_HEIGHT (BOARD_CARD_HEIGHT + (PLOT_CARDS - 1)*STACK_STEP + STACK_GAP)
#define FENCE_ROOM 12       // Around a plot, for the fence of its field
#define FIELD_SNAP 44       // How far soil can be from a place in a field and still snap to it
#define MAX_STACK_CARDS 20
#define MAX_STACKS 160

#define MAX_HUMANS 8
#define STABLE_PLACES 2     // Cows or horses in the enclosure of one stable, right of its card
#define MARKET_LEVELS 3     // How often the market can be upgraded
#define MAX_ANIMALS 12
#define MAX_EVENTS 32

typedef enum {
    CROP_WHEAT,
    CROP_CORN,
    CROP_CARROT,
    CROP_APPLE,
    CROP_CHERRY,
    CROP_WOOD,              // From oak trees, which grow from acorns. Fruit trees sometimes give some too.
    CROP_FIBER,             // From flax
    CROP_PLANTED_COUNT,     // The crops above grow from seeds. The ones below don't have any.
    CROP_DANDELION = CROP_PLANTED_COUNT,    // Found under weeds
    CROP_FLOUR,             // Ground from wheat in a mill
    CROP_BREAD,             // Baked from flour in a bakery
    CROP_CLOTH,             // Made from fiber, for hats
    CROP_BOARD,             // Sawn from wood in a sawmill
    CROP_STONE,             // Dug up in a quarry
    CROP_BRICK,             // Made from stone in a brickyard
    CROP_COAL,              // Dug up by a miner with a pickaxe, for a smithy
    CROP_JEWEL,             // Rarely found by a miner with a hammer
    CROP_IRON,              // Dug up by a miner with a pickaxe
    CROP_COUNT
} Crop;

typedef enum {
    CARD_NONE = -1,
    CARD_SOIL,
    CARD_WHEAT_SEED,
    CARD_CORN_SEED,
    CARD_CARROT_SEED,
    CARD_APPLE_SEED,
    CARD_CHERRY_SEED,
    CARD_ACORN,
    CARD_FLAX_SEED,
    CARD_WATER,         // Fetched from a well
    CARD_SUN,
    CARD_FERTILIZER,    // Made by rabbits and cows. It goes into the soil, so it isn't a card on the plot once it is applied.
    CARD_WHEAT,         // Harvested crops, worth coins on the discard pile
    CARD_CORN,
    CARD_CARROT,
    CARD_APPLE,
    CARD_CHERRY,
    CARD_WOOD,
    CARD_FIBER,
    CARD_DANDELION,
    CARD_FLOUR,
    CARD_BREAD,
    CARD_CLOTH,
    CARD_BOARD,
    CARD_STONE,
    CARD_BRICK,
    CARD_COAL,
    CARD_JEWEL,
    CARD_IRON,
    CARD_HOE,           // Tools, in the same order as Tool. A human holds them.
    CARD_AXE,
    CARD_HAMMER,
    CARD_PICKAXE,
    CARD_IRON_HOE,      // The same as the first two, but they last longer. A blacksmith makes them.
    CARD_IRON_AXE,
    CARD_STRAW_HAT,     // Hats turn a human into a farmer, cook and so on, in the same order as the cards below.
    CARD_CHEF_HAT,
    CARD_CARPENTER_HAT,
    CARD_MINER_HAT,
    CARD_MASON_HAT,
    CARD_SMITH_HAT,
    CARD_HUMAN,         // Does all the work
    CARD_FARMER,        // Plants and harvests without help
    CARD_COOK,          // Bakes bread in a bakery
    CARD_CARPENTER,     // Saws boards in a sawmill
    CARD_MINER,         // Digs faster in a quarry, and finds more with a hammer or pickaxe
    CARD_MASON,         // Makes bricks in a brickyard
    CARD_BLACKSMITH,    // Makes iron tools in a smithy
    CARD_RABBIT,        // Eats weeds, and turns carrots into fertilizer
    CARD_MULE,          // Carries the harvest to where it is stored
    CARD_COW,           // Lives in the enclosure of a stable, and turns corn into fertilizer
    CARD_HORSE,         // A faster mule that also carries wood, water and fertilizer
    CARD_WAREHOUSE,     // Stores crops
    CARD_SEED_VAULT,    // Stores seeds
    CARD_WELL,          // A human fetches water here
    CARD_BUCKET,        // Keeps the water of a well next to it. Farmers take what they need out of it.
    CARD_HOUSE,         // Brings 1 more human
    CARD_MILL,          // A human grinds wheat into flour here
    CARD_BAKERY,        // A cook bakes flour into bread here
    CARD_SAWMILL,       // A carpenter saws wood into boards here
    CARD_QUARRY,        // Humans dig up stone here
    CARD_BRICKYARD,     // A mason turns stone into bricks here
    CARD_SMITHY,        // A blacksmith turns a tool, iron and coal into an iron tool here
    CARD_STABLE,        // Has an enclosure for cows and horses, and keeps their food
    CARD_COUNT
} Card;

// A tool makes its action also cover the nearest plots. It wears out after a number of plots.
typedef enum {
    TOOL_NONE = -1,
    TOOL_HOE,           // Clearing weeds, for farmers
    TOOL_AXE,           // Extra wood from trees
    TOOL_HAMMER,        // Stone and sometimes a jewel, for miners
    TOOL_PICKAXE,       // Coal and iron, for miners
    TOOL_COUNT
} Tool;

// The state of one building card
typedef struct {
    int stored[CROP_COUNT]; // Crops in a warehouse or for a workshop or stable, or seeds in a seed vault. The water of a bucket is the first one.
} Building;

// Cards on top of each other, from the bottom up. What the bottom card is decides what the stack does:
// - Soil makes it a plot. Seed, water, sun and fertilizer go on it in any order, one of each. A human applies them in turn.
// - A warehouse or seed vault makes it a stack of buildings.
// - A well, a bucket, a house, a stable or a workshop such as a mill stands alone. A bucket keeps water, a workshop what is used there, and a stable corn and carrots.
//   Only buckets go on buckets, and houses on houses.
// - A human stands alone. While he works he is on top of another stack, see Human.on.
// - An animal stands alone too, or in the enclosure of a stable. A human on a mule or horse rides it.
// - Anything else makes it a loose pile, which only keeps the cards. If it matches a recipe, a human makes something of it.
typedef struct {
    float x, y;         // Top left corner of the bottom card
    Card cards[MAX_STACK_CARDS];
    int count;          // 0 if this place in Farm.stacks is free
    int applied;        // Cards that are finished, from the bottom. The next one is being applied. Only used on a plot.
    float applyElapsed;
    Building buildings[MAX_STACK_CARDS];    // One for each card of a stack of buildings or buckets. The others use the first.
    float growth;       // 0 to 1, when the crop is ripe
    int sunCrops;       // Crops the sun still speeds up, counting the one that is growing
    bool fertilized;    // The next harvest is bigger
    float fallow;       // Seconds that finished soil has been without a seed, or INFINITY if weeds grow on it
} Stack;

typedef struct {
    int stack;                  // His own card on the board, or -1 in the hand
    int fetched;                // Water or stone since he came to the well or quarry
    int on;                     // The stack he works on, or -1. His card then isn't in the way of others.
    Card job;                   // CARD_HUMAN, or what his hat makes him. A human has 1 hat at most.
    bool held;                  // The player is dragging him, so he waits
    int tools[TOOL_COUNT];      // Uses left for the tools he holds, 0 for the others
    int iron[TOOL_COUNT];       // How many of these uses are in iron tools. The others go first.
    int carried[CARD_COUNT];    // Water, fertilizer, seeds and crops
    float elapsed;              // Seconds of work on what he does now
    float idle;                 // Seconds that he has had nothing to do
    Card making;                // The recipe he works on, or CARD_NONE
    float hopLeft, hopTime;     // Seconds until he arrives, and of the whole trip. x and y are already there.
} Human;

typedef struct {
    Card card;
    int stack;                  // Its own card on the board, or -1 in the hand
    bool held;                  // The player is dragging it, so it waits
    float sinceMeal;            // Seconds. It is hungry after SET_HUNGER_TIME, and does nothing until it eats.
    int carried[CARD_COUNT];    // The load of a mule or horse, or what a rabbit or cow keeps to eat later
    float digesting;            // Seconds until a rabbit or cow makes fertilizer of what it ate, or 0
    float resting;              // Seconds until a rabbit goes for weeds again
    int pen, place;             // The stable that a cow or horse lives in and its place there, or pen -1. It moves along with the stable.

    // The trip of a mule or horse to storage, or of a rabbit to weeds. It takes no room on the board until it goes home.
    bool away;
    float homeX, homeY;
    int target;                 // The buildings it goes to or unloads at, or the plot with weeds, or -1
    float targetX, targetY;     // Where they were when it left
    float elapsed;              // Seconds of unloading or eating weeds
    float hopLeft, hopTime;     // Like those of a human
} Animal;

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
    Trade bought[CARD_COUNT];
} Trades;

typedef struct {
    Crop crop;
    int seeds;
    int yield;
    int wood;           // From a fruit tree
} Harvest;

// What happened during an update, for the screen
typedef enum { EVENT_HARVEST, EVENT_WEEDS, EVENT_WATER, EVENT_MADE, EVENT_WORN, EVENT_LOADED, EVENT_UNLOADED, EVENT_ATE, EVENT_FERTILIZER, EVENT_GOODS } EventType;

typedef struct {
    EventType type;
    float x, y;         // On the board
    Harvest harvest;    // For EVENT_HARVEST. For EVENT_WEEDS, yield is the dandelions found, and for EVENT_GOODS what a workshop made.
    Card card;          // What was made, the tool that wore out, the animal that ate, what jumps on or off a mule, or the rabbit that ate the weeds
    int count;          // How many jump on or off, or the water or fertilizer you got
    float toX, toY;     // And where to
} Event;

typedef struct {
    Stack stacks[MAX_STACKS];           // A stack keeps its index for as long as it exists
    Human humans[MAX_HUMANS];
    int humanCount;
    Animal animals[MAX_ANIMALS];
    int animalCount;
    int seeds[CROP_COUNT];              // Not planted yet: in hand, in loose piles, in seed vaults and carried
    int crops[CROP_COUNT];              // Harvested and not used yet, in hand, in loose piles, in warehouses and carried
    int items[CARD_COUNT];              // The same for soil, water, sun, fertilizer, tools and straw hats
    int worn[CARD_COUNT];               // Uses that are gone from the tools in items. The next one you use gets them.
    int coins;
    int marketLevel;                    // Upgrades bought
    bool allFree;                       // For testing: the market sells everything for nothing, and FarmGetFree works
    double time;                        // Game seconds since the farm started
    unsigned int random;
    Event events[MAX_EVENTS];           // The screen empties this list by setting eventCount to 0
    int eventCount;

    // Totals since the farm started, for the graph. What was used is gained minus owned.
    Goods gained;                       // Counts what the farm started with
    int cardsUsed[CARD_COUNT];
    int toolPlotsUsed[TOOL_COUNT];
    Trades trades;
} Farm;

void FarmReset(Farm *farm, unsigned int randomSeed);
void FarmUpdate(Farm *farm, float seconds);

bool StackIsPlot(const Stack *stack);
bool StackIsPile(const Stack *stack);
bool StackIsBuildings(const Stack *stack);
bool StackIsBuckets(const Stack *stack);
bool StacksOnItself(Card card);                 // Buckets and houses only go on their own kind
bool StackSplits(const Stack *stack);            // You can take the upper cards off: a pile, buildings, buckets or houses
int FarmSiteHolds(const Stack *stack, Card card);   // Water, food, tools and so on in a bucket, workshop or stable
int StackWater(const Stack *stack);             // In all its buckets
bool StackIsHuman(const Stack *stack);
bool StackIsAnimal(const Stack *stack);
bool StackIsRipe(const Stack *stack);
bool StackHasWeeds(const Stack *stack);     // Nothing can be done on this plot until a human clears it
bool StackHas(const Stack *stack, Card card);
Card StackSeed(const Stack *stack);         // The seed card on a plot, or CARD_NONE
Card StackApplying(const Stack *stack);     // The next card to apply on a plot, or CARD_NONE
float StackProgress(const Stack *stack, int index);     // 0 to 1, when that card is finished
bool StackIsGrowing(const Stack *stack);    // Has a seed and water, and isn't ripe
Card StackRecipe(const Stack *stack);       // What a human can make of this pile, or CARD_NONE
float StackHeight(const Stack *stack);      // The room it takes on the board
float StackWidth(const Stack *stack);       // With the enclosure of a stable

// The corner of the free place closest to x, y for a stack of that height that isn't a plot. One stack can be ignored,
// or -1. Returns false if the board is full.
bool FarmFindRoom(const Farm *farm, float *x, float *y, float height, int ignored);
bool FarmFindStackRoom(const Farm *farm, float *x, float *y, int stack);    // To move this stack, but not a plot
// The same for an animal. Close to a free place in an enclosure, a horse goes there, and a cow always does.
// stack is -1 if it comes from the hand.
bool FarmFindAnimalRoom(const Farm *farm, float *x, float *y, Card card, int stack);

// Plots that lie next to each other are one field.
int FarmPlotAt(const Farm *farm, float x, float y);             // The plot with exactly this corner, or -1
int FarmField(const Farm *farm, int plot, bool field[MAX_STACKS]);  // Marks the plots of this field, and counts them

// Like FarmFindRoom, for new soil, or for plots that move together. moving marks them, and x, y is for the plot index.
// For new soil these are NULL and -1. Close to a field it is a place in that field. Humans who wait there step aside.
bool FarmFindPlotRoom(const Farm *farm, float *x, float *y, const bool *moving, int index);
bool FarmMovePlots(Farm *farm, const bool moving[MAX_STACKS], int index, float x, float y);

// A human, an animal or a bucket drops all the cards that it carries in piles near this place. What doesn't fit on the board goes
// to the hand. first is the lowest bucket of a stack that does it, or 0. Returns how many cards.
int FarmDropCarried(Farm *farm, int index, int first, float x, float y);
int FarmDropTools(Farm *farm, int index, float x, float y);     // The same for the tools of a human

// Each check returns NULL if it can be done, otherwise the reason it can't.
const char *FarmCheckHave(const Farm *farm, Card card);                 // Can you play this card from the hand?
const char *FarmCheckStack(const Farm *farm, int stack, Card card);     // Can it go on this stack?

int FarmPlaceCard(Farm *farm, float x, float y, Card card);     // Starts a stack near x, y and returns it, or -1
bool FarmStackCard(Farm *farm, int stack, Card card);

// Moving what lies on the board. In piles and buildings, first is the lowest card that moves, and the ones above it
// come along. Everything else moves as a whole.
int FarmMoveCards(Farm *farm, int stack, int first, float x, float y);      // Returns the stack they are in now, or -1
const char *FarmCheckRestack(const Farm *farm, int stack, int first, int target);
int FarmRestackCards(Farm *farm, int stack, int first, int target);         // Cards that don't fit stay. Returns how many moved.
const char *FarmCheckTake(const Farm *farm, int stack);
bool FarmTakeCards(Farm *farm, int stack, int first);                       // Back into the hand
int FarmDiscardCards(Farm *farm, int stack, int first);                     // Returns the coins earned

// Where your cards are. What isn't on the board, stored or carried is in the hand.
int FarmOnBoard(const Farm *farm, Card card);   // Cards of this type in loose piles
int FarmStored(const Farm *farm, Card card);    // Cards of this type in all buildings
int FarmInHand(const Farm *farm, Card card);

int FarmHumanOf(const Farm *farm, int stack);           // Whose card this stack is, or -1
int FarmWorkerOn(const Farm *farm, int stack);          // The human who works on this stack or is on his way, or -1
int FarmHumanInHand(const Farm *farm, Card card, int index);    // Of the humans or farmers in the hand, or -1
float FarmWorkProgress(const Farm *farm, int human);    // 0 to 1, for what he does now
int HumanCarries(const Human *human);                   // All water, fertilizer, seeds and crops
int HumanToolSlots(const Human *human);
int ToolUses(Tool tool);                        // Weeds, trees or digs that a new one lasts for
Tool CardTool(Card card);                       // What this tool card does
int ToolCardUses(Card card);                    // Like ToolUses, but iron tools last longer

// Would a mule or horse with its card at x, y get the harvest of the field with these plots?
bool FarmReachesField(const Farm *farm, float x, float y, const bool field[MAX_STACKS]);
int FarmAnimalOf(const Farm *farm, int stack);          // Whose card this stack is, or -1
int FarmAnimalInHand(const Farm *farm, Card card, int index);   // Of the animals of this type in the hand, or -1
bool AnimalIsHungry(const Animal *animal);
float AnimalFood(const Animal *animal);                 // 1 after a meal, 0 when it is hungry
int AnimalCarries(const Animal *animal);
bool IsCarrier(const Animal *animal);                   // A mule or a horse
int AnimalHolds(const Animal *animal);                  // The most it carries, or keeps to eat later
bool MuleIsFull(const Animal *mule);                    // Also for a horse
Card AnimalEats(Card animal);
float AnimalProgress(const Animal *animal);             // 0 to 1, when the fertilizer is ready

// The market. Upgrades unlock more cards.
int MarketLevel(Card card);                             // The upgrades it takes to buy this card, or -1 if it isn't for sale
int FarmPrice(const Farm *farm, Card card);             // Free if you couldn't go on without it
const char *FarmCheckBuy(const Farm *farm, Card card);
bool FarmBuy(Farm *farm, Card card);
int FarmUpgradePrice(const Farm *farm);
const char *FarmCheckUpgrade(const Farm *farm);
bool FarmUpgrade(Farm *farm);

// Recipes: a pile with exactly these crops
#define RECIPE_COUNT 23
extern const Card RECIPES[RECIPE_COUNT];
int RecipeNeeds(Card makes, Crop crop);

// While allFree is on: what a recipe makes, without the crops and the human. It goes on the board near this place.
const char *FarmCheckGetFree(const Farm *farm, Card makes);
int FarmGetFree(Farm *farm, Card makes, float x, float y);      // Returns the new stack, or -1

// Warehouses store crops and seed vaults store seeds, but only what you put in. Stacking a crop or seed on buildings
// stores it in the highest one that has room. Taking it out brings it back into the hand.
Card StorageBuilding(Card card);                                // The building that stores this card, or CARD_NONE
int BuildingStored(const Stack *stack, int index);              // Everything in this building
int BuildingStorage(Card building);                             // What one of them can hold
int FarmCapacity(const Farm *farm, Card building);              // What all buildings of this type can hold
// These work on one building, or on all of them if stack is -1. They return how many cards moved.
int FarmTakeStored(Farm *farm, int stack, int index, Card card, int count);
int FarmStore(Farm *farm, int stack, int index, Card card, int count);      // From the hand

void FarmGive(Farm *farm, int coins, int cropsOfEach);  // For testing

// The discard pile turns seeds and harvested crops from the hand into coins.
const char *FarmCheckDiscard(const Farm *farm, Card card);
int FarmDiscard(Farm *farm, Card card, int count);          // Returns the coins earned

bool IsSeedCard(Card card);
bool IsCropCard(Card card);
bool IsToolCard(Card card);
bool IsHumanCard(Card card);
bool IsHatCard(Card card);
bool IsAnimalCard(Card card);
bool IsBuildingCard(Card card);         // They stack on each other and store cards
bool IsSiteCard(Card card);             // It stands alone: a well, a bucket, a house, a mill or a stable
Crop CardCrop(Card card);               // Only for the seed and crop cards
Card CropCard(Crop crop);               // The card of a harvested crop
int CardCoins(Card card);               // Coins for discarding one
float CardApplyTime(Card card);
int CropSetting(Crop crop, int wheatSetting);

#endif
