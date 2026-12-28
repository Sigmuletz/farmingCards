#include "farm.h"

#include "settings.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define TOO_MANY_ANIMALS "You have all the animals that fit on a farm"
#define TOO_MANY_HUMANS "You have all the humans that fit on a farm"

const Card RECIPES[RECIPE_COUNT] = { CARD_STRAW_HAT, CARD_BUCKET, CARD_WAREHOUSE, CARD_SEED_VAULT, CARD_WELL, CARD_HOUSE,
    CARD_MULE, CARD_RABBIT, CARD_MILL, CARD_STABLE, CARD_BAKERY, CARD_CHEF_HAT, CARD_CLOTH,
    CARD_CARPENTER_HAT, CARD_SAWMILL, CARD_QUARRY, CARD_MINER_HAT, CARD_HAMMER, CARD_PICKAXE, CARD_MASON_HAT, CARD_BRICKYARD, CARD_SMITHY, CARD_SMITH_HAT };

// What humans make in workshops out of what you put there
typedef struct {
    Card site;
    Card worker;        // Who can do it, or CARD_HUMAN for everyone
    Crop from, to;      // A smithy makes a tool instead, see Produce
    int needs, time;    // Settings
} Craft;

static const Craft CRAFTS[] = {
    { CARD_MILL, CARD_HUMAN, CROP_WHEAT, CROP_FLOUR, SET_FLOUR_WHEAT, SET_FLOUR_TIME },
    { CARD_BAKERY, CARD_COOK, CROP_FLOUR, CROP_BREAD, SET_BREAD_FLOUR, SET_BREAD_TIME },
    { CARD_SAWMILL, CARD_CARPENTER, CROP_WOOD, CROP_BOARD, SET_BOARD_WOOD, SET_BOARD_TIME },
    { CARD_BRICKYARD, CARD_MASON, CROP_STONE, CROP_BRICK, SET_BRICK_STONE, SET_BRICK_TIME },
    { CARD_SMITHY, CARD_BLACKSMITH, CROP_IRON, CROP_IRON, SET_FORGE_IRON, SET_FORGE_TIME },
};

static const Craft *CraftAt(Card site)
{
    for (int i = 0; i < (int)(sizeof CRAFTS/sizeof CRAFTS[0]); i++) if (CRAFTS[i].site == site) return &CRAFTS[i];
    return NULL;
}

bool IsSeedCard(Card card)
{
    return card >= CARD_WHEAT_SEED && card <= CARD_FLAX_SEED;
}

bool IsCropCard(Card card)
{
    return card >= CARD_WHEAT && card <= CARD_IRON;
}

bool IsToolCard(Card card)
{
    return card >= CARD_HOE && card <= CARD_IRON_AXE;
}

bool IsHumanCard(Card card)
{
    return card >= CARD_HUMAN && card <= CARD_BLACKSMITH;
}

bool IsHatCard(Card card)
{
    return card >= CARD_STRAW_HAT && card <= CARD_SMITH_HAT;
}

bool IsAnimalCard(Card card)
{
    return card >= CARD_RABBIT && card <= CARD_HORSE;
}

bool IsBuildingCard(Card card)
{
    return card == CARD_WAREHOUSE || card == CARD_SEED_VAULT;
}

bool IsSiteCard(Card card)
{
    return card >= CARD_WELL && card <= CARD_STABLE;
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

int CropSetting(Crop crop, int wheatSetting)
{
    return wheatSetting + (int)crop*(SET_CORN_GROW_TIME - SET_WHEAT_GROW_TIME);
}

int CardCoins(Card card)
{
    if (IsSeedCard(card)) return (int)SettingGet(CropSetting(CardCrop(card), SET_WHEAT_SEED_COINS));
    if (card == CARD_DANDELION) return (int)SettingGet(SET_DANDELION_COINS);
    if (card == CARD_FLOUR) return (int)SettingGet(SET_FLOUR_COINS);
    if (card == CARD_BREAD) return (int)SettingGet(SET_BREAD_COINS);
    if (card == CARD_CLOTH) return (int)SettingGet(SET_CLOTH_COINS);
    if (card == CARD_BOARD) return (int)SettingGet(SET_BOARD_COINS);
    if (card == CARD_STONE) return (int)SettingGet(SET_STONE_COINS);
    if (card == CARD_BRICK) return (int)SettingGet(SET_BRICK_COINS);
    if (card == CARD_COAL) return (int)SettingGet(SET_COAL_COINS);
    if (card == CARD_JEWEL) return (int)SettingGet(SET_JEWEL_COINS);
    if (card == CARD_IRON) return (int)SettingGet(SET_IRON_COINS);
    if (IsCropCard(card)) return (int)SettingGet(CropSetting(CardCrop(card), SET_WHEAT_COINS));
    return 0;
}

float CardApplyTime(Card card)
{
    if (IsSeedCard(card)) return (float)SettingGet(SET_SEED_TIME);
    switch (card) {
        case CARD_SOIL: return (float)SettingGet(SET_SOIL_TIME);
        case CARD_WATER: return (float)SettingGet(SET_WATER_TIME);
        case CARD_SUN: return (float)SettingGet(SET_SUN_TIME);
        case CARD_FERTILIZER: return (float)SettingGet(SET_FERTILIZER_TIME);
        default: return 0;
    }
}

int RecipeNeeds(Card makes, Crop crop)
{
    int setting = -1;
    switch (makes) {
        case CARD_STRAW_HAT: if (crop == CROP_WHEAT) setting = SET_HAT_WHEAT; break;
        case CARD_BUCKET: if (crop == CROP_WOOD) setting = SET_BUCKET_WOOD; break;
        case CARD_WAREHOUSE: if (crop == CROP_CORN) setting = SET_WAREHOUSE_CORN; break;
        case CARD_SEED_VAULT:
            if (crop == CROP_WHEAT) setting = SET_VAULT_WHEAT;
            if (crop == CROP_CORN) setting = SET_VAULT_CORN;
            break;
        case CARD_WELL:
            if (crop == CROP_WHEAT) setting = SET_WELL_WHEAT;
            if (crop == CROP_CORN) setting = SET_WELL_CORN;
            break;
        case CARD_HOUSE:
            if (crop == CROP_WHEAT) setting = SET_HOUSE_WHEAT;
            if (crop == CROP_APPLE) setting = SET_HOUSE_APPLES;
            break;
        case CARD_MULE: if (crop == CROP_DANDELION) setting = SET_MULE_DANDELIONS; break;
        case CARD_RABBIT: if (crop == CROP_CARROT) setting = SET_RABBIT_CARROTS; break;
        case CARD_MILL:
            if (crop == CROP_WOOD) setting = SET_MILL_WOOD;
            if (crop == CROP_WHEAT) setting = SET_MILL_WHEAT;
            break;
        case CARD_STABLE: if (crop == CROP_WOOD) setting = SET_STABLE_WOOD; break;
        case CARD_BAKERY:
            if (crop == CROP_WOOD) setting = SET_BAKERY_WOOD;
            if (crop == CROP_CORN) setting = SET_BAKERY_CORN;
            break;
        case CARD_CHEF_HAT:
            if (crop == CROP_FIBER) setting = SET_CHEF_FIBER;
            if (crop == CROP_FLOUR) setting = SET_CHEF_FLOUR;
            break;
        case CARD_CLOTH: if (crop == CROP_FIBER) setting = SET_CLOTH_FIBER; break;
        case CARD_SAWMILL: if (crop == CROP_WOOD) setting = SET_SAWMILL_WOOD; break;
        case CARD_CARPENTER_HAT:
            if (crop == CROP_CLOTH) setting = SET_CARPENTER_CLOTH;
            if (crop == CROP_WOOD) setting = SET_CARPENTER_WOOD;
            break;
        case CARD_QUARRY:
            if (crop == CROP_BOARD) setting = SET_QUARRY_BOARDS;
            if (crop == CROP_WOOD) setting = SET_QUARRY_WOOD;
            break;
        case CARD_MINER_HAT:
            if (crop == CROP_CLOTH) setting = SET_MINER_CLOTH;
            if (crop == CROP_STONE) setting = SET_MINER_STONE;
            break;
        case CARD_HAMMER:
            if (crop == CROP_WOOD) setting = SET_HAMMER_WOOD;
            if (crop == CROP_STONE) setting = SET_HAMMER_STONE;
            break;
        case CARD_PICKAXE:
            if (crop == CROP_WOOD) setting = SET_PICKAXE_WOOD;
            if (crop == CROP_STONE) setting = SET_PICKAXE_STONE;
            break;
        case CARD_MASON_HAT:
            if (crop == CROP_CLOTH) setting = SET_MASON_CLOTH;
            if (crop == CROP_BOARD) setting = SET_MASON_BOARDS;
            break;
        case CARD_BRICKYARD:
            if (crop == CROP_BOARD) setting = SET_BRICKYARD_BOARDS;
            if (crop == CROP_STONE) setting = SET_BRICKYARD_STONE;
            break;
        case CARD_SMITHY:
            if (crop == CROP_BOARD) setting = SET_SMITHY_BOARDS;
            if (crop == CROP_STONE) setting = SET_SMITHY_STONE;
            break;
        case CARD_SMITH_HAT:
            if (crop == CROP_CLOTH) setting = SET_SMITH_CLOTH;
            if (crop == CROP_IRON) setting = SET_SMITH_IRON;
            break;
        default: break;
    }
    return (setting < 0) ? 0 : (int)SettingGet(setting);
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

static void AddEvent(Farm *farm, Event event)
{
    if (farm->eventCount < MAX_EVENTS) farm->events[farm->eventCount++] = event;
}

// The new human is in the hand.
static int AddHuman(Farm *farm)
{
    farm->humans[farm->humanCount] = (Human){ .stack = -1, .on = -1, .job = CARD_HUMAN, .making = CARD_NONE };
    return farm->humanCount++;
}

void FarmReset(Farm *farm, unsigned int randomSeed)
{
    *farm = (Farm){ .random = randomSeed ? randomSeed : 1 };
    GainCoins(farm, (int)SettingGet(SET_START_COINS));
    farm->items[CARD_SOIL] = (int)SettingGet(SET_START_SOIL);
    farm->items[CARD_WATER] = (int)SettingGet(SET_START_WATER);
    AddHuman(farm);
    farm->stacks[0] = (Stack){ .x = BOARD_WIDTH/2 + 300, .y = BOARD_HEIGHT/2 - 230, .cards = { CARD_WELL }, .count = 1 };

    for (int crop = 0; crop < CROP_PLANTED_COUNT; crop++)
        GainSeeds(farm, crop, (int)SettingGet(CropSetting(crop, SET_WHEAT_START_SEEDS)));
}

bool StackIsPlot(const Stack *stack)
{
    return stack->count > 0 && stack->cards[0] == CARD_SOIL;
}

bool StackIsBuildings(const Stack *stack)
{
    return stack->count > 0 && IsBuildingCard(stack->cards[0]);
}

bool StackIsBuckets(const Stack *stack)
{
    return stack->count > 0 && stack->cards[0] == CARD_BUCKET;
}

bool StacksOnItself(Card card)
{
    return card == CARD_BUCKET || card == CARD_HOUSE;
}

bool StackSplits(const Stack *stack)
{
    return StackIsPile(stack) || StackIsBuildings(stack) || (stack->count > 0 && StacksOnItself(stack->cards[0]));
}

bool StackIsHuman(const Stack *stack)
{
    return stack->count > 0 && IsHumanCard(stack->cards[0]);
}

bool StackIsAnimal(const Stack *stack)
{
    return stack->count > 0 && IsAnimalCard(stack->cards[0]);
}

bool StackIsPile(const Stack *stack)
{
    return stack->count > 0 && !StackIsPlot(stack) && !StackIsBuildings(stack) && !StackIsHuman(stack) &&
        !StackIsAnimal(stack) && !IsSiteCard(stack->cards[0]);
}

bool StackIsRipe(const Stack *stack)
{
    return StackIsPlot(stack) && stack->growth >= 1;
}

bool StackHasWeeds(const Stack *stack)
{
    return StackIsPlot(stack) && isinf(stack->fallow);
}

bool StackHas(const Stack *stack, Card card)
{
    for (int i = 0; i < stack->count; i++)
        if (stack->cards[i] == card) return true;
    return false;
}

Card StackSeed(const Stack *stack)
{
    for (int i = 0; i < stack->count; i++)
        if (IsSeedCard(stack->cards[i])) return stack->cards[i];
    return CARD_NONE;
}

Card StackApplying(const Stack *stack)
{
    return (StackIsPlot(stack) && stack->applied < stack->count) ? stack->cards[stack->applied] : CARD_NONE;
}

float StackProgress(const Stack *stack, int index)
{
    if (!StackIsPlot(stack) || index < stack->applied) return 1;
    if (index > stack->applied) return 0;
    const float duration = CardApplyTime(stack->cards[index]);
    return (duration > 0) ? fminf(stack->applyElapsed/duration, 0.99f) : 0;
}

bool StackIsGrowing(const Stack *stack)
{
    if (!StackIsPlot(stack) || stack->growth >= 1) return false;
    bool seed = false;
    bool water = false;
    for (int i = 0; i < stack->applied; i++) {
        seed |= IsSeedCard(stack->cards[i]);
        water |= stack->cards[i] == CARD_WATER;
    }
    return seed && water;
}

Card StackRecipe(const Stack *stack)
{
    if (!StackIsPile(stack)) return CARD_NONE;
    int crops[CROP_COUNT] = { 0 };
    for (int i = 0; i < stack->count; i++) {
        if (!IsCropCard(stack->cards[i])) return CARD_NONE;
        crops[CardCrop(stack->cards[i])]++;
    }
    for (int i = 0; i < RECIPE_COUNT; i++) {
        bool same = true;
        for (int crop = 0; crop < CROP_COUNT; crop++) same &= crops[crop] == RecipeNeeds(RECIPES[i], crop);
        if (same) return RECIPES[i];
    }
    // More fiber makes more cloth at once.
    const bool fiber = stack->count == crops[CROP_FIBER] && stack->count % RecipeNeeds(CARD_CLOTH, CROP_FIBER) == 0;
    return fiber ? CARD_CLOTH : CARD_NONE;
}

float StackHeight(const Stack *stack)
{
    const int cards = StackIsPlot(stack) ? PLOT_CARDS : stack->count;
    return BOARD_CARD_HEIGHT + (cards - 1)*(float)STACK_STEP;
}

float StackWidth(const Stack *stack)
{
    return BOARD_CARD_WIDTH + ((stack->cards[0] == CARD_STABLE) ? STABLE_PLACES*(float)PLOT_WIDTH : 0);
}

static void Grow(Stack *stack, float seconds)
{
    if (!StackIsGrowing(stack)) return;
    const Crop crop = CardCrop(StackSeed(stack));
    const float boost = (stack->sunCrops > 0) ? (float)SettingGet(SET_SUN_BOOST) : 1;
    stack->growth = fminf(stack->growth + seconds*boost/(float)SettingGet(CropSetting(crop, SET_WHEAT_GROW_TIME)), 1);
}

// Weeds take over finished soil that nothing is planted on. Water and sun don't stop them.
static void GrowWeeds(Stack *stack, float seconds)
{
    if (StackSeed(stack) != CARD_NONE) stack->fallow = 0;
    else if (stack->applied > 0) stack->fallow += seconds;
    if (stack->fallow >= (float)SettingGet(SET_WEED_TIME)) stack->fallow = INFINITY;
}

// Lets time pass on a plot while no card finishes.
static void GrowPlot(Stack *stack, float seconds)
{
    Grow(stack, seconds);
    GrowWeeds(stack, seconds);
}

// The cards above it move down.
static void RemoveCard(Stack *stack, int index)
{
    stack->count--;
    memmove(&stack->buildings[index], &stack->buildings[index + 1], (stack->count - index)*sizeof stack->buildings[0]);
    memmove(&stack->cards[index], &stack->cards[index + 1], (stack->count - index)*sizeof stack->cards[0]);
}

int FarmHumanOf(const Farm *farm, int stack)
{
    for (int i = 0; i < farm->humanCount; i++) if (farm->humans[i].stack == stack && stack >= 0) return i;
    return -1;
}

int FarmWorkerOn(const Farm *farm, int stack)
{
    for (int i = 0; i < farm->humanCount; i++) if (farm->humans[i].on == stack && stack >= 0) return i;
    return -1;
}

int FarmHumanInHand(const Farm *farm, Card card, int index)
{
    for (int i = 0; i < farm->humanCount; i++)
        if (farm->humans[i].stack < 0 && farm->humans[i].job == card && index-- == 0) return i;
    return -1;
}

static int CountCards(const int cards[CARD_COUNT])
{
    int count = 0;
    for (int card = 0; card < CARD_COUNT; card++) count += cards[card];
    return count;
}

int HumanCarries(const Human *human)
{
    return CountCards(human->carried);
}

int FarmAnimalOf(const Farm *farm, int stack)
{
    for (int i = 0; i < farm->animalCount; i++) if (farm->animals[i].stack == stack && stack >= 0) return i;
    return -1;
}

int FarmAnimalInHand(const Farm *farm, Card card, int index)
{
    for (int i = 0; i < farm->animalCount; i++)
        if (farm->animals[i].stack < 0 && farm->animals[i].card == card && index-- == 0) return i;
    return -1;
}

float AnimalFood(const Animal *animal)
{
    return fmaxf(1 - animal->sinceMeal/(float)SettingGet(SET_HUNGER_TIME), 0);
}

bool AnimalIsHungry(const Animal *animal)
{
    return AnimalFood(animal) <= 0;
}

int AnimalCarries(const Animal *animal)
{
    return CountCards(animal->carried);
}

bool IsCarrier(const Animal *animal)
{
    return animal->card == CARD_MULE || animal->card == CARD_HORSE;
}

int AnimalHolds(const Animal *animal)
{
    if (!IsCarrier(animal)) return (int)SettingGet(SET_RABBIT_HOLDS);
    return (int)SettingGet((animal->card == CARD_HORSE) ? SET_HORSE_CARRIES : SET_MULE_CARRIES);
}

bool MuleIsFull(const Animal *mule)
{
    return AnimalCarries(mule) >= AnimalHolds(mule);
}

static bool IsHeavy(Card card)
{
    return card == CARD_WOOD || card == CARD_BOARD || card == CARD_STONE || card == CARD_BRICK || card == CARD_COAL || card == CARD_IRON;
}

// Mules only carry what goes in a warehouse or seed vault, and leave wood, stone, bricks, coal and iron to horses.
static bool Carries(const Animal *animal, Card card)
{
    if (animal->card == CARD_HORSE && (IsHeavy(card) || card == CARD_WATER || card == CARD_FERTILIZER)) return true;
    return IsCarrier(animal) && !IsHeavy(card) && (IsSeedCard(card) || IsCropCard(card));
}

Card AnimalEats(Card animal)
{
    return (animal == CARD_COW) ? CARD_CORN : CARD_CARROT;
}

// Rabbits and cows turn everything they eat into fertilizer.
static float DigestTime(const Animal *animal)
{
    return (float)SettingGet((animal->card == CARD_COW) ? SET_COW_TIME : SET_RABBIT_TIME);
}

// A meal lasts longest if the animal is at least half empty, so it doesn't eat before that.
static bool WantsFood(const Animal *animal)
{
    return AnimalFood(animal) <= 0.5f;
}

// A mule or horse eats right away. A rabbit or cow keeps a few meals and eats the next one when it is done with the last.
static bool TakesFood(const Animal *animal)
{
    return IsCarrier(animal) ? WantsFood(animal) : AnimalCarries(animal) < AnimalHolds(animal);
}

float AnimalProgress(const Animal *animal)
{
    if (animal->digesting <= 0) return 0;
    return fmaxf(1 - animal->digesting/DigestTime(animal), 0);
}

static void Eat(Farm *farm, Animal *animal)
{
    farm->crops[CardCrop(AnimalEats(animal->card))]--;
    animal->sinceMeal = 0;
    const Stack *stack = &farm->stacks[animal->stack];
    AddEvent(farm, (Event){ .type = EVENT_ATE, .x = stack->x, .y = stack->y, .card = animal->card });
}

// The caller has checked that it takes one.
static void Feed(Farm *farm, Animal *animal)
{
    if (IsCarrier(animal)) Eat(farm, animal);
    else animal->carried[AnimalEats(animal->card)]++;       // See Digest
}

int HumanToolSlots(const Human *human)
{
    return human->job == CARD_FARMER ? 2 : 1;
}

int ToolUses(Tool tool)
{
    return (int)SettingGet(SET_HOE_USES + (int)tool);
}

Tool CardTool(Card card)
{
    return (Tool)(card - ((card >= CARD_IRON_HOE) ? CARD_IRON_HOE : CARD_HOE));
}

int ToolCardUses(Card card)
{
    return (card >= CARD_IRON_HOE) ? (int)SettingGet(SET_IRON_USES) : ToolUses(CardTool(card));
}

static bool AtWork(const Human *human)
{
    return human->on >= 0 && human->hopLeft <= 0 && !human->held;
}

// The seed or water comes from what the farmer carries, or otherwise from the hand. Returns false if there is none.
static bool TakeForPlot(Farm *farm, Human *human, Card card)
{
    if (human->carried[card] > 0) human->carried[card]--;
    else if (FarmInHand(farm, card) <= 0) return false;
    if (IsSeedCard(card)) farm->seeds[CardCrop(card)]--;
    else farm->items[card]--;
    return true;
}

// Takes the most worn tool of this type that isn't in use, and returns its uses.
static int TakeTool(Farm *farm, Card card)
{
    const int uses = ToolCardUses(card);
    const int worn = (farm->worn[card] < uses) ? farm->worn[card] : uses - 1;
    farm->worn[card] -= worn;
    farm->items[card]--;
    return uses - worn;
}

static void WearTool(Farm *farm, Human *human, Tool tool)
{
    farm->toolPlotsUsed[tool]++;
    if (--human->tools[tool] < human->iron[tool]) human->iron[tool] = human->tools[tool];
    if (human->tools[tool] > 0) return;
    const Stack *stack = &farm->stacks[human->stack];
    AddEvent(farm, (Event){ .type = EVENT_WORN, .x = stack->x, .y = stack->y, .card = (Card)(CARD_HOE + (int)tool) });
}

// Applies the cards one after the other. Soil lies down by itself, and a human does the rest.
// With 0 seconds, cards that take no time still finish.
static void UpdatePlot(Farm *farm, int index, float seconds)
{
    Stack *stack = &farm->stacks[index];
    const int worker = FarmWorkerOn(farm, index);
    const bool working = worker >= 0 && AtWork(&farm->humans[worker]);
    Card card;
    while ((card = StackApplying(stack)) != CARD_NONE && !StackHasWeeds(stack) && (working || card == CARD_SOIL)) {
        const float left = fmaxf(CardApplyTime(card) - stack->applyElapsed, 0);
        if (seconds < left) {
            stack->applyElapsed += seconds;
            break;
        }
        // Split the step where the card finishes, so growth doesn't depend on the frame rate.
        GrowPlot(stack, left);
        seconds -= left;
        stack->applied++;
        stack->applyElapsed = 0;
        if (card == CARD_SUN) stack->sunCrops = (int)SettingGet(SET_SUN_CROPS);
        if (card == CARD_FERTILIZER) {
            RemoveCard(stack, --stack->applied);
            stack->fertilized = true;
        }
    }
    GrowPlot(stack, seconds);
}

int FarmOnBoard(const Farm *farm, Card card)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!StackIsPile(stack)) continue;
        for (int j = 0; j < stack->count; j++) count += stack->cards[j] == card;
    }
    return count;
}

Card StorageBuilding(Card card)
{
    if (IsCropCard(card)) return CARD_WAREHOUSE;
    return IsSeedCard(card) ? CARD_SEED_VAULT : CARD_NONE;
}

int BuildingStored(const Stack *stack, int index)
{
    int count = 0;
    for (int crop = 0; crop < CROP_COUNT; crop++) count += stack->buildings[index].stored[crop];
    return count;
}

int BuildingStorage(Card building)
{
    return (int)SettingGet((building == CARD_SEED_VAULT) ? SET_VAULT_STORAGE : SET_WAREHOUSE_STORAGE);
}

// A bucket keeps water, a workshop what is used there, and a stable food for its animals.
static bool SiteTakes(Card site, Card card)
{
    if (site == CARD_BUCKET) return card == CARD_WATER;
    if (site == CARD_SMITHY && (card == CARD_HOE || card == CARD_AXE || card == CARD_COAL)) return true;
    if (CraftAt(site) != NULL) return card == CropCard(CraftAt(site)->from);
    return site == CARD_STABLE && (card == CARD_CORN || card == CARD_CARROT);
}

// Where a bucket, workshop or stable keeps cards of this type. Water and tools take the places of crops that don't go there.
static int SitePlace(Card card)
{
    if (IsToolCard(card)) return (int)CardTool(card);
    return (card == CARD_WATER) ? 0 : (int)CardCrop(card);
}

// Cards of this type in it. A stack of buckets counts all of them.
int FarmSiteHolds(const Stack *stack, Card card)
{
    int count = 0;
    for (int i = 0; i < stack->count; i++) count += stack->buildings[i].stored[SitePlace(card)];
    return count;
}

int StackWater(const Stack *stack)
{
    return StackIsBuckets(stack) ? FarmSiteHolds(stack, CARD_WATER) : 0;
}

static int SiteRoom(const Stack *stack, Card card)
{
    if (stack->count == 0 || !SiteTakes(stack->cards[0], card)) return 0;
    int room = 0;
    for (int i = 0; i < stack->count; i++) {
        const int left = (int)SettingGet((card == CARD_WATER) ? SET_BUCKET_STORAGE : SET_SITE_STORAGE) - stack->buildings[i].stored[SitePlace(card)];
        if (left > 0) room += left;
    }
    return room;
}

// The caller has checked that there is room. The highest bucket goes first.
static void AddToSite(Stack *stack, Card card, int count)
{
    if (!StackIsBuckets(stack)) {
        stack->buildings[0].stored[SitePlace(card)] += count;
        return;
    }
    for (int i = stack->count - 1; i >= 0; i--) {
        const int room = (int)SettingGet(SET_BUCKET_STORAGE) - stack->buildings[i].stored[0];
        const int part = (count < room) ? count : room;
        if (part <= 0) continue;
        stack->buildings[i].stored[0] += part;
        count -= part;
    }
}

// Cards of this type in all buckets, mills and stables
static int InSites(const Farm *farm, Card card)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count > 0 && SiteTakes(stack->cards[0], card)) count += FarmSiteHolds(stack, card);
    }
    return count;
}

// How many more cards of this type fit in a building. Admin can make it smaller than what is in it.
static int BuildingRoom(const Stack *stack, int index, Card card)
{
    if (stack->cards[index] != StorageBuilding(card)) return 0;
    const int room = BuildingStorage(stack->cards[index]) - BuildingStored(stack, index);
    return (room > 0) ? room : 0;
}

int FarmStored(const Farm *farm, Card card)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!StackIsBuildings(stack)) continue;
        for (int j = 0; j < stack->count; j++)
            if (stack->cards[j] == StorageBuilding(card)) count += stack->buildings[j].stored[CardCrop(card)];
    }
    return count;
}

// Cards of this type that you have and didn't use yet
static int Owned(const Farm *farm, Card card)
{
    if (IsSeedCard(card)) return farm->seeds[CardCrop(card)];
    return IsCropCard(card) ? farm->crops[CardCrop(card)] : farm->items[card];
}

int FarmInHand(const Farm *farm, Card card)
{
    int count = 0;
    if (IsHumanCard(card)) {
        while (FarmHumanInHand(farm, card, count) >= 0) count++;
        return count;
    }
    if (IsAnimalCard(card)) {
        while (FarmAnimalInHand(farm, card, count) >= 0) count++;
        return count;
    }
    count = Owned(farm, card) - FarmOnBoard(farm, card) - InSites(farm, card);
    if (StorageBuilding(card) != CARD_NONE) count -= FarmStored(farm, card);
    for (int i = 0; i < farm->humanCount; i++) count -= farm->humans[i].carried[card];
    for (int i = 0; i < farm->animalCount; i++) count -= farm->animals[i].carried[card];
    return count;
}

int FarmCapacity(const Farm *farm, Card building)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!StackIsBuildings(stack)) continue;
        for (int j = 0; j < stack->count; j++) count += stack->cards[j] == building;
    }
    return count*BuildingStorage(building);
}

// Moves cards into buildings, or out of them if count is negative. Returns how many moved.
static int MoveStored(Farm *farm, int index, int building, Card card, int count)
{
    int moved = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        Stack *stack = &farm->stacks[i];
        if (!StackIsBuildings(stack) || (index >= 0 && i != index)) continue;
        for (int j = stack->count - 1; j >= 0; j--) {
            if (stack->cards[j] != StorageBuilding(card) || (index >= 0 && j != building)) continue;
            int *stored = &stack->buildings[j].stored[CardCrop(card)];
            const int possible = (count < 0) ? *stored : BuildingRoom(stack, j, card);
            const int left = abs(count) - moved;
            const int part = (possible < left) ? possible : left;
            *stored += (count < 0) ? -part : part;
            moved += part;
        }
    }
    return moved;
}

int FarmTakeStored(Farm *farm, int index, int building, Card card, int count)
{
    return (count > 0) ? MoveStored(farm, index, building, card, -count) : 0;
}

int FarmStore(Farm *farm, int index, int building, Card card, int count)
{
    const int inHand = FarmInHand(farm, card);
    if (count > inHand) count = inHand;
    return (count > 0) ? MoveStored(farm, index, building, card, count) : 0;
}

void FarmGive(Farm *farm, int coins, int cropsOfEach)
{
    GainCoins(farm, coins);
    for (int crop = 0; crop < CROP_COUNT; crop++) GainCrops(farm, crop, cropsOfEach);
}

// A human who works on a stack isn't in the way, and neither is an animal on a trip or in an enclosure.
static bool InTheWay(const Farm *farm, int index, int ignored)
{
    if (index == ignored || farm->stacks[index].count == 0) return false;
    const int human = FarmHumanOf(farm, index);
    const int animal = FarmAnimalOf(farm, index);
    return (human < 0 || farm->humans[human].on < 0) && (animal < 0 || (!farm->animals[animal].away && farm->animals[animal].pen < 0));
}

// The room a stack takes. A stable has a fence around it, like a field.
typedef struct {
    float width, height;
    bool fenced;
} Size;

static const Size CARD_SIZE = { BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT, false };

static bool IsFenced(const Stack *stack)
{
    return StackIsPlot(stack) || stack->cards[0] == CARD_STABLE;
}

static Size SizeOf(const Stack *stack)
{
    return (Size){ StackWidth(stack), StackHeight(stack), IsFenced(stack) };
}

// Between a stack and something of that size. Each fence needs its own room.
static float GapTo(const Stack *stack, Size size)
{
    const int fences = IsFenced(stack) + size.fenced;
    return (fences > 0) ? fences*(float)FENCE_ROOM : STACK_GAP;
}

static bool IsFree(const Farm *farm, float x, float y, Size size, int ignored)
{
    const float edge = size.fenced ? FENCE_ROOM : 0;
    if (x < edge || y < edge || x > BOARD_WIDTH - size.width - edge || y > BOARD_HEIGHT - size.height - edge) return false;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!InTheWay(farm, i, ignored)) continue;
        const float gap = GapTo(stack, size);
        if (x < stack->x + StackWidth(stack) + gap && stack->x < x + size.width + gap &&
            y < stack->y + StackHeight(stack) + gap && stack->y < y + size.height + gap) return false;
    }
    return true;
}

static bool FindRoom(const Farm *farm, float *x, float *y, Size size, int ignored)
{
    // Whole pixels, so the drawing stays sharp and stacks that touch exactly don't count as overlapping.
    const float edge = size.fenced ? FENCE_ROOM : 0;
    const float right = BOARD_WIDTH - size.width - edge;
    const float bottom = BOARD_HEIGHT - size.height - edge;
    const float wantedX = roundf(fminf(fmaxf(*x, edge), right));
    const float wantedY = roundf(fminf(fmaxf(*y, edge), bottom));

    // The closest free place either keeps the wanted x or y, or touches a stack or the edge.
    float columns[2*MAX_STACKS + 3] = { wantedX, edge, right };
    float rows[2*MAX_STACKS + 3] = { wantedY, edge, bottom };
    int count = 3;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!InTheWay(farm, i, ignored)) continue;
        const float gap = GapTo(stack, size);
        columns[count] = stack->x - size.width - gap;
        rows[count++] = stack->y - size.height - gap;
        columns[count] = stack->x + StackWidth(stack) + gap;
        rows[count++] = stack->y + StackHeight(stack) + gap;
    }

    float best = INFINITY;
    for (int row = 0; row < count; row++) {
        for (int column = 0; column < count; column++) {
            const float distance = hypotf(columns[column] - wantedX, rows[row] - wantedY);
            if (distance >= best || !IsFree(farm, columns[column], rows[row], size, ignored)) continue;
            best = distance;
            *x = columns[column];
            *y = rows[row];
        }
    }
    return best < INFINITY;
}

bool FarmFindRoom(const Farm *farm, float *x, float *y, float height, int ignored)
{
    return FindRoom(farm, x, y, (Size){ BOARD_CARD_WIDTH, height, false }, ignored);
}

bool FarmFindStackRoom(const Farm *farm, float *x, float *y, int stack)
{
    return FindRoom(farm, x, y, SizeOf(&farm->stacks[stack]), stack);
}

// Moves a stack that grew, if it now overlaps another one. On a full board it stays.
static void Settle(Farm *farm, int index)
{
    FarmFindStackRoom(farm, &farm->stacks[index].x, &farm->stacks[index].y, index);
}

// Returns a place for a new stack, or -1.
static int FreeStack(const Farm *farm)
{
    for (int i = 0; i < MAX_STACKS; i++) if (farm->stacks[i].count == 0) return i;
    return -1;
}

// Returns a new stack without cards, or -1 if there is no room.
static int NewStack(Farm *farm, float x, float y, float height)
{
    const int index = FreeStack(farm);
    if (index < 0 || !FarmFindRoom(farm, &x, &y, height, -1)) return -1;
    farm->stacks[index] = (Stack){ .x = x, .y = y };
    return index;
}

// ---------------------------------------------------------------- Enclosures

#define PEN_SNAP 60         // How far a horse can be from a free place in an enclosure and still go there

static bool LivesInStable(Card card)
{
    return card == CARD_COW || card == CARD_HORSE;
}

static void PenPlace(const Farm *farm, int pen, int place, float *x, float *y)
{
    *x = farm->stacks[pen].x + (place + 1)*(float)PLOT_WIDTH;
    *y = farm->stacks[pen].y;
}

// The free place closest to x, y. The one of the animal itself counts as free. index is -1 for a new one.
static bool FindPen(const Farm *farm, float *x, float *y, int index, int *pen, int *place)
{
    const float wantedX = *x;
    const float wantedY = *y;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS*STABLE_PLACES; i++) {
        const int stable = i/STABLE_PLACES;
        if (farm->stacks[stable].count == 0 || farm->stacks[stable].cards[0] != CARD_STABLE) continue;
        bool taken = false;
        for (int j = 0; j < farm->animalCount; j++)
            taken |= j != index && farm->animals[j].pen == stable && farm->animals[j].place == i%STABLE_PLACES;
        float placeX, placeY;
        PenPlace(farm, stable, i%STABLE_PLACES, &placeX, &placeY);
        const float distance = hypotf(placeX - wantedX, placeY - wantedY);
        if (taken || distance >= best) continue;
        best = distance;
        *x = placeX;
        *y = placeY;
        *pen = stable;
        *place = i%STABLE_PLACES;
    }
    return best < INFINITY;
}

// See FarmFindAnimalRoom. pen becomes -1 if the place isn't in an enclosure.
static bool FindAnimalRoom(const Farm *farm, float *x, float *y, Card card, int stack, int *pen, int *place)
{
    float penX = *x;
    float penY = *y;
    if (LivesInStable(card) && FindPen(farm, &penX, &penY, FarmAnimalOf(farm, stack), pen, place) &&
        (card == CARD_COW || hypotf(penX - *x, penY - *y) <= PEN_SNAP)) {
        *x = penX;
        *y = penY;
        return true;
    }
    *pen = -1;
    return card != CARD_COW && FindRoom(farm, x, y, CARD_SIZE, stack);
}

bool FarmFindAnimalRoom(const Farm *farm, float *x, float *y, Card card, int stack)
{
    int pen, place;
    return FindAnimalRoom(farm, x, y, card, stack, &pen, &place);
}

// Animals in the enclosure, and whoever is with them, move along with a stable.
static void MovePen(Farm *farm, int stable)
{
    for (int i = 0; i < farm->animalCount; i++) {
        const Animal *animal = &farm->animals[i];
        if (animal->pen != stable || animal->away) continue;
        Stack *stack = &farm->stacks[animal->stack];
        PenPlace(farm, stable, animal->place, &stack->x, &stack->y);
        const int worker = FarmWorkerOn(farm, animal->stack);
        if (worker < 0) continue;
        farm->stacks[farm->humans[worker].stack].x = stack->x;
        farm->stacks[farm->humans[worker].stack].y = stack->y;
    }
}

// Why the stables have no room for one more cow or horse, or NULL. Each has a place, also while it is somewhere else.
static const char *CheckStables(const Farm *farm)
{
    int places = 0;
    for (int i = 0; i < MAX_STACKS; i++)
        if (farm->stacks[i].count > 0 && farm->stacks[i].cards[0] == CARD_STABLE) places += STABLE_PLACES;
    if (places == 0) return "Make a stable from 10 wood first";
    for (int i = 0; i < farm->animalCount; i++) places -= LivesInStable(farm->animals[i].card);
    if (places <= 0) return "Your stables are full. Make one more";
    return (farm->animalCount < MAX_ANIMALS) ? NULL : TOO_MANY_ANIMALS;
}

// ---------------------------------------------------------------- Fields

int FarmPlotAt(const Farm *farm, float x, float y)
{
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count > 0 && StackIsPlot(stack) && stack->x == x && stack->y == y) return i;
    }
    return -1;
}

static const int SIDES[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };

int FarmField(const Farm *farm, int plot, bool field[MAX_STACKS])
{
    int found[MAX_STACKS] = { plot };
    int count = 1;
    memset(field, 0, MAX_STACKS*sizeof field[0]);
    field[plot] = true;
    for (int i = 0; i < count; i++) {
        const Stack *stack = &farm->stacks[found[i]];
        for (int side = 0; side < 4; side++) {
            const int next = FarmPlotAt(farm, stack->x + SIDES[side][0]*PLOT_WIDTH, stack->y + SIDES[side][1]*PLOT_HEIGHT);
            if (next < 0 || field[next]) continue;
            field[next] = true;
            found[count++] = next;
        }
    }
    return count;
}

// Can a plot lie here? Next to another one it has to line up with it. Humans aren't in the way.
static bool IsFreeForPlot(const Farm *farm, float x, float y, const bool *moving)
{
    if (x < FENCE_ROOM || y < FENCE_ROOM || x > BOARD_WIDTH - BOARD_CARD_WIDTH - FENCE_ROOM ||
        y > BOARD_HEIGHT - (PLOT_HEIGHT - STACK_GAP) - FENCE_ROOM) return false;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count == 0 || StackIsHuman(stack) || (moving != NULL && moving[i])) continue;
        if (!InTheWay(farm, i, -1)) continue;
        const bool plot = StackIsPlot(stack);
        const float gap = IsFenced(stack) ? 2*FENCE_ROOM : FENCE_ROOM;
        const float right = fabsf(x - stack->x);
        if (x >= stack->x + StackWidth(stack) + gap || stack->x >= x + BOARD_CARD_WIDTH + gap || y >= stack->y + StackHeight(stack) + gap ||
            stack->y >= y + PLOT_HEIGHT - STACK_GAP + gap) continue;
        const float down = fabsf(y - stack->y);
        if (!plot || right + down == 0 || fmodf(right, PLOT_WIDTH) != 0 || fmodf(down, PLOT_HEIGHT) != 0) return false;
    }
    return true;
}

typedef struct {
    float x, y;
} Offset;

static bool AllFree(const Farm *farm, float x, float y, const Offset *plots, int count, const bool *moving)
{
    for (int i = 0; i < count; i++) if (!IsFreeForPlot(farm, x + plots[i].x, y + plots[i].y, moving)) return false;
    return true;
}

bool FarmFindPlotRoom(const Farm *farm, float *x, float *y, const bool *moving, int index)
{
    Offset plots[MAX_STACKS] = { { 0, 0 } };
    int count = (moving == NULL) ? 1 : 0;
    Offset least = { 0, 0 }, most = { 0, 0 };
    for (int i = 0; moving != NULL && i < MAX_STACKS; i++) {
        if (!moving[i]) continue;
        const Offset plot = { farm->stacks[i].x - farm->stacks[index].x, farm->stacks[i].y - farm->stacks[index].y };
        plots[count++] = plot;
        least = (Offset){ fminf(least.x, plot.x), fminf(least.y, plot.y) };
        most = (Offset){ fmaxf(most.x, plot.x), fmaxf(most.y, plot.y) };
    }
    const float left = FENCE_ROOM - least.x;
    const float top = FENCE_ROOM - least.y;
    const float right = BOARD_WIDTH - BOARD_CARD_WIDTH - FENCE_ROOM - most.x;
    const float bottom = BOARD_HEIGHT - (PLOT_HEIGHT - STACK_GAP) - FENCE_ROOM - most.y;
    const float wantedX = roundf(fminf(fmaxf(*x, left), right));
    const float wantedY = roundf(fminf(fmaxf(*y, top), bottom));

    // Next to a plot that stays
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count == 0 || !StackIsPlot(stack) || (moving != NULL && moving[i])) continue;
        for (int plot = 0; plot < count; plot++) {
            for (int side = 0; side < 4; side++) {
                const float placeX = stack->x + SIDES[side][0]*PLOT_WIDTH - plots[plot].x;
                const float placeY = stack->y + SIDES[side][1]*PLOT_HEIGHT - plots[plot].y;
                const float distance = hypotf(placeX - wantedX, placeY - wantedY);
                if (distance >= best || !AllFree(farm, placeX, placeY, plots, count, moving)) continue;
                best = distance;
                *x = placeX;
                *y = placeY;
            }
        }
    }
    if (best <= FIELD_SNAP) return true;

    // Anywhere else, if that is closer. It looks further away only if there is nothing near.
    const float step = 4;
    const float farthest = BOARD_WIDTH + BOARD_HEIGHT;
    for (float reach = 80; best > reach/4 && reach < 4*farthest; reach *= 4) {
        const float up = fminf(floorf((wantedY - top)/step), reach/step)*step;
        const float back = fminf(floorf((wantedX - left)/step), reach/step)*step;
        for (float placeY = wantedY - up; placeY <= fminf(bottom, wantedY + reach); placeY += step) {
            for (float placeX = wantedX - back; placeX <= fminf(right, wantedX + reach); placeX += step) {
                const float distance = hypotf(placeX - wantedX, placeY - wantedY);
                if (distance >= best || !AllFree(farm, placeX, placeY, plots, count, moving)) continue;
                best = distance;
                *x = placeX;
                *y = placeY;
            }
        }
    }
    return best < INFINITY;
}

// ---------------------------------------------------------------- Humans

static void ToHand(Farm *farm, Human *human)
{
    if (human->stack >= 0) farm->stacks[human->stack].count = 0;
    // What he carries belongs to you, so it is in the hand again too.
    memset(human->carried, 0, sizeof human->carried);
    human->stack = human->on = -1;
    human->hopLeft = 0;
}

// Lets him hop to a stack, or to a free place if on is -1.
static void HopTo(Human *human, Stack *stack, float x, float y, int on)
{
    human->hopTime = human->hopLeft = hypotf(x - stack->x, y - stack->y)/(float)SettingGet(SET_HOP_SPEED);
    human->on = on;
    human->elapsed = human->idle = 0;
    human->making = CARD_NONE;
    stack->x = x;
    stack->y = y;
}

// He is done here, and makes room for what is below him. On a full board he goes back into the hand.
static void StepAside(Farm *farm, Human *human)
{
    Stack *stack = &farm->stacks[human->stack];
    float x = stack->x + BOARD_CARD_WIDTH + STACK_GAP;
    float y = stack->y;
    if (FarmFindRoom(farm, &x, &y, BOARD_CARD_HEIGHT, human->stack)) HopTo(human, stack, x, y, -1);
    else ToHand(farm, human);
}

// Humans who wait where a plot is now make room for it.
static void ClearHumans(Farm *farm)
{
    for (int i = 0; i < farm->humanCount; i++) {
        Human *human = &farm->humans[i];
        if (human->stack < 0 || human->on >= 0 || human->held) continue;
        Stack *stack = &farm->stacks[human->stack];
        if (IsFree(farm, stack->x, stack->y, CARD_SIZE, human->stack)) continue;
        float x = stack->x;
        float y = stack->y;
        if (FarmFindRoom(farm, &x, &y, BOARD_CARD_HEIGHT, human->stack)) HopTo(human, stack, x, y, -1);
        else ToHand(farm, human);
    }
}

// Frees the humans whose stack is gone. Everything that takes cards off the board ends with this.
static void FreeHumans(Farm *farm)
{
    for (int i = 0; i < farm->humanCount; i++) {
        Human *human = &farm->humans[i];
        if (human->on >= 0 && farm->stacks[human->on].count == 0) StepAside(farm, human);
    }
}

static Card CarriedSeed(const Human *human)
{
    for (Card card = CARD_WHEAT_SEED; card <= CARD_FLAX_SEED; card++) if (human->carried[card] > 0) return card;
    return CARD_NONE;
}

// Also if it still has to be applied
static bool IsFertilized(const Stack *stack)
{
    return stack->fertilized || StackHas(stack, CARD_FERTILIZER);
}

// What a human takes along to use on plots
static bool IsSupply(Card card)
{
    return IsSeedCard(card) || card == CARD_WATER || card == CARD_FERTILIZER;
}

// What the human could add to a plot from the cards he carries, or CARD_NONE
static Card CardToAdd(const Human *human, const Stack *stack)
{
    if (StackIsRipe(stack) || StackHasWeeds(stack) || stack->applied == 0) return CARD_NONE;
    const bool seeded = StackSeed(stack) != CARD_NONE;
    if (!seeded && CarriedSeed(human) != CARD_NONE) return CarriedSeed(human);
    if (!seeded) return CARD_NONE;
    if (human->carried[CARD_WATER] > 0 && !StackHas(stack, CARD_WATER)) return CARD_WATER;
    return (human->carried[CARD_FERTILIZER] > 0 && !IsFertilized(stack)) ? CARD_FERTILIZER : CARD_NONE;
}

// He clears weeds with a hoe to plant there, so not without a seed.
static bool UsesHoe(const Human *human)
{
    return human->job == CARD_FARMER && human->tools[TOOL_HOE] > 0 && CarriedSeed(human) != CARD_NONE;
}

// Would a farmer go to this plot by himself?
static bool FarmerWants(const Human *human, const Stack *stack)
{
    if (!StackIsPlot(stack) || stack->applied == 0) return false;
    if (StackHasWeeds(stack)) return UsesHoe(human);
    if (StackIsRipe(stack)) return true;
    if (HumanCarries(human) == 0) return false;
    return (StackSeed(stack) != CARD_NONE && StackApplying(stack) != CARD_NONE) || CardToAdd(human, stack) != CARD_NONE;
}

static bool CanCarryMore(const Human *human)
{
    return HumanCarries(human) < (int)SettingGet(SET_FARMER_CARRIES);
}

// A place where what the mule carries can be stored, or -1. The nearest one goes first.
static int FindStorage(const Farm *farm, const Animal *mule, const Human *rider)
{
    const Stack *stack = &farm->stacks[mule->stack];
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *buildings = &farm->stacks[i];
        if (!StackIsBuildings(buildings)) continue;
        bool fits = false;
        for (int card = 0; card < CARD_COUNT; card++) {
            if (mule->carried[card] == 0 && (rider == NULL || !IsCropCard((Card)card) || !Carries(mule, (Card)card) || rider->carried[card] == 0)) continue;
            for (int j = 0; j < buildings->count; j++) fits |= BuildingRoom(buildings, j, (Card)card) > 0;
        }
        const float distance = hypotf(buildings->x - stack->x, buildings->y - stack->y);
        if (!fits || distance >= best) continue;
        best = distance;
        nearest = i;
    }
    return nearest;
}

// Can cards jump onto this mule or horse? Also when it is hungry.
static bool CanLoad(const Animal *animal)
{
    return IsCarrier(animal) && animal->stack >= 0 && !animal->held && !animal->away && animal->hopLeft <= 0;
}

// Can this human ride it now? If it is hungry, he needs food for it.
static bool CanRide(const Human *human, const Animal *mule)
{
    return !AnimalIsHungry(mule) || human->carried[AnimalEats(mule->card)] > 0;
}

// Sends the nearest free human to a full mule or horse that has somewhere to go. If he is bored, it doesn't have to be
// full. Returns false if there is none.
static bool FindMule(Farm *farm, Human *human, bool bored)
{
    if (human->held || human->stack < 0) return false;
    Stack *stack = &farm->stacks[human->stack];
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < farm->animalCount; i++) {
        const Animal *mule = &farm->animals[i];
        if (!CanLoad(mule) || !CanRide(human, mule) || (!MuleIsFull(mule) && !bored) || FarmWorkerOn(farm, mule->stack) >= 0 || FindStorage(farm, mule, NULL) < 0) continue;
        const float distance = hypotf(farm->stacks[mule->stack].x - stack->x, farm->stacks[mule->stack].y - stack->y);
        if (distance >= best) continue;
        best = distance;
        nearest = mule->stack;
    }
    if (nearest < 0) return false;
    HopTo(human, stack, farm->stacks[nearest].x, farm->stacks[nearest].y, nearest);
    return true;
}

// How far a card is from the nearest of these plots, from edge to edge
static float DistanceToPlots(const Farm *farm, const Stack *card, const bool plots[MAX_STACKS])
{
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *plot = &farm->stacks[i];
        if (!plots[i]) continue;
        const float x = fmaxf(fabsf(card->x - plot->x) - BOARD_CARD_WIDTH, 0);
        const float y = fmaxf(fmaxf(plot->y - card->y - BOARD_CARD_HEIGHT, card->y - plot->y - StackHeight(plot)), 0);
        best = fminf(best, hypotf(x, y));
    }
    return best;
}

bool FarmReachesField(const Farm *farm, float x, float y, const bool field[MAX_STACKS])
{
    return DistanceToPlots(farm, &(Stack){ .x = x, .y = y }, field) <= (float)SettingGet(SET_MULE_REACH);
}

static void TakeWater(Human *human, Stack *bucket, int count)
{
    const int room = (int)SettingGet(SET_FARMER_CARRIES) - HumanCarries(human);
    if (count > room) count = room;
    for (int i = bucket->count - 1; i >= 0 && count > 0; i--) {
        int *water = &bucket->buildings[i].stored[0];
        const int part = (count < *water) ? count : *water;
        *water -= part;
        human->carried[CARD_WATER] += part;
        count -= part;
    }
}

// The planted plots that only wait for water
static int CountDryPlots(const Farm *farm)
{
    const Human trial = { .carried = { [CARD_WATER] = 1 } };
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) count += StackIsPlot(&farm->stacks[i]) && CardToAdd(&trial, &farm->stacks[i]) == CARD_WATER;
    return count;
}

// Sends a farmer without water to the nearest bucket that has some, if plots need it. Returns false if there is none.
static bool FindWater(Farm *farm, Human *human)
{
    if (human->carried[CARD_WATER] > 0 || !CanCarryMore(human) || CountDryPlots(farm) == 0) return false;
    Stack *stack = &farm->stacks[human->stack];
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *bucket = &farm->stacks[i];
        if (StackWater(bucket) == 0 || FarmWorkerOn(farm, i) >= 0) continue;
        const float distance = hypotf(bucket->x - stack->x, bucket->y - stack->y);
        if (distance >= best) continue;
        best = distance;
        nearest = i;
    }
    if (nearest < 0) return false;
    HopTo(human, stack, farm->stacks[nearest].x, farm->stacks[nearest].y, nearest);
    return true;
}

// Water from a well goes into the nearest bucket close to it. Without one it stays in the hand.
static void FillBucket(Farm *farm, const Stack *well)
{
    int nearest = -1;
    float best = (float)SettingGet(SET_WELL_REACH) + 0.01f;     // In cards
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *bucket = &farm->stacks[i];
        if (bucket->count == 0 || SiteRoom(bucket, CARD_WATER) == 0) continue;
        const float right = fmaxf(fabsf(bucket->x - well->x)/(BOARD_CARD_WIDTH + STACK_GAP) - 1, 0);
        const float between = fmaxf(well->y - bucket->y - StackHeight(bucket), bucket->y - well->y - BOARD_CARD_HEIGHT);
        const float down = fmaxf((between - STACK_GAP)/(BOARD_CARD_HEIGHT + STACK_GAP), 0);
        const float distance = hypotf(right, down);
        if (distance > best) continue;
        best = distance;
        nearest = i;
    }
    if (nearest < 0) return;
    Stack *bucket = &farm->stacks[nearest];
    AddToSite(bucket, CARD_WATER, 1);
    AddEvent(farm, (Event){ .type = EVENT_LOADED, .x = well->x, .y = well->y, .card = CARD_WATER, .count = 1, .toX = bucket->x, .toY = bucket->y });
}

// Is there enough in this workshop to go on?
static bool IsSupplied(const Stack *stack)
{
    const Craft *craft = CraftAt(stack->cards[0]);
    const int *stored = stack->buildings[0].stored;
    if (craft == NULL || stored[craft->from] < (int)SettingGet(craft->needs)) return false;
    if (craft->site != CARD_SMITHY) return true;
    return stored[CROP_COAL] >= (int)SettingGet(SET_FORGE_COAL) && stored[SitePlace(CARD_HOE)] + stored[SitePlace(CARD_AXE)] > 0;
}

// Can he make something in this workshop now, or dig in this quarry?
static bool CanProduce(const Human *human, const Stack *stack)
{
    if (stack->cards[0] == CARD_QUARRY) return true;
    if (!IsSupplied(stack)) return false;
    const Card worker = CraftAt(stack->cards[0])->worker;
    return worker == CARD_HUMAN || worker == human->job;
}

static const char *WhyNoCraft(const Human *human, Card site)
{
    const bool can = human->job == CraftAt(site)->worker;
    switch (site) {
        case CARD_BAKERY: return can ? "Put flour in the bakery first" : "Only a cook can bake. Make a chef's hat.";
        case CARD_SAWMILL: return can ? "Put wood in the sawmill first" : "Only a carpenter can saw. Make a carpenter cap.";
        case CARD_BRICKYARD: return can ? "Put stone in the brickyard first" : "Only a mason can make bricks. Make a mason's hat.";
        case CARD_SMITHY: return can ? "Put iron, coal and a hoe or axe in the smithy first" : "Only a blacksmith can work here. Make a smith's hat.";
        default: return "Put wheat in the mill first";
    }
}

// Sends a human with a job to the nearest workshop that has work for him. Returns false if there is none.
static bool FindWorkshop(Farm *farm, Human *human)
{
    if (human->job == CARD_HUMAN || human->held || human->stack < 0) return false;
    Stack *stack = &farm->stacks[human->stack];
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *site = &farm->stacks[i];
        const Craft *craft = (site->count > 0) ? CraftAt(site->cards[0]) : NULL;
        if (craft == NULL || craft->worker != human->job || !IsSupplied(site) || FarmWorkerOn(farm, i) >= 0) continue;
        const float distance = hypotf(site->x - stack->x, site->y - stack->y);
        if (distance >= best) continue;
        best = distance;
        nearest = i;
    }
    if (nearest < 0) return false;
    HopTo(human, stack, farm->stacks[nearest].x, farm->stacks[nearest].y, nearest);
    return true;
}

// What a farmer does first, from low to high. With a hoe he fills the free soil before he waters the other plots.
typedef enum { WORK_PLANT, WORK_TEND, WORK_WEEDS, WORK_HARVEST, WORK_NONE } Work;

static Work WorkOn(const Human *human, const Stack *plot)
{
    if (StackHasWeeds(plot)) return WORK_WEEDS;
    if (StackIsRipe(plot)) return WORK_HARVEST;
    return (human->tools[TOOL_HOE] > 0 && StackSeed(plot) == CARD_NONE) ? WORK_PLANT : WORK_TEND;
}

// Is a rabbit on its way to these weeds, or eating them?
static bool AnimalGoesTo(const Farm *farm, int plot)
{
    for (int i = 0; i < farm->animalCount; i++) if (farm->animals[i].target == plot) return true;
    return false;
}

// Sends a cook, carpenter or blacksmith to a workshop, or a farmer to the nearest plot with the work that goes first. Returns false if there is none.
static bool FindWork(Farm *farm, Human *human)
{
    if (FindMule(farm, human, false) || FindWorkshop(farm, human)) return true;
    if (human->job != CARD_FARMER || human->held || human->stack < 0) return false;
    Stack *stack = &farm->stacks[human->stack];
    int nearest = -1;
    float best = INFINITY;
    Work first = WORK_NONE;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *plot = &farm->stacks[i];
        if (!FarmerWants(human, plot) || FarmWorkerOn(farm, i) >= 0 || AnimalGoesTo(farm, i)) continue;
        const float distance = hypotf(plot->x - stack->x, plot->y - stack->y);
        const Work work = WorkOn(human, plot);
        if (work > first || (work == first && distance >= best)) continue;
        best = distance;
        nearest = i;
        first = work;
    }
    if (first >= WORK_WEEDS && FindWater(farm, human)) return true;
    if (nearest < 0) return false;
    HopTo(human, stack, farm->stacks[nearest].x, farm->stacks[nearest].y, nearest);
    return true;
}

static bool CarriesFor(const Human *human, const Stack *buildings)
{
    for (int card = 0; card < CARD_COUNT; card++)
        for (int i = 0; i < buildings->count; i++)
            if (human->carried[card] > 0 && BuildingRoom(buildings, i, (Card)card) > 0) return true;
    return false;
}

// Can he bring water to this bucket, what this workshop uses, or food to this stable?
static bool BringsTo(const Human *human, const Stack *site)
{
    for (Card card = CARD_WATER; card <= CARD_IRON; card++)
        if (human->carried[card] > 0 && SiteRoom(site, card) > 0) return true;
    return false;
}

static const char *CheckAnimal(const Farm *farm, const Human *human, const Animal *animal)
{
    const bool feeds = TakesFood(animal) && human->carried[AnimalEats(animal->card)] > 0;
    if (!IsCarrier(animal)) {
        if (feeds) return NULL;
        if (animal->card == CARD_COW) return TakesFood(animal) ? "Give the human corn to feed this cow" : "This cow has enough corn";
        return TakesFood(animal) ? "Give the human a carrot to feed this rabbit" : "This rabbit has enough carrots";
    }
    if (feeds) return NULL;
    int brings = 0;
    for (Card card = CARD_WHEAT; card <= CARD_IRON; card++) if (Carries(animal, card)) brings += human->carried[card];
    // He can hand over his crops, but the trip has to wait.
    if (AnimalIsHungry(animal)) return (brings > 0 && !MuleIsFull(animal)) ? NULL : "It is hungry. Give it a carrot.";
    if (FindStorage(farm, animal, human) >= 0) return NULL;
    return (AnimalCarries(animal) + brings == 0) ? "It has nothing to carry" : "There is no warehouse or seed vault with room";
}

// Is there room if this pile becomes that card? It can be bigger than the pile.
static bool HasRoomFor(const Farm *farm, int index, Card card)
{
    float x = farm->stacks[index].x;
    float y = farm->stacks[index].y;
    return FindRoom(farm, &x, &y, SizeOf(&(Stack){ .cards = { card }, .count = 1 }), index);
}

// Can this human do something here?
static const char *CheckWork(const Farm *farm, const Human *human, int index)
{
    const Stack *stack = &farm->stacks[index];
    const int worker = FarmWorkerOn(farm, index);
    if (worker >= 0 && &farm->humans[worker] != human) return "Someone is at work here";
    if (StackIsHuman(stack)) return "Humans don't stack";
    if (StackIsAnimal(stack)) return CheckAnimal(farm, human, &farm->animals[FarmAnimalOf(farm, index)]);
    if (StackIsBuildings(stack)) return CarriesFor(human, stack) ? NULL : "Nobody has to work here";
    if (stack->cards[0] == CARD_WELL) return NULL;
    if (stack->cards[0] == CARD_HOUSE) return "Everyone here has moved in";
    if (stack->cards[0] == CARD_BUCKET) {
        if (BringsTo(human, stack)) return NULL;
        if (StackWater(stack) == 0) return "The bucket is empty";
        return CanCarryMore(human) ? NULL : "This human can't carry more";
    }
    if (stack->cards[0] == CARD_QUARRY) return NULL;
    if (CraftAt(stack->cards[0]) != NULL) return (BringsTo(human, stack) || CanProduce(human, stack)) ? NULL : WhyNoCraft(human, stack->cards[0]);
    if (stack->cards[0] == CARD_STABLE) return BringsTo(human, stack) ? NULL : "Nobody has to work here";
    if (StackIsPlot(stack)) {
        if (StackIsRipe(stack) || StackHasWeeds(stack) || StackApplying(stack) != CARD_NONE || CardToAdd(human, stack) != CARD_NONE) return NULL;
        return (StackIsGrowing(stack)) ? "It is still growing" : "Stack a seed and water here first";
    }
    const Card makes = StackRecipe(stack);
    if (makes == CARD_HOUSE && farm->humanCount >= MAX_HUMANS) return TOO_MANY_HUMANS;
    if (IsAnimalCard(makes) && farm->animalCount >= MAX_ANIMALS) return TOO_MANY_ANIMALS;
    if (makes == CARD_STABLE && !HasRoomFor(farm, index, makes)) return "A stable needs more room on the board";
    if (makes != CARD_NONE) return NULL;
    for (int i = 0; i < stack->count; i++)
        if (IsSupply(stack->cards[i])) return CanCarryMore(human) ? NULL : "This human can't carry more";
    return "This pile isn't a recipe";
}

// Puts what is carried into these buildings, as far as it fits.
static void Unload(Farm *farm, int index, int carried[CARD_COUNT], float x, float y)
{
    Stack *stack = &farm->stacks[index];
    for (int card = 0; card < CARD_COUNT; card++) {
        int count = 0;
        for (int i = stack->count - 1; i >= 0; i--) {
            const int room = BuildingRoom(stack, i, (Card)card);
            const int part = (room < carried[card]) ? room : carried[card];
            if (part == 0) continue;
            stack->buildings[i].stored[CardCrop((Card)card)] += part;
            carried[card] -= part;
            count += part;
        }
        if (count > 0) AddEvent(farm, (Event){ .type = EVENT_UNLOADED, .x = x, .y = y, .card = (Card)card, .count = count, .toX = stack->x, .toY = stack->y });
    }
}

// Cards jump from a place on the board to a mule or horse, as far as they fit. Returns how many.
static int LoadMule(Farm *farm, Animal *mule, Card card, int count, float x, float y)
{
    const int room = AnimalHolds(mule) - AnimalCarries(mule);
    if (!Carries(mule, card)) return 0;
    if (count > room) count = room;
    if (count <= 0) return 0;
    mule->carried[card] += count;
    const Stack *stack = &farm->stacks[mule->stack];
    AddEvent(farm, (Event){ .type = EVENT_LOADED, .x = x, .y = y, .card = card, .count = count, .toX = stack->x, .toY = stack->y });
    return count;
}

// He feeds the animal from the cards he carries, a rabbit or cow as much as it takes.
static void FeedCarried(Farm *farm, Human *human, Animal *animal)
{
    const Card food = AnimalEats(animal->card);
    while (TakesFood(animal) && human->carried[food] > 0) {
        human->carried[food]--;
        Feed(farm, animal);
    }
}

// He feeds the animal, and hands the crops he carries to a mule or horse. See UpdateMule for the trip.
static void Mount(Farm *farm, Human *human, Animal *animal)
{
    FeedCarried(farm, human, animal);
    if (!IsCarrier(animal)) return;
    const Stack *stack = &farm->stacks[animal->stack];
    for (Card card = CARD_WHEAT; card <= CARD_IRON; card++)
        human->carried[card] -= LoadMule(farm, animal, card, human->carried[card], stack->x, stack->y);
}

// The caller has checked that he can work here.
static void SendTo(Farm *farm, Human *human, int index)
{
    Stack *target = &farm->stacks[index];
    farm->stacks[human->stack].x = target->x;
    farm->stacks[human->stack].y = target->y;
    human->on = index;
    human->hopLeft = human->elapsed = human->idle = 0;
    human->fetched = 0;
    human->making = CARD_NONE;
    if (StackIsAnimal(target)) {
        Mount(farm, human, &farm->animals[FarmAnimalOf(farm, index)]);
        return;
    }
    if (StackIsBuildings(target)) {
        Unload(farm, index, human->carried, target->x, target->y);
        StepAside(farm, human);
        return;
    }
    if (IsSiteCard(target->cards[0])) {
        const bool brings = BringsTo(human, target);
        for (Card card = CARD_WATER; card <= CARD_IRON; card++) {
            const int room = SiteRoom(target, card);
            const int part = (room < human->carried[card]) ? room : human->carried[card];
            if (part == 0) continue;
            AddToSite(target, card, part);
            human->carried[card] -= part;
        }
        if (target->cards[0] == CARD_BUCKET && !brings) TakeWater(human, target, StackWater(target));
        if (target->cards[0] != CARD_WELL && !CanProduce(human, target)) StepAside(farm, human);
        return;
    }
    if (!StackIsPile(target) || StackRecipe(target) != CARD_NONE) return;

    // He picks up the water, fertilizer and seeds. A farmer goes to work with them.
    for (int i = 0; i < target->count; ) {
        const Card card = target->cards[i];
        if (!IsSupply(card) || !CanCarryMore(human)) i++;
        else {
            human->carried[card]++;
            RemoveCard(target, i);
        }
    }
    StepAside(farm, human);
}

static float WorkTime(const Human *human, const Stack *stack)
{
    if (StackHasWeeds(stack)) return (float)SettingGet(SET_WEEDING_TIME);
    if (StackIsRipe(stack)) return (float)SettingGet(SET_HARVEST_TIME);
    if (stack->cards[0] == CARD_WELL) return (float)SettingGet(SET_WELL_TIME);
    if (CraftAt(stack->cards[0]) != NULL) return (float)SettingGet(CraftAt(stack->cards[0])->time);
    if (stack->cards[0] == CARD_QUARRY) return (float)SettingGet((human->job == CARD_MINER) ? SET_MINER_TIME : SET_STONE_TIME);
    if (human->making == CARD_CLOTH) return (float)SettingGet(SET_CLOTH_TIME)*stack->count/RecipeNeeds(CARD_CLOTH, CROP_FIBER);
    if (IsHatCard(human->making) || IsToolCard(human->making) || human->making == CARD_BUCKET) return (float)SettingGet(SET_HAT_TIME);
    return (human->making != CARD_NONE) ? (float)SettingGet(SET_BUILD_TIME) : 0;
}

float FarmWorkProgress(const Farm *farm, int index)
{
    const Human *human = &farm->humans[index];
    if (!AtWork(human)) return 0;
    const Stack *stack = &farm->stacks[human->on];
    const float time = WorkTime(human, stack);
    if (time > 0) return fminf(human->elapsed/time, 1);
    return (StackApplying(stack) != CARD_NONE) ? StackProgress(stack, stack->applied) : 0;
}

// Turns a pile into what the recipe makes, in the same place. Only cloth can be more than 1.
static void PutMade(Farm *farm, int index, Card card, int count)
{
    Stack *stack = &farm->stacks[index];
    *stack = (Stack){ .x = stack->x, .y = stack->y, .count = count };
    for (int i = 0; i < count; i++) stack->cards[i] = card;
    if (IsCropCard(card)) GainCrops(farm, CardCrop(card), count);
    if (IsHatCard(card) || IsToolCard(card)) farm->items[card]++;
    if (IsAnimalCard(card)) farm->animals[farm->animalCount++] = (Animal){ .card = card, .stack = index, .target = -1, .pen = -1 };
    Settle(farm, index);        // A stable is wider than the pile
    AddEvent(farm, (Event){ .type = EVENT_MADE, .x = stack->x, .y = stack->y, .card = card });
    if (card != CARD_HOUSE || farm->humanCount >= MAX_HUMANS) return;
    farm->cardsUsed[card]++;
    AddHuman(farm);
    FarmPlaceCard(farm, stack->x, stack->y + BOARD_CARD_HEIGHT + STACK_GAP, CARD_HUMAN);
}

static void Make(Farm *farm, int index, Card card)
{
    const Stack *stack = &farm->stacks[index];
    const int count = (card == CARD_CLOTH) ? stack->count/RecipeNeeds(CARD_CLOTH, CROP_FIBER) : 1;
    for (int i = 0; i < stack->count; i++) farm->crops[CardCrop(stack->cards[i])]--;
    PutMade(farm, index, card, count);
}

// Only the weeds go. The soil stays, with its water and sun. card is the rabbit that ate them, or CARD_HUMAN.
static void ClearWeeds(Farm *farm, Stack *stack, Card card)
{
    stack->fallow = 0;
    const int found = RandomPercent(farm) < (int)SettingGet(SET_DANDELION_CHANCE);
    if (found > 0) GainCrops(farm, CROP_DANDELION, found);
    AddEvent(farm, (Event){ .type = EVENT_WEEDS, .x = stack->x, .y = stack->y, .harvest = { .crop = CROP_DANDELION, .yield = found }, .card = card });
}

static void GiveGoods(Farm *farm, const Stack *site, Crop crop)
{
    GainCrops(farm, crop, 1);
    AddEvent(farm, (Event){ .type = EVENT_GOODS, .x = site->x, .y = site->y, .harvest = { .crop = crop, .yield = 1 } });
}

// Makes one thing in a workshop. The caller has checked that there is enough for it.
static void Produce(Farm *farm, Stack *site)
{
    const Craft *craft = CraftAt(site->cards[0]);
    int *stored = site->buildings[0].stored;
    const int needs = (int)SettingGet(craft->needs);
    stored[craft->from] -= needs;
    farm->crops[craft->from] -= needs;
    if (craft->site != CARD_SMITHY) {
        GiveGoods(farm, site, craft->to);
        return;
    }
    stored[CROP_COAL] -= (int)SettingGet(SET_FORGE_COAL);
    farm->crops[CROP_COAL] -= (int)SettingGet(SET_FORGE_COAL);
    const Card tool = (stored[SitePlace(CARD_HOE)] > 0) ? CARD_HOE : CARD_AXE;
    const Card iron = (Card)(CARD_IRON_HOE + (int)CardTool(tool));
    stored[SitePlace(tool)]--;
    TakeTool(farm, tool);
    farm->cardsUsed[tool]++;
    farm->items[iron]++;
    AddEvent(farm, (Event){ .type = EVENT_MADE, .x = site->x, .y = site->y, .card = iron });
}

// Everyone finds stone in a quarry. A miner with a pickaxe finds coal and iron instead, and one with a hammer rarely a jewel.
static void Dig(Farm *farm, Human *human, const Stack *quarry)
{
    Crop found = CROP_STONE;
    if (human->job == CARD_MINER && human->tools[TOOL_PICKAXE] > 0) {
        found = (RandomPercent(farm) < (int)SettingGet(SET_IRON_CHANCE)) ? CROP_IRON : CROP_COAL;
        WearTool(farm, human, TOOL_PICKAXE);
    } else if (human->job == CARD_MINER && human->tools[TOOL_HAMMER] > 0) {
        if (RandomPercent(farm) < (int)SettingGet(SET_JEWEL_CHANCE)) found = CROP_JEWEL;
        WearTool(farm, human, TOOL_HAMMER);
    }
    GiveGoods(farm, quarry, found);
}

static void HarvestPlot(Farm *farm, Stack *stack, Human *human);

static void UpdateHuman(Farm *farm, Human *human, float seconds)
{
    if (human->stack < 0 || human->held) return;
    if (human->hopLeft > 0) {
        human->hopLeft = fmaxf(human->hopLeft - seconds, 0);
        return;
    }
    if (human->on < 0) {
        if (FindWork(farm, human) || human->job != CARD_FARMER) return;
        human->idle += seconds;
        if (human->idle >= (float)SettingGet(SET_FARMER_IDLE)) FindMule(farm, human, true);
        return;
    }

    const int index = human->on;
    Stack *stack = &farm->stacks[index];
    if (StackIsAnimal(stack)) return;       // See UpdateMule
    if (stack->cards[0] == CARD_BUCKET) {
        TakeWater(human, stack, CountDryPlots(farm));
        StepAside(farm, human);
        return;
    }
    const Card recipe = StackRecipe(stack);
    if (recipe != human->making) human->elapsed = 0;    // The pile changed
    human->making = recipe;

    const bool plot = StackIsPlot(stack);
    if (plot && !StackHasWeeds(stack) && StackApplying(stack) != CARD_NONE) return;     // See UpdatePlot
    if ((plot && (StackHasWeeds(stack) || StackIsRipe(stack))) || stack->cards[0] == CARD_WELL || CanProduce(human, stack) || recipe != CARD_NONE) {
        human->elapsed += seconds;
        const float time = WorkTime(human, stack);
        if (human->elapsed < time) return;
        if (recipe == CARD_STABLE && !HasRoomFor(farm, index, recipe)) {
            human->elapsed = time;      // He waits until you make room
            return;
        }
        human->elapsed -= time;
        if (recipe != CARD_NONE) Make(farm, index, recipe);
        else if (stack->cards[0] == CARD_QUARRY) {
            Dig(farm, human, stack);
            if (++human->fetched >= (int)SettingGet(SET_QUARRY_DIGS)) StepAside(farm, human);
            return;
        } else if (CraftAt(stack->cards[0]) != NULL) {
            Produce(farm, stack);
            if (CanProduce(human, stack)) return;
        } else if (!plot) {
            farm->items[CARD_WATER]++;
            AddEvent(farm, (Event){ .type = EVENT_WATER, .x = stack->x, .y = stack->y, .count = 1 });
            FillBucket(farm, stack);
            if (++human->fetched >= (int)SettingGet(SET_WELL_WATER)) StepAside(farm, human);
            return;
        } else if (StackHasWeeds(stack)) {
            ClearWeeds(farm, stack, CARD_HUMAN);
            if (UsesHoe(human)) WearTool(farm, human, TOOL_HOE);
        } else HarvestPlot(farm, stack, human);
        human->elapsed = 0;
    }

    // Is there more to do here?
    const Card card = plot ? CardToAdd(human, stack) : CARD_NONE;
    if (card != CARD_NONE) {
        TakeForPlot(farm, human, card);
        stack->cards[stack->count++] = card;
        farm->cardsUsed[card]++;
    } else if (!plot || StackApplying(stack) == CARD_NONE) {
        if (!FindWork(farm, human)) StepAside(farm, human);
    }
}

static void HopAnimal(Farm *farm, Animal *animal, float x, float y)
{
    Stack *stack = &farm->stacks[animal->stack];
    const float speed = (float)SettingGet((animal->card == CARD_MULE) ? SET_MULE_SPEED : (animal->card == CARD_HORSE) ? SET_HORSE_SPEED : SET_RABBIT_SPEED);
    animal->hopTime = animal->hopLeft = hypotf(x - stack->x, y - stack->y)/speed;
    animal->elapsed = 0;
    stack->x = x;
    stack->y = y;
    const int rider = FarmWorkerOn(farm, animal->stack);
    if (rider < 0) return;
    farm->stacks[farm->humans[rider].stack].x = x;
    farm->stacks[farm->humans[rider].stack].y = y;
}

// Starts or continues a trip to that place, for the stack with this index.
static void Travel(Farm *farm, Animal *animal, int index, float x, float y)
{
    if (!animal->away) {
        animal->homeX = farm->stacks[animal->stack].x;
        animal->homeY = farm->stacks[animal->stack].y;
    }
    animal->away = true;
    animal->target = index;
    animal->targetX = farm->stacks[index].x;
    animal->targetY = farm->stacks[index].y;
    HopAnimal(farm, animal, x, y);
}

// Is what it went to still in the same place?
static bool TargetStays(const Farm *farm, const Animal *animal)
{
    const Stack *stack = &farm->stacks[animal->target];
    return stack->count > 0 && stack->x == animal->targetX && stack->y == animal->targetY;
}

// Next to the buildings, or in front of them if that is too far away
static void GoToStorage(Farm *farm, Animal *mule, int index)
{
    const Stack *buildings = &farm->stacks[index];
    float x = buildings->x + BOARD_CARD_WIDTH + STACK_GAP;
    float y = buildings->y;
    if (!FarmFindRoom(farm, &x, &y, BOARD_CARD_HEIGHT, mule->stack) || hypotf(x - buildings->x, y - buildings->y) > 2*BOARD_CARD_HEIGHT) {
        x = buildings->x;
        y = buildings->y;
    }
    Travel(farm, mule, index, x, y);
}

static void AnimalToHand(Farm *farm, Animal *animal)
{
    if (animal->stack >= 0) farm->stacks[animal->stack].count = 0;
    memset(animal->carried, 0, sizeof animal->carried);
    animal->stack = animal->target = animal->pen = -1;
    animal->away = false;
    animal->hopLeft = 0;
}

// Back to where it left, or close to it. On a full board it goes into the hand.
static void GoHome(Farm *farm, Animal *animal)
{
    float x = animal->homeX;
    float y = animal->homeY;
    if (animal->pen >= 0) PenPlace(farm, animal->pen, animal->place, &x, &y);
    if (animal->pen >= 0 || FarmFindRoom(farm, &x, &y, BOARD_CARD_HEIGHT, animal->stack)) {
        animal->away = false;
        HopAnimal(farm, animal, x, y);
    } else {
        AnimalToHand(farm, animal);
        FreeHumans(farm);
    }
}

// With a human on it, a mule or horse goes to every building that has room for what it carries, and then back.
// Without one it only finishes what it does and goes home.
static void UpdateMule(Farm *farm, Animal *mule, float seconds)
{
    const int worker = FarmWorkerOn(farm, mule->stack);
    Human *rider = (worker >= 0 && AtWork(&farm->humans[worker])) ? &farm->humans[worker] : NULL;
    if (mule->target >= 0) {
        if (StackIsBuildings(&farm->stacks[mule->target]) && TargetStays(farm, mule)) {
            mule->elapsed += seconds;
            if (mule->elapsed < (float)SettingGet(SET_UNLOAD_TIME)) return;
            Unload(farm, mule->target, mule->carried, farm->stacks[mule->stack].x, farm->stacks[mule->stack].y);
        }
        mule->target = -1;      // Otherwise you moved them, so look again
    }
    if (rider != NULL && AnimalIsHungry(mule)) FeedCarried(farm, rider, mule);
    if (rider != NULL && (mule->away || !AnimalIsHungry(mule))) {
        const int next = FindStorage(farm, mule, NULL);
        if (next >= 0) {
            GoToStorage(farm, mule, next);
            return;
        }
    }
    if (mule->away) {
        GoHome(farm, mule);
        return;
    }
    if (rider != NULL && !FindWork(farm, rider)) StepAside(farm, rider);
}

// Takes a meal out of the stable that the animal stands in. Returns false if there is none.
static bool TakeFeed(Farm *farm, const Animal *animal)
{
    if (animal->pen < 0 || animal->away) return false;
    int *stored = &farm->stacks[animal->pen].buildings[0].stored[CardCrop(AnimalEats(animal->card))];
    if (*stored <= 0) return false;
    (*stored)--;
    return true;
}

// Everything a rabbit or cow eats becomes fertilizer, which goes to the hand. Then it eats the next meal.
static void Digest(Farm *farm, Animal *animal, float seconds)
{
    if (animal->digesting > 0) {
        animal->digesting = fmaxf(animal->digesting - seconds, 0);
        if (animal->digesting > 0) return;
        const int count = (animal->card == CARD_COW) ? (int)SettingGet(SET_COW_FERTILIZER) : 1;
        farm->items[CARD_FERTILIZER] += count;
        const Stack *stack = &farm->stacks[animal->stack];
        AddEvent(farm, (Event){ .type = EVENT_FERTILIZER, .x = stack->x, .y = stack->y, .count = count });
    }
    int *kept = &animal->carried[AnimalEats(animal->card)];
    if (*kept > 0) (*kept)--;
    else if (!TakeFeed(farm, animal)) return;
    Eat(farm, animal);
    animal->digesting = DigestTime(animal);
}

// The nearest plot with weeds that nobody else takes care of, or -1
static int FindWeeds(const Farm *farm, const Animal *rabbit)
{
    const Stack *stack = &farm->stacks[rabbit->stack];
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *plot = &farm->stacks[i];
        if (!StackHasWeeds(plot) || FarmWorkerOn(farm, i) >= 0) continue;
        const float distance = hypotf(plot->x - stack->x, plot->y - stack->y);
        if (AnimalGoesTo(farm, i) || distance >= best) continue;
        best = distance;
        nearest = i;
    }
    return nearest;
}

// Sometimes a rabbit leaves a fertilizer card next to the plot where it ate weeds. On a full board it goes to the hand.
static void DropFertilizer(Farm *farm, const Stack *plot)
{
    if (RandomPercent(farm) >= (int)SettingGet(SET_RABBIT_FERTILIZER)) return;
    farm->items[CARD_FERTILIZER]++;
    const int index = FarmPlaceCard(farm, plot->x, plot->y, CARD_FERTILIZER);
    const Stack *place = (index >= 0) ? &farm->stacks[index] : plot;
    AddEvent(farm, (Event){ .type = EVENT_FERTILIZER, .x = place->x, .y = place->y, .count = 1 });
}

// Hops to weeds and eats them, also when it is hungry or busy with a carrot. Then it goes home and rests for a while.
static void UpdateRabbit(Farm *farm, Animal *rabbit, float seconds)
{
    if (rabbit->target >= 0) {
        Stack *plot = &farm->stacks[rabbit->target];
        if (StackHasWeeds(plot) && TargetStays(farm, rabbit)) {
            rabbit->elapsed += seconds;
            if (rabbit->elapsed < (float)SettingGet(SET_WEEDING_TIME)) return;
            ClearWeeds(farm, plot, CARD_RABBIT);
            DropFertilizer(farm, plot);
            rabbit->sinceMeal = 0;
            rabbit->resting = (float)SettingGet(SET_RABBIT_REST);
        }
        rabbit->target = -1;
    }
    const int next = (rabbit->resting > 0) ? -1 : FindWeeds(farm, rabbit);
    if (next >= 0) {
        // On top of the cards of the plot, like a human
        const Stack *plot = &farm->stacks[next];
        const int cards = (plot->count < PLOT_CARDS) ? plot->count : PLOT_CARDS - 1;
        Travel(farm, rabbit, next, plot->x, plot->y + cards*(float)STACK_STEP);
    } else if (rabbit->away) GoHome(farm, rabbit);
}

static void UpdateAnimal(Farm *farm, Animal *animal, float seconds)
{
    animal->sinceMeal = fminf(animal->sinceMeal + seconds, (float)SettingGet(SET_HUNGER_TIME));
    animal->resting = fmaxf(animal->resting - seconds, 0);
    if (animal->stack < 0 || animal->held) return;
    if (!IsCarrier(animal)) Digest(farm, animal, seconds);
    else if (WantsFood(animal) && TakeFeed(farm, animal)) Eat(farm, animal);
    if (animal->hopLeft > 0) animal->hopLeft = fmaxf(animal->hopLeft - seconds, 0);
    else if (IsCarrier(animal)) UpdateMule(farm, animal, seconds);
    else {
        const int worker = FarmWorkerOn(farm, animal->stack);
        if (worker >= 0 && AtWork(&farm->humans[worker])) StepAside(farm, &farm->humans[worker]);
        if (animal->card == CARD_RABBIT && FarmWorkerOn(farm, animal->stack) < 0) UpdateRabbit(farm, animal, seconds);
    }
}

void FarmUpdate(Farm *farm, float seconds)
{
    farm->time += seconds;
    for (int i = 0; i < MAX_STACKS; i++) if (StackIsPlot(&farm->stacks[i])) UpdatePlot(farm, i, seconds);
    for (int i = 0; i < farm->humanCount; i++) UpdateHuman(farm, &farm->humans[i], seconds);
    for (int i = 0; i < farm->animalCount; i++) UpdateAnimal(farm, &farm->animals[i], seconds);
}

// ---------------------------------------------------------------- Playing cards

const char *FarmCheckHave(const Farm *farm, Card card)
{
    return (FarmInHand(farm, card) > 0) ? NULL : "You have none in your hand";
}

// Can a seed or crop go into one of these buildings? The reason comes from the highest one that is meant for it.
static const char *CheckStore(const Stack *stack, Card card)
{
    const char *problem = IsCropCard(card) ? "Crops go in a warehouse" : "Seeds go in a seed vault";
    for (int i = 0; i < stack->count; i++) {
        if (stack->cards[i] != StorageBuilding(card)) continue;
        if (BuildingRoom(stack, i, card) > 0) return NULL;
        problem = "It is full";
    }
    return problem;
}

// Can this card go into a workshop or stable?
static const char *CheckSite(const Stack *stack, Card card)
{
    if (SiteTakes(stack->cards[0], card)) return (SiteRoom(stack, card) > 0) ? NULL : "It is full";
    switch (stack->cards[0]) {
        case CARD_WELL: return "A well needs a human";
        case CARD_BUCKET: return "A bucket only takes water";
        case CARD_MILL: return "A mill only takes wheat, and a human to grind it";
        case CARD_BAKERY: return "A bakery only takes flour, and a cook to bake it";
        case CARD_SAWMILL: return "A sawmill only takes wood, and a carpenter to saw it";
        case CARD_QUARRY: return "A quarry only takes a human, who digs there";
        case CARD_BRICKYARD: return "A brickyard only takes stone, and a mason to make bricks";
        case CARD_SMITHY: return "A smithy takes iron, coal, a hoe or an axe, and a blacksmith";
        case CARD_STABLE: return "A stable only takes corn and carrots, to feed its animals";
        default: return "A house takes no cards";
    }
}

static const char *CheckGive(const Human *human, Card card)
{
    if (IsHatCard(card)) return (human->job == CARD_HUMAN) ? NULL : "This human already has a hat";
    if (IsToolCard(card)) {
        int held = 0;
        for (int tool = 0; tool < TOOL_COUNT; tool++) held += human->tools[tool] > 0;
        if (human->tools[CardTool(card)] > 0 || held < HumanToolSlots(human)) return NULL;
        return "Its hands are full. Drag and shake it long to drop a tool.";
    }
    if (IsSupply(card) || IsCropCard(card)) return CanCarryMore(human) ? NULL : "This human can't carry more";
    return "A human can't use this";
}

static const char *CheckFeed(const Animal *animal, Card card)
{
    if (card == AnimalEats(animal->card) && TakesFood(animal)) return NULL;
    if (animal->card == CARD_COW) return (card == CARD_CORN) ? "This cow has enough corn" : "Cows only eat corn";
    if (animal->card == CARD_RABBIT) return (card == CARD_CARROT) ? "This rabbit has enough carrots" : "Rabbits only eat carrots";
    if (!Carries(animal, card)) {
        if (animal->card == CARD_HORSE) return "Horses carry crops, seeds, materials, water and fertilizer";
        return IsHeavy(card) ? "This is too heavy for a mule. Use a horse." : "Mules carry crops and seeds";
    }
    return MuleIsFull(animal) ? "It can't carry more" : NULL;
}

const char *FarmCheckStack(const Farm *farm, int index, Card card)
{
    if (index < 0 || index >= MAX_STACKS || farm->stacks[index].count == 0) return "Drop it on a stack";
    const Stack *stack = &farm->stacks[index];
    if (IsHumanCard(card)) {
        const int human = FarmHumanInHand(farm, card, 0);
        return (human < 0) ? "You have none in your hand" : CheckWork(farm, &farm->humans[human], index);
    }
    if (StackIsHuman(stack)) return CheckGive(&farm->humans[FarmHumanOf(farm, index)], card);
    if (StackIsAnimal(stack)) return CheckFeed(&farm->animals[FarmAnimalOf(farm, index)], card);
    if (IsAnimalCard(card)) return "This card starts its own stack";

    if (StackIsBuildings(stack)) {
        if (IsSeedCard(card) || IsCropCard(card)) return CheckStore(stack, card);
        if (!IsBuildingCard(card)) return "Buildings only take crops, seeds and other buildings";
        return (stack->count < MAX_STACK_CARDS) ? NULL : "This stack is full";
    }
    if (StacksOnItself(card) && stack->cards[0] == card) return (stack->count < MAX_STACK_CARDS) ? NULL : "This stack is full";
    if (IsSiteCard(stack->cards[0])) return CheckSite(stack, card);
    if (card == CARD_SOIL || IsBuildingCard(card) || IsSiteCard(card)) return "This card starts its own stack";
    if (StackIsPile(stack)) return (stack->count < MAX_STACK_CARDS) ? NULL : "This stack is full";

    if (IsCropCard(card)) return "Crops don't grow on soil. Plant a seed.";
    if (IsToolCard(card) || IsHatCard(card)) return "Give this to a human";
    if (StackIsRipe(stack)) return "Harvest this crop first, with a human";
    if (StackHasWeeds(stack)) return "Put a human here to clear the weeds first";
    if (IsSeedCard(card)) return (StackSeed(stack) == CARD_NONE) ? NULL : "There is a seed here already";
    if (card == CARD_FERTILIZER) return IsFertilized(stack) ? "Already fertilized" : NULL;
    if (!StackHas(stack, card)) return NULL;
    return (card == CARD_WATER) ? "Already watered" : "Already sunny";
}

// Puts a card on top. The caller has checked that it can go there.
static void PushCard(Farm *farm, int index, Card card)
{
    Stack *stack = &farm->stacks[index];
    if (StackIsHuman(stack)) {
        Human *human = &farm->humans[FarmHumanOf(farm, index)];
        if (IsSupply(card) || IsCropCard(card)) {
            human->carried[card]++;
            return;
        }
        farm->cardsUsed[card]++;
        if (IsToolCard(card)) {
            const int uses = TakeTool(farm, card);
            human->tools[CardTool(card)] += uses;
            if (card >= CARD_IRON_HOE) human->iron[CardTool(card)] += uses;
        } else {
            farm->items[card]--;
            human->job = (Card)(CARD_FARMER + (card - CARD_STRAW_HAT));
            stack->cards[0] = human->job;
        }
        return;
    }
    if (StackIsAnimal(stack)) {
        Animal *animal = &farm->animals[FarmAnimalOf(farm, index)];
        if (card == AnimalEats(animal->card) && TakesFood(animal)) Feed(farm, animal);
        else animal->carried[card]++;
        return;
    }
    if (stack->count > 0 && IsSiteCard(stack->cards[0]) && card != stack->cards[0]) {
        AddToSite(stack, card, 1);
        return;
    }
    if (StackIsBuildings(stack) && !IsBuildingCard(card)) {
        for (int i = stack->count - 1; i >= 0; i--) {
            if (BuildingRoom(stack, i, card) == 0) continue;
            stack->buildings[i].stored[CardCrop(card)]++;
            return;
        }
    }
    stack->buildings[stack->count] = (Building){ 0 };
    stack->cards[stack->count++] = card;
    if (!StackIsPlot(stack)) {
        Settle(farm, index);
        return;
    }
    farm->cardsUsed[card]++;
    if (IsSeedCard(card)) farm->seeds[CardCrop(card)]--;    // Planted
    else farm->items[card]--;
    UpdatePlot(farm, index, 0);
}

int FarmPlaceCard(Farm *farm, float x, float y, Card card)
{
    if (FarmCheckHave(farm, card) != NULL) return -1;
    int index;
    if (card == CARD_SOIL) {
        index = FreeStack(farm);
        if (index < 0 || !FarmFindPlotRoom(farm, &x, &y, NULL, -1)) return -1;
        farm->stacks[index] = (Stack){ .x = x, .y = y };
        PushCard(farm, index, card);
        ClearHumans(farm);
        return index;
    }
    if (IsAnimalCard(card)) {
        Animal *animal = &farm->animals[FarmAnimalInHand(farm, card, 0)];
        index = FreeStack(farm);
        if (index < 0 || !FindAnimalRoom(farm, &x, &y, card, -1, &animal->pen, &animal->place)) return -1;
        farm->stacks[index] = (Stack){ .x = x, .y = y, .cards = { card }, .count = 1 };
        animal->stack = index;
        return index;
    }
    index = NewStack(farm, x, y, BOARD_CARD_HEIGHT);
    if (index < 0) return -1;
    if (IsHumanCard(card)) {
        farm->humans[FarmHumanInHand(farm, card, 0)].stack = index;
        farm->stacks[index].cards[0] = card;
        farm->stacks[index].count = 1;
    } else PushCard(farm, index, card);
    return index;
}

bool FarmStackCard(Farm *farm, int index, Card card)
{
    if (FarmCheckHave(farm, card) != NULL || FarmCheckStack(farm, index, card) != NULL) return false;
    if (!IsHumanCard(card)) {
        PushCard(farm, index, card);
        return true;
    }
    const int own = FreeStack(farm);
    if (own < 0) return false;
    Human *human = &farm->humans[FarmHumanInHand(farm, card, 0)];
    farm->stacks[own] = (Stack){ .cards = { card }, .count = 1 };
    human->stack = own;
    SendTo(farm, human, index);
    return true;
}

// Drops all these cards in piles near this place, and returns how many.
static int DropCards(Farm *farm, int cards[CARD_COUNT], float x, float y)
{
    const int total = CountCards(cards);

    int left = total;
    int pile = -1;
    for (Card card = 0; card < CARD_COUNT; card++) {
        for (; cards[card] > 0; left--) {
            if (pile < 0 || farm->stacks[pile].count == MAX_STACK_CARDS) {
                const int size = (left < MAX_STACK_CARDS) ? left : MAX_STACK_CARDS;
                pile = NewStack(farm, x, y, BOARD_CARD_HEIGHT + (size - 1)*(float)STACK_STEP);
            }
            cards[card]--;        // Without a pile it is in the hand now
            if (pile >= 0) PushCard(farm, pile, card);
        }
    }
    return total;
}

int FarmDropCarried(Farm *farm, int index, int first, float x, float y)
{
    if (index < 0 || index >= MAX_STACKS) return 0;
    const int human = FarmHumanOf(farm, index);
    const int animal = FarmAnimalOf(farm, index);
    int water[CARD_COUNT] = { 0 };
    int *carried = water;
    if (human >= 0) carried = farm->humans[human].carried;
    else if (animal >= 0) carried = farm->animals[animal].carried;
    else if (StackIsBuckets(&farm->stacks[index])) {
        for (int i = first; i < farm->stacks[index].count; i++) {
            water[CARD_WATER] += farm->stacks[index].buildings[i].stored[0];
            farm->stacks[index].buildings[i].stored[0] = 0;
        }
    }
    return DropCards(farm, carried, x, y);
}

int FarmDropTools(Farm *farm, int index, float x, float y)
{
    const int owner = FarmHumanOf(farm, index);
    if (owner < 0) return 0;
    Human *human = &farm->humans[owner];
    int cards[CARD_COUNT] = { 0 };
    for (int tool = 0; tool < TOOL_COUNT; tool++) {
        for (int iron = 0; iron < 2; iron++) {
            const int left = iron ? human->iron[tool] : human->tools[tool] - human->iron[tool];
            if (left <= 0) continue;
            const Card card = (Card)((iron ? CARD_IRON_HOE : CARD_HOE) + tool);
            const int count = (left + ToolCardUses(card) - 1)/ToolCardUses(card);
            cards[card] = count;
            farm->items[card] += count;
            farm->worn[card] += count*ToolCardUses(card) - left;
            farm->cardsUsed[card] -= count;     // They get used again
        }
        human->tools[tool] = human->iron[tool] = 0;
    }
    return DropCards(farm, cards, x, y);
}

bool FarmMovePlots(Farm *farm, const bool moving[MAX_STACKS], int index, float x, float y)
{
    if (!FarmFindPlotRoom(farm, &x, &y, moving, index)) return false;
    const Offset by = { x - farm->stacks[index].x, y - farm->stacks[index].y };
    for (int i = 0; i < MAX_STACKS; i++) {
        if (!moving[i]) continue;
        farm->stacks[i].x += by.x;
        farm->stacks[i].y += by.y;
        const int worker = FarmWorkerOn(farm, i);
        if (worker < 0) continue;
        farm->stacks[farm->humans[worker].stack].x = farm->stacks[i].x;
        farm->stacks[farm->humans[worker].stack].y = farm->stacks[i].y;
    }
    ClearHumans(farm);
    return true;
}

int FarmMoveCards(Farm *farm, int index, int first, float x, float y)
{
    Stack *stack = &farm->stacks[index];
    if (stack->count == 0) return -1;
    if (StackIsPlot(stack)) {
        bool moving[MAX_STACKS] = { false };
        moving[index] = true;
        return FarmMovePlots(farm, moving, index, x, y) ? index : -1;
    }
    if (first == 0 || !StackSplits(stack)) {
        if (StackIsAnimal(stack)) {
            // This is its new home. Whoever rides it stays on.
            Animal *animal = &farm->animals[FarmAnimalOf(farm, index)];
            int pen, place = 0;
            if (!FindAnimalRoom(farm, &x, &y, animal->card, index, &pen, &place)) return -1;
            animal->pen = pen;
            animal->place = place;
            animal->away = false;
            animal->target = -1;
            HopAnimal(farm, animal, x, y);
            animal->hopLeft = 0;
            return index;
        }
        if (!FarmFindStackRoom(farm, &x, &y, index)) return -1;
        stack->x = x;
        stack->y = y;
        if (stack->cards[0] == CARD_STABLE) MovePen(farm, index);
        if (StackIsHuman(stack)) {
            Human *human = &farm->humans[FarmHumanOf(farm, index)];
            human->on = -1;
            human->hopLeft = human->elapsed = human->idle = 0;
        }
        return index;
    }

    const int moved = stack->count - first;
    const int target = NewStack(farm, x, y, BOARD_CARD_HEIGHT + (moved - 1)*(float)STACK_STEP);
    if (target < 0) return -1;
    memcpy(farm->stacks[target].cards, &stack->cards[first], moved*sizeof stack->cards[0]);
    memcpy(farm->stacks[target].buildings, &stack->buildings[first], moved*sizeof stack->buildings[0]);
    farm->stacks[target].count = moved;
    stack->count = first;
    return target;
}

const char *FarmCheckRestack(const Farm *farm, int index, int first, int target)
{
    const Stack *stack = &farm->stacks[index];
    if (index == target) return NULL;
    if (StackIsHuman(stack)) return CheckWork(farm, &farm->humans[FarmHumanOf(farm, index)], target);
    if (!StackSplits(stack)) return "This stack stays on its own";

    // One card that fits is enough. Otherwise the lowest card gives the reason.
    for (int i = first; i < stack->count; i++)
        if (FarmCheckStack(farm, target, stack->cards[i]) == NULL) return NULL;
    return FarmCheckStack(farm, target, stack->cards[first]);
}

int FarmRestackCards(Farm *farm, int index, int first, int target)
{
    Stack *stack = &farm->stacks[index];
    if (index == target || FarmCheckRestack(farm, index, first, target) != NULL) return 0;
    if (StackIsHuman(stack)) {
        SendTo(farm, &farm->humans[FarmHumanOf(farm, index)], target);
        FreeHumans(farm);
        return 1;
    }
    int moved = 0;
    for (int i = first; i < stack->count; ) {
        const Card card = stack->cards[i];
        if (FarmCheckStack(farm, target, card) != NULL) {
            i++;
            continue;
        }
        const Building building = stack->buildings[i];
        RemoveCard(stack, i);
        PushCard(farm, target, card);
        if (IsBuildingCard(card) || StacksOnItself(card)) farm->stacks[target].buildings[farm->stacks[target].count - 1] = building;
        moved++;
    }
    FreeHumans(farm);
    return moved;
}

const char *FarmCheckTake(const Farm *farm, int index)
{
    const Stack *stack = &farm->stacks[index];
    if (StackIsAnimal(stack) && stack->cards[0] == CARD_COW) return "Cows stay in their enclosure";
    if (StackIsPile(stack) || StackIsHuman(stack) || StackIsAnimal(stack)) return NULL;
    if (!StackIsPlot(stack)) return "This stays on the board";
    if (StackHasWeeds(stack)) return "Clear the weeds first";
    return (StackSeed(stack) == CARD_NONE) ? NULL : "Only empty soil goes back into your hand";
}

bool FarmTakeCards(Farm *farm, int index, int first)
{
    Stack *stack = &farm->stacks[index];
    if (stack->count == 0 || FarmCheckTake(farm, index) != NULL) return false;
    if (StackIsHuman(stack)) ToHand(farm, &farm->humans[FarmHumanOf(farm, index)]);
    else if (StackIsAnimal(stack)) AnimalToHand(farm, &farm->animals[FarmAnimalOf(farm, index)]);
    else if (StackIsPile(stack)) stack->count = first;
    else {
        // The soil comes back, and what isn't applied yet too.
        for (int i = 0; i < stack->count; i++) {
            if (i > 0 && i < stack->applied) continue;
            farm->items[stack->cards[i]]++;
            farm->cardsUsed[stack->cards[i]]--;
        }
        stack->count = 0;
    }
    FreeHumans(farm);
    return true;
}

// ---------------------------------------------------------------- Market

int MarketLevel(Card card)
{
    switch (card) {
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_SOIL: return 0;
        case CARD_CARROT_SEED:
        case CARD_APPLE_SEED:
        case CARD_SUN: return 1;
        case CARD_HOE:
        case CARD_AXE:
        case CARD_ACORN:
        case CARD_FLAX_SEED:
        case CARD_CHERRY_SEED: return 2;
        case CARD_COW:
        case CARD_HORSE: return 3;
        default: return -1;
    }
}

// Nothing to plant, to harvest or to sell
static bool IsStuck(const Farm *farm)
{
    for (int crop = 0; crop < CROP_COUNT; crop++) if (farm->seeds[crop] > 0 || farm->crops[crop] > 0) return false;
    for (int i = 0; i < MAX_STACKS; i++) if (StackIsPlot(&farm->stacks[i]) && StackSeed(&farm->stacks[i]) != CARD_NONE) return false;
    return true;
}

int FarmPrice(const Farm *farm, Card card)
{
    int price = 0;
    if (farm->allFree) return 0;
    if (card == CARD_SOIL) price = (int)SettingGet(SET_SOIL_PRICE);
    else if (card == CARD_SUN) price = (int)SettingGet(SET_SUN_PRICE);
    else if (IsSeedCard(card)) price = (int)SettingGet(SET_WHEAT_SEED_PRICE + (int)CardCrop(card));
    else if (IsToolCard(card)) price = (int)SettingGet(SET_HOE_COINS + (card - CARD_HOE));
    else if (card == CARD_COW) price = (int)SettingGet(SET_COW_PRICE);
    else if (card == CARD_HORSE) price = (int)SettingGet(SET_HORSE_PRICE);
    return (card == CARD_WHEAT_SEED && farm->coins < price && IsStuck(farm)) ? 0 : price;
}

const char *FarmCheckBuy(const Farm *farm, Card card)
{
    if (MarketLevel(card) < 0) return "The market doesn't sell this";
    if (farm->allFree) return (IsAnimalCard(card) && farm->animalCount >= MAX_ANIMALS) ? TOO_MANY_ANIMALS : NULL;
    if (MarketLevel(card) > farm->marketLevel) return "Upgrade the market to unlock this";
    if (IsAnimalCard(card) && CheckStables(farm) != NULL) return CheckStables(farm);
    return (farm->coins >= FarmPrice(farm, card)) ? NULL : "Not enough coins";
}

bool FarmBuy(Farm *farm, Card card)
{
    if (FarmCheckBuy(farm, card) != NULL) return false;
    const int price = FarmPrice(farm, card);
    farm->coins -= price;
    CountTrade(&farm->trades.bought[card], 1, price);
    if (IsSeedCard(card)) GainSeeds(farm, CardCrop(card), 1);
    else if (IsAnimalCard(card)) {
        // Straight into a free enclosure. If there is no room for that, it waits in the hand.
        farm->animals[farm->animalCount++] = (Animal){ .card = card, .stack = -1, .target = -1, .pen = -1 };
        for (int i = 0; i < MAX_STACKS; i++) {
            float x = farm->stacks[i].x;
            float y = farm->stacks[i].y;
            int pen, place;
            if (farm->stacks[i].count == 0 || farm->stacks[i].cards[0] != CARD_STABLE || !FindPen(farm, &x, &y, -1, &pen, &place)) continue;
            FarmPlaceCard(farm, x, y, card);
            break;
        }
    } else farm->items[card]++;
    return true;
}

int FarmUpgradePrice(const Farm *farm)
{
    return (farm->marketLevel < MARKET_LEVELS && !farm->allFree) ? (int)SettingGet(SET_UPGRADE_1 + farm->marketLevel) : 0;
}

const char *FarmCheckGetFree(const Farm *farm, Card makes)
{
    if (!farm->allFree) return "Pile up the crops for it";
    if (makes == CARD_HOUSE && farm->humanCount >= MAX_HUMANS) return TOO_MANY_HUMANS;
    if (IsAnimalCard(makes) && farm->animalCount >= MAX_ANIMALS) return TOO_MANY_ANIMALS;
    const Size size = SizeOf(&(Stack){ .cards = { makes }, .count = 1 });
    float x = 0;
    float y = 0;
    return (FreeStack(farm) >= 0 && FindRoom(farm, &x, &y, size, -1)) ? NULL : "There is no room on the board";
}

int FarmGetFree(Farm *farm, Card makes, float x, float y)
{
    if (FarmCheckGetFree(farm, makes) != NULL) return -1;
    FindRoom(farm, &x, &y, SizeOf(&(Stack){ .cards = { makes }, .count = 1 }), -1);
    const int index = FreeStack(farm);
    farm->stacks[index] = (Stack){ .x = x, .y = y };
    PutMade(farm, index, makes, 1);
    return index;
}

const char *FarmCheckUpgrade(const Farm *farm)
{
    if (farm->marketLevel >= MARKET_LEVELS) return "The market sells everything";
    return (farm->coins >= FarmUpgradePrice(farm)) ? NULL : "Not enough coins";
}

bool FarmUpgrade(Farm *farm)
{
    if (FarmCheckUpgrade(farm) != NULL) return false;
    farm->coins -= FarmUpgradePrice(farm);
    farm->marketLevel++;
    return true;
}

// What was harvested jumps onto the mules and horses near the field. The rest stays in the hand.
static void LoadHarvest(Farm *farm, const Stack *stack, Harvest harvest)
{
    bool field[MAX_STACKS];
    FarmField(farm, (int)(stack - farm->stacks), field);
    for (int i = 0; i < farm->animalCount; i++) {
        Animal *mule = &farm->animals[i];
        if (!CanLoad(mule) || !FarmReachesField(farm, farm->stacks[mule->stack].x, farm->stacks[mule->stack].y, field)) continue;
        harvest.yield -= LoadMule(farm, mule, CropCard(harvest.crop), harvest.yield, stack->x, stack->y);
        harvest.seeds -= LoadMule(farm, mule, (Card)(CARD_WHEAT_SEED + (int)harvest.crop), harvest.seeds, stack->x, stack->y);
        harvest.wood -= LoadMule(farm, mule, CARD_WOOD, harvest.wood, stack->x, stack->y);
    }
}

// The wood that a fruit tree gives besides its fruit
static int RollWood(Farm *farm, Crop crop)
{
    if (crop != CROP_APPLE && crop != CROP_CHERRY) return 0;
    return RandomPercent(farm) < (int)SettingGet((crop == CROP_APPLE) ? SET_APPLE_WOOD_CHANCE : SET_CHERRY_WOOD_CHANCE);
}

static bool IsTree(Crop crop)
{
    return crop == CROP_APPLE || crop == CROP_CHERRY || crop == CROP_WOOD;
}

static void HarvestPlot(Farm *farm, Stack *stack, Human *human)
{
    const Crop crop = CardCrop(StackSeed(stack));
    Harvest harvest = { .crop = crop, .seeds = RollSeeds(farm, crop), .yield = RollYield(farm, crop), .wood = RollWood(farm, crop) };
    if (stack->fertilized) harvest.yield += (int)SettingGet(SET_FERTILIZER_CROPS);
    stack->fertilized = false;
    if (IsTree(crop) && human->tools[TOOL_AXE] > 0) {
        *((crop == CROP_WOOD) ? &harvest.yield : &harvest.wood) += (int)SettingGet(SET_AXE_WOOD);
        WearTool(farm, human, TOOL_AXE);
    }
    GainSeeds(farm, crop, harvest.seeds);
    GainCrops(farm, crop, harvest.yield);
    GainCrops(farm, CROP_WOOD, harvest.wood);
    AddEvent(farm, (Event){ .type = EVENT_HARVEST, .x = stack->x, .y = stack->y, .harvest = harvest });
    LoadHarvest(farm, stack, harvest);

    // The soil stays, and the sun until it runs out. The next crop needs its own seed and water.
    if (stack->sunCrops > 0) stack->sunCrops--;
    stack->growth = 0;
    for (int i = stack->count - 1; i >= 0; i--) {
        const Card card = stack->cards[i];
        const bool applied = i < stack->applied;
        const bool usedUp = IsSeedCard(card) || card == CARD_WATER || (card == CARD_SUN && applied && stack->sunCrops == 0);
        if (!usedUp) continue;
        RemoveCard(stack, i);
        if (applied) stack->applied--;
    }
}

const char *FarmCheckDiscard(const Farm *farm, Card card)
{
    if (!IsSeedCard(card) && !IsCropCard(card)) return "Only seeds and crops give coins";
    return (FarmInHand(farm, card) > 0) ? NULL : "Nothing to discard";
}

static int EarnCoins(Farm *farm, Card card, int count)
{
    const int earned = count*CardCoins(card);
    GainCoins(farm, earned);
    CountTrade(&farm->trades.sold[card], count, earned);
    return earned;
}

int FarmDiscard(Farm *farm, Card card, int count)
{
    if (FarmCheckDiscard(farm, card) != NULL) return 0;
    const int inHand = FarmInHand(farm, card);
    if (count > inHand) count = inHand;
    if (count <= 0) return 0;
    if (IsSeedCard(card)) farm->seeds[CardCrop(card)] -= count;
    else farm->crops[CardCrop(card)] -= count;
    return EarnCoins(farm, card, count);
}

// Only what gives coins goes. The rest of the pile stays.
int FarmDiscardCards(Farm *farm, int index, int first)
{
    Stack *stack = &farm->stacks[index];
    if (!StackIsPile(stack)) return 0;
    int earned = 0;
    for (int i = stack->count - 1; i >= first; i--) {
        const Card card = stack->cards[i];
        if (IsSeedCard(card)) farm->seeds[CardCrop(card)]--;
        else if (IsCropCard(card)) farm->crops[CardCrop(card)]--;
        else continue;
        RemoveCard(stack, i);
        earned += EarnCoins(farm, card, 1);
    }
    FreeHumans(farm);
    return earned;
}
