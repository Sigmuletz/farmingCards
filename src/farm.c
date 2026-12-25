#include "farm.h"

#include "settings.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

bool IsSeedCard(Card card)
{
    return card >= CARD_WHEAT_SEED && card <= CARD_APPLE_SEED;
}

bool IsCropCard(Card card)
{
    return card >= CARD_WHEAT && card <= CARD_DANDELION;
}

bool IsBuildingCard(Card card)
{
    return card == CARD_WAREHOUSE || card == CARD_SEED_VAULT;
}

Crop BuildingCrop(Card card)
{
    return (card == CARD_SEED_VAULT) ? CROP_WHEAT : CROP_CORN;
}

int BuildingSetting(Card card, int warehouseSetting)
{
    return warehouseSetting + ((card == CARD_SEED_VAULT) ? SET_VAULT_WHEAT - SET_WAREHOUSE_CORN : 0);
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
    if (card == CARD_DANDELION) return (int)SettingGet(SET_DANDELION_COINS);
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
        case CARD_WAREHOUSE:
        case CARD_SEED_VAULT: return (float)SettingGet(BuildingSetting(card, SET_WAREHOUSE_TIME));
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

bool StackIsPile(const Stack *stack)
{
    return stack->count > 0 && !StackIsPlot(stack) && !StackIsBuildings(stack);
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
    if (StackIsPile(stack) || (StackIsPlot(stack) && index < stack->applied)) return 1;
    if (StackIsPlot(stack) && index > stack->applied) return 0;
    const float elapsed = StackIsPlot(stack) ? stack->applyElapsed : stack->buildings[index].built;
    if (isinf(elapsed)) return 1;
    const float duration = CardApplyTime(stack->cards[index]);
    return (duration > 0) ? fminf(elapsed/duration, 0.99f) : 0;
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

float StackHeight(const Stack *stack)
{
    const int cards = StackIsPlot(stack) ? PLOT_CARDS : stack->count;
    return BOARD_CARD_HEIGHT + (cards - 1)*(float)STACK_STEP;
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
    else if (stack->applied > 0 && !StackHas(stack, CARD_SHOVEL)) stack->fallow += seconds;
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

// Applies the cards one after the other. With 0 seconds, cards that take no time still finish.
static void UpdateStack(Farm *farm, Stack *stack, float seconds)
{
    if (StackIsBuildings(stack)) {
        for (int i = 0; i < stack->count; i++) {
            float *built = &stack->buildings[i].built;
            *built += seconds;
            if (*built >= CardApplyTime(stack->cards[i])) *built = INFINITY;
        }
        return;
    }

    Card card;
    while ((card = StackApplying(stack)) != CARD_NONE) {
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
        if (card == CARD_SHOVEL) {
            if (!StackHasWeeds(stack)) {
                *stack = (Stack){ 0 };
                return;
            }
            // Only the weeds go. The soil stays, with its water and sun.
            stack->fallow = 0;
            RemoveCard(stack, --stack->applied);
            if (RandomPercent(farm) < (int)SettingGet(SET_DANDELION_CHANCE)) GainCrops(farm, CROP_DANDELION, 1);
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

// How many more cards of this type fit in a building. Admin can make it smaller than what is in it.
static int BuildingRoom(const Stack *stack, int index, Card card)
{
    if (stack->cards[index] != StorageBuilding(card) || !isinf(stack->buildings[index].built)) return 0;
    const int room = (int)SettingGet(BuildingSetting(stack->cards[index], SET_WAREHOUSE_STORAGE)) - BuildingStored(stack, index);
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

int FarmInHand(const Farm *farm, Card card)
{
    if (!IsSeedCard(card) && !IsCropCard(card)) return 0;
    const int owned = IsSeedCard(card) ? farm->seeds[CardCrop(card)] : farm->crops[CardCrop(card)];
    return owned - FarmOnBoard(farm, card) - FarmStored(farm, card);
}

int FarmCapacity(const Farm *farm, Card building)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (!StackIsBuildings(stack)) continue;
        for (int j = 0; j < stack->count; j++) count += stack->cards[j] == building && isinf(stack->buildings[j].built);
    }
    return count*(int)SettingGet(BuildingSetting(building, SET_WAREHOUSE_STORAGE));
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

// Crops leave the hand first, then the warehouses, then the loose piles.
static void SpendCrops(Farm *farm, Crop crop, int count)
{
    const int inHand = FarmInHand(farm, CropCard(crop));
    int fromPiles = count - ((inHand < count) ? inHand : count);
    fromPiles -= FarmTakeStored(farm, -1, 0, CropCard(crop), fromPiles);
    farm->crops[crop] -= count;
    for (int i = 0; i < MAX_STACKS; i++) {
        Stack *stack = &farm->stacks[i];
        if (!StackIsPile(stack)) continue;
        for (int j = stack->count - 1; j >= 0 && fromPiles > 0; j--) {
            if (stack->cards[j] != CropCard(crop)) continue;
            RemoveCard(stack, j);
            fromPiles--;
        }
    }
}

void FarmGive(Farm *farm, int coins, int cropsOfEach)
{
    GainCoins(farm, coins);
    for (int crop = 0; crop < CROP_COUNT; crop++) GainCrops(farm, crop, cropsOfEach);
}

void FarmUpdate(Farm *farm, float seconds)
{
    farm->time += seconds;
    for (int i = 0; i < MAX_STACKS; i++) UpdateStack(farm, &farm->stacks[i], seconds);
}

static bool IsFree(const Farm *farm, float x, float y, float height, int ignored)
{
    if (x < 0 || y < 0 || x > BOARD_WIDTH - BOARD_CARD_WIDTH || y > BOARD_HEIGHT - height) return false;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count == 0 || i == ignored) continue;
        if (fabsf(x - stack->x) < BOARD_CARD_WIDTH + STACK_GAP &&
            y < stack->y + StackHeight(stack) + STACK_GAP && stack->y < y + height + STACK_GAP) return false;
    }
    return true;
}

bool FarmFindRoom(const Farm *farm, float *x, float *y, float height, int ignored)
{
    // Whole pixels, so the drawing stays sharp and stacks that touch exactly don't count as overlapping.
    const float wantedX = roundf(fminf(fmaxf(*x, 0), BOARD_WIDTH - BOARD_CARD_WIDTH));
    const float wantedY = roundf(fminf(fmaxf(*y, 0), BOARD_HEIGHT - height));

    // The closest free place either keeps the wanted x or y, or touches a stack or the edge.
    float columns[2*MAX_STACKS + 3] = { wantedX, 0, BOARD_WIDTH - BOARD_CARD_WIDTH };
    float rows[2*MAX_STACKS + 3] = { wantedY, 0, BOARD_HEIGHT - height };
    int count = 3;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm->stacks[i];
        if (stack->count == 0 || i == ignored) continue;
        columns[count] = stack->x - BOARD_CARD_WIDTH - STACK_GAP;
        rows[count++] = stack->y - height - STACK_GAP;
        columns[count] = stack->x + BOARD_CARD_WIDTH + STACK_GAP;
        rows[count++] = stack->y + StackHeight(stack) + STACK_GAP;
    }

    float best = INFINITY;
    for (int row = 0; row < count; row++) {
        for (int column = 0; column < count; column++) {
            const float distance = hypotf(columns[column] - wantedX, rows[row] - wantedY);
            if (distance >= best || !IsFree(farm, columns[column], rows[row], height, ignored)) continue;
            best = distance;
            *x = columns[column];
            *y = rows[row];
        }
    }
    return best < INFINITY;
}

// Moves a stack that grew, if it now overlaps another one. On a full board it stays.
static void Settle(Farm *farm, int index)
{
    Stack *stack = &farm->stacks[index];
    FarmFindRoom(farm, &stack->x, &stack->y, StackHeight(stack), index);
}

// Returns a new stack without cards, or -1 if there is no room.
static int NewStack(Farm *farm, float x, float y, float height)
{
    if (!FarmFindRoom(farm, &x, &y, height, -1)) return -1;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm->stacks[i].count > 0) continue;
        farm->stacks[i] = (Stack){ .x = x, .y = y };
        return i;
    }
    return -1;
}

const char *FarmCheckHave(const Farm *farm, Card card)
{
    if (IsSeedCard(card)) return (FarmInHand(farm, card) > 0) ? NULL : "No seeds in your hand";
    if (IsCropCard(card)) return (FarmInHand(farm, card) > 0) ? NULL : "No crops in your hand";
    if (IsBuildingCard(card)) {
        if (farm->crops[BuildingCrop(card)] < (int)SettingGet(BuildingSetting(card, SET_WAREHOUSE_CORN)))
            return "Not enough crops for this building";
        if (farm->coins < (int)SettingGet(BuildingSetting(card, SET_WAREHOUSE_COINS))) return "Not enough coins for this building";
    }
    return NULL;
}

const char *FarmCheckPlace(const Farm *farm, Card card)
{
    if (card == CARD_SHOVEL) return "Drop the shovel on weeds or empty soil";
    return FarmCheckHave(farm, card);
}

// Can a seed or crop go into one of these buildings? The reason comes from the highest one that is meant for it.
static const char *CheckStore(const Stack *stack, Card card)
{
    const char *problem = IsCropCard(card) ? "Crops go in a warehouse" : "Seeds go in a seed vault";
    for (int i = 0; i < stack->count; i++) {
        if (stack->cards[i] != StorageBuilding(card)) continue;
        if (BuildingRoom(stack, i, card) > 0) return NULL;
        problem = isinf(stack->buildings[i].built) ? "It is full" : "It is still being built";
    }
    return problem;
}

const char *FarmCheckStack(const Farm *farm, int index, Card card)
{
    if (index < 0 || index >= MAX_STACKS || farm->stacks[index].count == 0) return "Drop it on a stack";
    const Stack *stack = &farm->stacks[index];

    if (StackIsBuildings(stack)) {
        if (IsSeedCard(card) || IsCropCard(card)) return CheckStore(stack, card);
        if (!IsBuildingCard(card)) return "Buildings only take crops, seeds and other buildings";
        return (stack->count < MAX_STACK_CARDS) ? NULL : "This stack is full";
    }
    if (card == CARD_SOIL || IsBuildingCard(card)) return "This card starts its own stack";
    if (StackIsPile(stack)) {
        if (card == CARD_SHOVEL) return "Drop the shovel on weeds or empty soil";
        return (stack->count < MAX_STACK_CARDS) ? NULL : "This stack is full";
    }

    if (IsCropCard(card)) return "Crops don't grow on soil. Plant a seed.";
    if (StackIsRipe(stack)) return "Harvest this crop first";
    if (StackHas(stack, CARD_SHOVEL)) return "The shovel is at work here";
    if (StackHasWeeds(stack) && card != CARD_SHOVEL) return "Clear the weeds with the shovel first";
    if (IsSeedCard(card)) return (StackSeed(stack) == CARD_NONE) ? NULL : "There is a seed here already";
    if (card == CARD_SHOVEL) return (StackSeed(stack) == CARD_NONE) ? NULL : "Only empty soil can be removed";
    if (!StackHas(stack, card)) return NULL;
    return (card == CARD_WATER) ? "Already watered" : "Already sunny";
}

// Puts a card on top. The caller has checked that it can go there.
static void PushCard(Farm *farm, int index, Card card)
{
    Stack *stack = &farm->stacks[index];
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
    UpdateStack(farm, stack, 0);
}

// A building is paid for.
static void PlayFromHand(Farm *farm, int index, Card card)
{
    PushCard(farm, index, card);
    if (!IsBuildingCard(card)) return;
    const int coins = (int)SettingGet(BuildingSetting(card, SET_WAREHOUSE_COINS));
    farm->cardsUsed[card]++;
    farm->coins -= coins;
    CountTrade(&farm->trades.boughtCards[card], 1, coins);
    SpendCrops(farm, BuildingCrop(card), (int)SettingGet(BuildingSetting(card, SET_WAREHOUSE_CORN)));
    UpdateStack(farm, &farm->stacks[index], 0);
}

int FarmPlaceCard(Farm *farm, float x, float y, Card card)
{
    if (FarmCheckPlace(farm, card) != NULL) return -1;
    const int index = NewStack(farm, x, y, StackHeight(&(Stack){ .cards = { card }, .count = 1 }));
    if (index < 0) return -1;

    PlayFromHand(farm, index, card);
    return index;
}

static bool IsTarget(const Farm *farm, int index, Card card)
{
    return (card == CARD_NONE) ? StackIsRipe(&farm->stacks[index]) : FarmCheckStack(farm, index, card) == NULL;
}

int FarmTargets(const Farm *farm, int index, Card card, int targets[MAX_STACKS])
{
    if (index < 0 || index >= MAX_STACKS || !IsTarget(farm, index, card)) return 0;
    if (card != CARD_NONE && FarmCheckHave(farm, card) != NULL) return 0;
    targets[0] = index;

    const Tool tool = (card == CARD_NONE) ? TOOL_SICKLE : CardTool(card);
    if (tool == TOOL_NONE || farm->tools[tool] != TOOL_ON || !StackIsPlot(&farm->stacks[index])) return 1;
    int most = (int)SettingGet(SET_TOOL_REACH);
    if (most > farm->toolPlots[tool]) most = farm->toolPlots[tool];
    if (card != CARD_NONE && IsSeedCard(card)) {
        const int seeds = FarmInHand(farm, card);
        if (most > seeds) most = seeds;
    }

    int count = 1;
    bool taken[MAX_STACKS] = { false };
    taken[index] = true;
    while (count < most) {
        int nearest = -1;
        float best = INFINITY;
        for (int i = 0; i < MAX_STACKS; i++) {
            const Stack *stack = &farm->stacks[i];
            if (taken[i] || !StackIsPlot(stack) || !IsTarget(farm, i, card)) continue;
            const float distance = hypotf(stack->x - farm->stacks[index].x, stack->y - farm->stacks[index].y);
            if (distance >= best) continue;
            best = distance;
            nearest = i;
        }
        if (nearest < 0) break;
        taken[nearest] = true;
        targets[count++] = nearest;
    }
    return count;
}

int FarmMoveCards(Farm *farm, int index, int first, float x, float y)
{
    Stack *stack = &farm->stacks[index];
    if (stack->count == 0) return -1;
    if (StackIsPlot(stack) || first == 0) {
        if (!FarmFindRoom(farm, &x, &y, StackHeight(stack), index)) return -1;
        stack->x = x;
        stack->y = y;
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
    if (StackIsPlot(stack)) return "This stack stays on its own";
    if (index == target) return NULL;

    // One card that fits is enough. Otherwise the lowest card gives the reason.
    for (int i = first; i < stack->count; i++)
        if (FarmCheckStack(farm, target, stack->cards[i]) == NULL) return NULL;
    return FarmCheckStack(farm, target, stack->cards[first]);
}

int FarmRestackCards(Farm *farm, int index, int first, int target)
{
    Stack *stack = &farm->stacks[index];
    if (index == target || StackIsPlot(stack)) return 0;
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
        if (IsBuildingCard(card)) farm->stacks[target].buildings[farm->stacks[target].count - 1] = building;
        moved++;
    }
    return moved;
}

void FarmTakeCards(Farm *farm, int index, int first)
{
    Stack *stack = &farm->stacks[index];
    if (StackIsPile(stack)) stack->count = first;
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

int FarmStackCard(Farm *farm, int index, Card card)
{
    int targets[MAX_STACKS];
    const int count = FarmTargets(farm, index, card, targets);
    const bool plot = count > 0 && StackIsPlot(&farm->stacks[index]);
    for (int i = 0; i < count; i++) PlayFromHand(farm, targets[i], card);
    if (plot) WearTool(farm, CardTool(card), count);
    return count;
}

bool FarmHarvest(Farm *farm, int index, Harvest *result)
{
    if (index < 0 || index >= MAX_STACKS || !StackIsRipe(&farm->stacks[index])) return false;

    Stack *stack = &farm->stacks[index];
    const Crop crop = CardCrop(StackSeed(stack));
    *result = (Harvest){
        .crop = crop,
        .seeds = RollSeeds(farm, crop),
        .yield = RollYield(farm, crop),
    };
    GainSeeds(farm, crop, result->seeds);
    GainCrops(farm, crop, result->yield);

    // The soil stays until it is removed with the shovel, and the sun until it runs out.
    // The next crop needs its own seed and water.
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
    return true;
}

int FarmHarvestAround(Farm *farm, int index, Harvest results[CROP_COUNT])
{
    for (int crop = 0; crop < CROP_COUNT; crop++) results[crop] = (Harvest){ .crop = crop };

    int targets[MAX_STACKS];
    const int count = FarmTargets(farm, index, CARD_NONE, targets);
    for (int i = 0; i < count; i++) {
        Harvest harvest;
        FarmHarvest(farm, targets[i], &harvest);
        results[harvest.crop].seeds += harvest.seeds;
        results[harvest.crop].yield += harvest.yield;
    }
    WearTool(farm, TOOL_SICKLE, count);
    return count;
}

int FarmDiscardable(const Farm *farm, Card card)
{
    const int inHand = FarmInHand(farm, card);
    if (!IsSeedCard(card)) return inHand;
    // The last seed stays, because wheat and corn can't be bought back.
    const int spare = farm->seeds[CardCrop(card)] - 1;
    return (inHand < spare) ? inHand : (spare > 0) ? spare : 0;
}

const char *FarmCheckDiscard(const Farm *farm, Card card)
{
    if (!IsSeedCard(card) && !IsCropCard(card)) return "Only seeds and crops give coins";
    if (FarmDiscardable(farm, card) > 0) return NULL;
    return IsSeedCard(card) ? "Keep your last seed to plant" : "Nothing to discard";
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
    const int available = FarmDiscardable(farm, card);
    if (count > available) count = available;
    if (count <= 0) return 0;

    if (IsSeedCard(card)) farm->seeds[CardCrop(card)] -= count;
    else SpendCrops(farm, CardCrop(card), count);

    return EarnCoins(farm, card, count);
}

int FarmDiscardCards(Farm *farm, int index, int first)
{
    Stack *stack = &farm->stacks[index];
    if (!StackIsPile(stack)) return 0;
    int earned = 0;
    for (int i = stack->count - 1; i >= first; i--) {
        const Card card = stack->cards[i];
        // The last seed stays here too. Water and sun are worth nothing.
        if (IsSeedCard(card)) {
            if (farm->seeds[CardCrop(card)] <= 1) continue;
            farm->seeds[CardCrop(card)]--;
        } else if (IsCropCard(card)) farm->crops[CardCrop(card)]--;
        RemoveCard(stack, i);
        if (CardCoins(card) > 0) earned += EarnCoins(farm, card, 1);
    }
    return earned;
}
