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

// Starts a plot with finished soil.
static int AddSoil(Farm *farm, float x, float y)
{
    const int index = FarmPlaceCard(farm, x, y, CARD_SOIL);
    CHECK(index >= 0);
    farm->stacks[index].applied = 1;
    farm->stacks[index].applyElapsed = 0;
    return index;
}

// Adds a ripe crop to an empty plot, without using a seed.
static void MakeRipe(Farm *farm, int index, Crop crop)
{
    Stack *stack = &farm->stacks[index];
    *stack = (Stack){ .x = stack->x, .y = stack->y, .cards = { CARD_SOIL, (Card)(CARD_WHEAT_SEED + (int)crop), CARD_WATER },
        .count = 3, .applied = 3, .growth = 1 };
}

static void TestGrowing(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 1);
    const int plot = FarmPlaceCard(&farm, 100, 100, CARD_SOIL);
    CHECK(plot >= 0);
    const Stack *stack = &farm.stacks[plot];
    Run(&farm, 0.9f);
    CHECK(StackApplying(stack) == CARD_SOIL);
    Run(&farm, 0.2f);
    CHECK(StackApplying(stack) == CARD_NONE && StackIsPlot(stack));

    CHECK(FarmStackCard(&farm, plot, CARD_WHEAT_SEED) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_CORN_SEED) == 0);
    CHECK(farm.seeds[CROP_WHEAT] == 2);
    Run(&farm, 30);
    CHECK(!StackIsGrowing(stack) && stack->growth == 0);    // No growth without water

    CHECK(FarmStackCard(&farm, plot, CARD_WATER) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_WATER) == 0);
    Run(&farm, 10.9f);
    CHECK(StackIsGrowing(stack));
    CHECK(!FarmHarvest(&farm, plot, &harvest));
    Run(&farm, 0.2f);
    CHECK(StackIsRipe(stack));
    CHECK(FarmCheckStack(&farm, plot, CARD_SUN) != NULL);

    CHECK(FarmHarvest(&farm, plot, &harvest));
    CHECK(harvest.crop == CROP_WHEAT && harvest.yield == 1);
    CHECK(farm.crops[CROP_WHEAT] == 1 && farm.crops[CROP_CORN] == 0);
    CHECK(farm.seeds[CROP_WHEAT] == 2 + harvest.seeds);
    CHECK(stack->count == 1 && stack->applied == 1 && stack->cards[0] == CARD_SOIL && stack->growth == 0);
}

// Cards can be stacked right away, in any order. They are applied one after the other.
static void TestStackingAhead(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    const int plot = FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    const Stack *stack = &farm.stacks[plot];
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_WATER) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_CORN_SEED) == 1);
    CHECK(stack->count == PLOT_CARDS && stack->applied == 0);
    FarmUpdate(&farm, 1.5f);
    CHECK(stack->applied == 2 && StackApplying(stack) == CARD_WATER && stack->sunCrops == 3);
    FarmUpdate(&farm, 2.5f);                    // Growing from second 2 on, with sun
    CHECK(fabsf(stack->growth - 0.4f) < 0.001f);
}

static void TestSun(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    const int plot = AddSoil(&farm, 0, 0);
    const Stack *stack = &farm.stacks[plot];
    FarmStackCard(&farm, plot, CARD_CORN_SEED);
    FarmStackCard(&farm, plot, CARD_WATER);
    FarmUpdate(&farm, 5);                   // 1 s of water, then 4 s of growth
    CHECK(fabsf(stack->growth - 0.4f) < 0.001f);
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) == 0);
    Run(&farm, 2.9f);
    CHECK(StackIsGrowing(stack));
    Run(&farm, 0.2f);                       // The remaining 6 s took 3 s
    CHECK(StackIsRipe(stack));
}

static void TestSunLasts(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 1);
    farm.seeds[CROP_WHEAT] = 9;
    const int plot = AddSoil(&farm, 0, 0);
    const Stack *stack = &farm.stacks[plot];

    // One sun card speeds up 3 crops, and is gone for the fourth.
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) == 1);
    for (int crop = 0; crop < 4; crop++) {
        CHECK(stack->sunCrops == 3 - crop && StackHas(stack, CARD_SUN) == (crop < 3));
        FarmStackCard(&farm, plot, CARD_WHEAT_SEED);
        FarmStackCard(&farm, plot, CARD_WATER);
        Run(&farm, 6.1f);
        CHECK(StackIsRipe(stack) == (crop < 3));
        FarmHarvest(&farm, plot, &harvest);
    }

    // Sun that is still being applied during the harvest stays.
    SettingSet(SET_SUN_TIME, 10);
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) == 1);
    Run(&farm, 6);
    CHECK(FarmHarvest(&farm, plot, &harvest));
    CHECK(stack->count == 2 && StackApplying(stack) == CARD_SUN);
    Run(&farm, 4.1f);
    CHECK(stack->sunCrops == 3);
    ResetSettings();
}

static void TestPlacing(void)
{
    Farm farm;
    FarmReset(&farm, 1);

    // It stays where you drop it, and moves just far enough to be on the board and next to other stacks.
    const Stack *first = &farm.stacks[FarmPlaceCard(&farm, 200, 150, CARD_SOIL)];
    CHECK(first->x == 200 && first->y == 150);
    const Stack *second = &farm.stacks[FarmPlaceCard(&farm, 210, 150, CARD_SOIL)];
    CHECK(second->x == 200 + BOARD_CARD_WIDTH + STACK_GAP && second->y == 150);
    const Stack *corner = &farm.stacks[FarmPlaceCard(&farm, 9999, -50, CARD_WATER)];
    CHECK(corner->x == BOARD_WIDTH - BOARD_CARD_WIDTH && corner->y == 0);

    // Fill the board with plots, then with single cards. Nothing overlaps or gets lost.
    FarmReset(&farm, 1);
    int plots = 0;
    while (FarmPlaceCard(&farm, 0, 0, CARD_SOIL) >= 0) plots++;
    CHECK(plots == 32);
    CHECK(farm.cardsUsed[CARD_SOIL] == plots);
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *a = &farm.stacks[i];
        if (a->count == 0) continue;
        CHECK(a->x >= 0 && a->y >= 0 && a->x + BOARD_CARD_WIDTH <= BOARD_WIDTH && a->y + StackHeight(a) <= BOARD_HEIGHT);
        for (int j = 0; j < i; j++) {
            const Stack *b = &farm.stacks[j];
            if (b->count == 0) continue;
            CHECK(fabsf(a->x - b->x) >= BOARD_CARD_WIDTH || a->y >= b->y + StackHeight(b) || b->y >= a->y + StackHeight(a));
        }
    }
    farm.crops[CROP_CORN] = 10;
    farm.coins = 10;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE) < 0);
    CHECK(farm.crops[CROP_CORN] == 10 && farm.coins == 10);     // A refusal costs nothing
    CHECK(FarmMoveCards(&farm, 0, 0, 50, 50) == 0);
}

static int Pile(Farm *farm, float x, float y, const Card *cards, int count)
{
    const int pile = FarmPlaceCard(farm, x, y, cards[0]);
    for (int i = 1; i < count; i++) CHECK(FarmStackCard(farm, pile, cards[i]) == 1);
    return pile;
}

static void TestPiles(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.crops[CROP_CORN] = 3;

    // Loose cards still belong to you, but aren't in the hand.
    const Card cards[] = { CARD_CORN, CARD_WHEAT_SEED, CARD_WATER, CARD_SUN, CARD_WHEAT_SEED };
    const int pile = Pile(&farm, 0, 0, cards, 5);
    CHECK(farm.stacks[pile].count == 5 && StackIsPile(&farm.stacks[pile]));
    CHECK(farm.crops[CROP_CORN] == 3 && FarmInHand(&farm, CARD_CORN) == 2);
    CHECK(farm.seeds[CROP_WHEAT] == 3 && FarmOnBoard(&farm, CARD_WHEAT_SEED) == 2);
    CHECK(farm.cardsUsed[CARD_WATER] == 0);
    CHECK(FarmCheckStack(&farm, pile, CARD_SOIL) != NULL && FarmCheckStack(&farm, pile, CARD_SHOVEL) != NULL);
    CHECK(FarmPlaceCard(&farm, 300, 300, CARD_SHOVEL) < 0);
    FarmUpdate(&farm, 20);                                      // Nothing happens in a pile
    CHECK(farm.stacks[pile].count == 5);

    // The upper cards come along.
    const int upper = FarmMoveCards(&farm, pile, 3, 300, 300);
    CHECK(upper != pile && farm.stacks[pile].count == 3 && farm.stacks[upper].count == 2);
    CHECK(farm.stacks[upper].cards[0] == CARD_SUN && farm.stacks[upper].cards[1] == CARD_WHEAT_SEED);
    CHECK(FarmRestackCards(&farm, upper, 0, pile) == 2 && farm.stacks[upper].count == 0 && farm.stacks[pile].count == 5);

    // Soil takes one of each and leaves the rest.
    const int plot = AddSoil(&farm, 200, 0);
    CHECK(FarmCheckRestack(&farm, pile, 0, plot) == NULL);
    CHECK(FarmRestackCards(&farm, pile, 0, plot) == 3);
    CHECK(farm.stacks[plot].count == 4 && farm.stacks[pile].count == 2 && farm.seeds[CROP_WHEAT] == 2);
    CHECK(farm.stacks[pile].cards[0] == CARD_CORN && farm.stacks[pile].cards[1] == CARD_WHEAT_SEED);
    CHECK(FarmCheckRestack(&farm, pile, 0, plot) != NULL);
    CHECK(FarmCheckRestack(&farm, plot, 0, pile) != NULL);      // A plot can't be piled up
    CHECK(FarmMoveCards(&farm, plot, 0, 400, 100) == plot && farm.stacks[plot].x == 400);

    FarmTakeCards(&farm, pile, 0);
    CHECK(farm.stacks[pile].count == 0 && FarmInHand(&farm, CARD_CORN) == 3 && FarmOnBoard(&farm, CARD_WHEAT_SEED) == 0);

    // Selling a pile keeps the last seed.
    farm.seeds[CROP_WHEAT] = 2;
    const Card goods[] = { CARD_WHEAT_SEED, CARD_CORN, CARD_WATER, CARD_WHEAT_SEED };
    const int sold = Pile(&farm, 0, 0, goods, 4);
    CHECK(FarmCheckHave(&farm, CARD_WHEAT_SEED) != NULL && FarmStackCard(&farm, sold, CARD_WHEAT_SEED) == 0);
    CHECK(FarmDiscardable(&farm, CARD_WHEAT_SEED) == 0 && FarmDiscardable(&farm, CARD_CORN) == 2);
    CHECK(FarmDiscardCards(&farm, sold, 0) == 3 && farm.coins == 3);
    CHECK(farm.stacks[sold].count == 1 && farm.seeds[CROP_WHEAT] == 1 && farm.crops[CROP_CORN] == 2);
    CHECK(farm.trades.sold[CARD_WATER].count == 0);

    // A pile moves up when it would grow off the board, and has a limit.
    const int tall = FarmPlaceCard(&farm, 500, BOARD_HEIGHT, CARD_WATER);
    int count = 1;
    while (FarmStackCard(&farm, tall, CARD_WATER) == 1) count++;
    CHECK(count == MAX_STACK_CARDS);
    CHECK(farm.stacks[tall].y + StackHeight(&farm.stacks[tall]) <= BOARD_HEIGHT);
}

static void TestSeedsPerHarvest(void)
{
    Farm farm;
    FarmReset(&farm, 12345);
    int counts[5] = { 0 };
    const int plot = AddSoil(&farm, 0, 0);

    for (int i = 0; i < 3000; i++) {
        Harvest harvest;
        MakeRipe(&farm, plot, CROP_CORN);
        FarmHarvest(&farm, plot, &harvest);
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

    const int plot = FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    CHECK(farm.stacks[plot].applied == 1);      // Right away, also while paused
    FarmStackCard(&farm, plot, CARD_CORN_SEED);
    FarmStackCard(&farm, plot, CARD_WATER);
    Run(&farm, 3.1f);
    CHECK(StackIsRipe(&farm.stacks[plot]));

    SettingSet(SET_CORN_GROW_TIME, -5);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);
    SettingSet(SET_CORN_GROW_TIME, NAN);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);

    // Chances over 100% in total favour 3 seeds.
    Harvest harvest;
    SettingSet(SET_CORN_TWO_SEEDS_CHANCE, 100);
    SettingSet(SET_CORN_THREE_SEEDS_CHANCE, 100);
    FarmHarvest(&farm, plot, &harvest);
    CHECK(harvest.seeds == 3);
    ResetSettings();
}

static void TestShovel(void)
{
    Farm farm;
    FarmReset(&farm, 1);

    // It takes water and sun away with the soil, but never a crop.
    int plot = AddSoil(&farm, 0, 0);
    FarmStackCard(&farm, plot, CARD_WATER);
    FarmStackCard(&farm, plot, CARD_SUN);
    Run(&farm, 1.1f);
    CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 1);
    CHECK(farm.stacks[plot].count == 0);

    plot = AddSoil(&farm, 0, 0);
    FarmStackCard(&farm, plot, CARD_WHEAT_SEED);
    CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 0);
    CHECK(farm.stacks[plot].count == 2);

    SettingSet(SET_SHOVEL_TIME, 1);
    plot = AddSoil(&farm, 200, 0);
    CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_WHEAT_SEED) == 0);
    Run(&farm, 1.1f);
    CHECK(farm.stacks[plot].count == 0);
    ResetSettings();
}

static void TestWeeds(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    const int plot = FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    const int planted = AddSoil(&farm, 200, 0);
    const Stack *stack = &farm.stacks[plot];
    FarmStackCard(&farm, planted, CARD_WHEAT_SEED);
    FarmStackCard(&farm, plot, CARD_WATER);
    Run(&farm, 60.5f);                      // The soil took the first second
    CHECK(!StackHasWeeds(stack));
    Run(&farm, 1);
    CHECK(StackHasWeeds(stack) && !StackHasWeeds(&farm.stacks[planted]));

    // They block everything but the shovel, also for the hoe.
    CHECK(FarmStackCard(&farm, plot, CARD_CORN_SEED) == 0 && FarmStackCard(&farm, plot, CARD_SUN) == 0);
    farm.tools[TOOL_HOE] = TOOL_ON;
    farm.toolPlots[TOOL_HOE] = 9;
    CHECK(FarmStackCard(&farm, AddSoil(&farm, 400, 0), CARD_CORN_SEED) == 1);

    // The shovel only takes the weeds. Used again, it takes the soil.
    CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 1);
    CHECK(!StackHasWeeds(stack) && stack->count == 2 && stack->applied == 2 && StackHas(stack, CARD_WATER));
    Run(&farm, 59);
    CHECK(!StackHasWeeds(stack));
    CHECK(FarmStackCard(&farm, plot, CARD_CORN_SEED) == 1 && stack->fallow == 0);
    Run(&farm, 11);
    Harvest harvest;
    CHECK(FarmHarvest(&farm, plot, &harvest));
    Run(&farm, 59);
    CHECK(!StackHasWeeds(stack));           // The minute starts at the harvest
    CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 1 && stack->count == 0);

    // A slow shovel keeps the weeds until it is done, and none grow under it.
    SettingSet(SET_SHOVEL_TIME, 5);
    const int slow = AddSoil(&farm, 0, 0);
    farm.stacks[slow].fallow = 59;
    FarmStackCard(&farm, slow, CARD_SHOVEL);
    Run(&farm, 5.1f);
    CHECK(farm.stacks[slow].count == 0);
    const int weedy = AddSoil(&farm, 0, 0);
    farm.stacks[weedy].fallow = INFINITY;
    FarmStackCard(&farm, weedy, CARD_SHOVEL);
    CHECK(StackHasWeeds(&farm.stacks[weedy]) && FarmStackCard(&farm, weedy, CARD_SHOVEL) == 0);
    Run(&farm, 5.1f);
    CHECK(!StackHasWeeds(&farm.stacks[weedy]) && farm.stacks[weedy].count == 1);
    ResetSettings();
}

static void TestDandelions(void)
{
    Farm farm;
    FarmReset(&farm, 12345);
    const int plot = AddSoil(&farm, 0, 0);
    for (int i = 0; i < 3000; i++) {
        farm.stacks[plot].fallow = INFINITY;
        CHECK(FarmStackCard(&farm, plot, CARD_SHOVEL) == 1 && farm.stacks[plot].count == 1);
    }
    CHECK(abs(farm.crops[CROP_DANDELION] - 1500) < 90);
    CHECK(farm.gained.crops[CROP_DANDELION] == farm.crops[CROP_DANDELION] && farm.seeds[CROP_DANDELION] == 0);

    // They are crops: they go in the hand, in a warehouse and on the discard pile.
    farm.crops[CROP_DANDELION] = 4;
    farm.crops[CROP_CORN] = farm.coins = 10;
    CHECK(FarmInHand(&farm, CARD_DANDELION) == 4 && FarmStackCard(&farm, plot, CARD_DANDELION) == 0);
    const int warehouse = FarmPlaceCard(&farm, 200, 0, CARD_WAREHOUSE);
    Run(&farm, 10.1f);
    CHECK(FarmStackCard(&farm, warehouse, CARD_DANDELION) == 1 && FarmStored(&farm, CARD_DANDELION) == 1);
    CHECK(FarmDiscard(&farm, CARD_DANDELION, 2) == 6 && farm.crops[CROP_DANDELION] == 2);
}

static void TestLastSeed(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.seeds[CROP_WHEAT] = 0;
    const int plot = AddSoil(&farm, 0, 0);
    CHECK(FarmStackCard(&farm, plot, CARD_WHEAT_SEED) == 0 && FarmPlaceCard(&farm, 200, 0, CARD_WHEAT_SEED) < 0);
    CHECK(FarmStackCard(&farm, plot, CARD_CORN_SEED) == 1);
    CHECK(FarmStackCard(&farm, -1, CARD_WATER) == 0 && FarmStackCard(&farm, MAX_STACKS - 1, CARD_WATER) == 0);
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
    CHECK(FarmStackCard(&farm, AddSoil(&farm, 0, 0), CARD_WHEAT) == 0);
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
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 0);

    // Both prices are needed, and a refusal costs nothing.
    farm.crops[CROP_CORN] = 9;
    farm.coins = 25;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE) < 0);
    farm.crops[CROP_CORN] = 12;
    farm.coins = 9;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE) < 0);
    CHECK(farm.crops[CROP_CORN] == 12 && farm.coins == 9);

    // Corn in the hand is spent first, and corn in loose piles last.
    farm.coins = 25;
    const Card corn[] = { CARD_CORN, CARD_CORN, CARD_CORN, CARD_CORN };
    const int pile = Pile(&farm, 300, 0, corn, 4);
    const int warehouse = FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE);
    CHECK(warehouse >= 0 && farm.coins == 15);
    CHECK(farm.crops[CROP_CORN] == 2 && FarmInHand(&farm, CARD_CORN) == 0 && farm.stacks[pile].count == 2);
    FarmTakeCards(&farm, pile, 0);
    Run(&farm, 9.9f);
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 0 && FarmStackCard(&farm, warehouse, CARD_CORN) == 0);
    Run(&farm, 0.2f);

    // Nothing goes in by itself, and only crops can go in.
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 50 && FarmInHand(&farm, CARD_CORN) == 2);
    for (int card = 0; card < CARD_WAREHOUSE; card++) if (!IsCropCard(card)) CHECK(FarmStackCard(&farm, warehouse, card) == 0);
    CHECK(FarmStackCard(&farm, warehouse, CARD_CORN) == 1 && farm.stacks[warehouse].count == 1);
    CHECK(FarmStored(&farm, CARD_CORN) == 1 && FarmInHand(&farm, CARD_CORN) == 1 && farm.crops[CROP_CORN] == 2);

    // A pile leaves behind what doesn't belong there.
    farm.crops[CROP_WHEAT] = 1;
    const Card mixed[] = { CARD_CORN, CARD_WATER, CARD_WHEAT, CARD_WHEAT_SEED };
    const int loose = Pile(&farm, 300, 0, mixed, 4);
    CHECK(FarmRestackCards(&farm, loose, 0, warehouse) == 2 && farm.stacks[loose].count == 2);
    CHECK(BuildingStored(&farm.stacks[warehouse], 0) == 3 && FarmInHand(&farm, CARD_CORN) == 0);
    CHECK(FarmCheckHave(&farm, CARD_CORN) != NULL);     // Take it out first

    // You get at most what is in there, and can't put in more than you hold.
    CHECK(FarmTakeStored(&farm, warehouse, 0, CARD_CORN, 5) == 2 && FarmInHand(&farm, CARD_CORN) == 2);
    CHECK(FarmStore(&farm, warehouse, 0, CARD_CORN, 5) == 2 && FarmStored(&farm, CARD_CORN) == 2);
    CHECK(FarmStore(&farm, warehouse, 0, CARD_WHEAT_SEED, 1) == 0);

    // Stored corn pays for a building once the hand is empty.
    farm.crops[CROP_CORN] = 11;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE) >= 0);
    CHECK(farm.crops[CROP_CORN] == 1 && FarmStored(&farm, CARD_CORN) == 1 && FarmInHand(&farm, CARD_CORN) == 0);
}

static void TestBuildingStacks(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    FarmGive(&farm, 40, 40);
    const int stack = FarmPlaceCard(&farm, 0, 0, CARD_WAREHOUSE);
    Run(&farm, 5);
    CHECK(FarmStackCard(&farm, stack, CARD_WAREHOUSE) == 1 && FarmStackCard(&farm, stack, CARD_SEED_VAULT) == 1);
    CHECK(farm.coins == 10 && farm.crops[CROP_CORN] == 20 && farm.crops[CROP_WHEAT] == 30);
    CHECK(FarmStackCard(&farm, AddSoil(&farm, 200, 0), CARD_WAREHOUSE) == 0 && farm.coins == 10);

    // Each one takes its own 10 s, also when the stack is taken apart and put together again.
    Run(&farm, 5.1f);
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 50 && FarmCapacity(&farm, CARD_SEED_VAULT) == 0);
    const int other = FarmMoveCards(&farm, stack, 1, 300, 0);
    CHECK(other != stack && farm.stacks[stack].count == 1 && farm.stacks[other].count == 2);
    CHECK(fabsf(StackProgress(&farm.stacks[other], 0) - 0.51f) < 0.01f);
    CHECK(FarmRestackCards(&farm, stack, 0, other) == 1 && farm.stacks[stack].count == 0);
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 50 && farm.cardsUsed[CARD_WAREHOUSE] == 2);
    Run(&farm, 5);
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 100 && FarmCapacity(&farm, CARD_SEED_VAULT) == 50);
    CHECK(farm.trades.boughtCards[CARD_SEED_VAULT].count == 1 && farm.coins == 10);

    // The highest one with room takes the card.
    SettingSet(SET_WAREHOUSE_STORAGE, 3);
    CHECK(farm.stacks[other].cards[1] == CARD_SEED_VAULT);
    for (int i = 0; i < 4; i++) CHECK(FarmStackCard(&farm, other, CARD_CORN) == 1);
    CHECK(FarmStackCard(&farm, other, CARD_WHEAT_SEED) == 1);
    CHECK(BuildingStored(&farm.stacks[other], 2) == 3 && BuildingStored(&farm.stacks[other], 1) == 1 && BuildingStored(&farm.stacks[other], 0) == 1);
    for (int i = 0; i < 2; i++) CHECK(FarmStackCard(&farm, other, CARD_WHEAT) == 1);
    CHECK(FarmStackCard(&farm, other, CARD_WHEAT) == 0);

    // What is inside moves along with a building.
    const int top = FarmMoveCards(&farm, other, 2, 300, 300);
    CHECK(BuildingStored(&farm.stacks[top], 0) == 3 && FarmTakeStored(&farm, top, 0, CARD_CORN, 2) == 2);
    CHECK(FarmRestackCards(&farm, top, 0, other) == 1 && BuildingStored(&farm.stacks[other], 2) == 1);

    // A smaller one keeps what it has, but takes nothing.
    SettingSet(SET_WAREHOUSE_STORAGE, 1);
    CHECK(FarmStored(&farm, CARD_CORN) == 2 && FarmStackCard(&farm, other, CARD_CORN) == 0);
    CHECK(FarmTakeStored(&farm, -1, 0, CARD_CORN, 5) == 2 && FarmStored(&farm, CARD_CORN) == 0);
    ResetSettings();
}

static void TestSeedVault(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.coins = 10;
    farm.crops[CROP_WHEAT] = 9;
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_SEED_VAULT) < 0);
    farm.crops[CROP_WHEAT] = 10;
    const int vault = FarmPlaceCard(&farm, 0, 0, CARD_SEED_VAULT);
    CHECK(vault >= 0 && farm.coins == 0 && farm.crops[CROP_WHEAT] == 0);
    Run(&farm, 10.1f);
    CHECK(FarmInHand(&farm, CARD_WHEAT_SEED) == 3 && FarmStored(&farm, CARD_WHEAT_SEED) == 0);

    // It takes the last seed too, and doesn't fill up the hand by itself.
    farm.crops[CROP_WHEAT] = 1;
    CHECK(FarmStackCard(&farm, vault, CARD_WHEAT) == 0);
    for (int i = 0; i < 3; i++) CHECK(FarmStackCard(&farm, vault, CARD_WHEAT_SEED) == 1);
    const int plot = AddSoil(&farm, 200, 0);
    CHECK(FarmStored(&farm, CARD_WHEAT_SEED) == 3 && FarmStackCard(&farm, plot, CARD_WHEAT_SEED) == 0);
    CHECK(FarmDiscardable(&farm, CARD_WHEAT_SEED) == 0);

    // The hoe only plants what is in the hand.
    farm.tools[TOOL_HOE] = TOOL_ON;
    farm.toolPlots[TOOL_HOE] = 20;
    AddSoil(&farm, 300, 0);
    AddSoil(&farm, 400, 0);
    CHECK(FarmTakeStored(&farm, vault, 0, CARD_WHEAT_SEED, 2) == 2 && FarmDiscardable(&farm, CARD_WHEAT_SEED) == 2);
    CHECK(FarmStackCard(&farm, plot, CARD_WHEAT_SEED) == 2);
    CHECK(farm.seeds[CROP_WHEAT] == 1 && FarmStored(&farm, CARD_WHEAT_SEED) == 1);
    CHECK(FarmTakeStored(&farm, vault, 0, CARD_WHEAT_SEED, 1) == 1 && FarmDiscardable(&farm, CARD_WHEAT_SEED) == 0);
}

static void HarvestCrop(Farm *farm, Crop crop)
{
    Harvest harvest;
    const int plot = AddSoil(farm, 0, 0);
    MakeRipe(farm, plot, crop);
    CHECK(FarmHarvest(farm, plot, &harvest));
    CHECK(FarmStackCard(farm, plot, CARD_SHOVEL) == 1);
}

static void TestHand(void)
{
    Farm farm;
    FarmReset(&farm, 1);

    // No limit on the hand, and a warehouse doesn't change that
    farm.stacks[MAX_STACKS - 1] = (Stack){ .x = 300, .cards = { CARD_WAREHOUSE }, .count = 1, .buildings = { { .built = INFINITY } } };
    for (int i = 0; i < 300; i++) HarvestCrop(&farm, CROP_WHEAT);
    CHECK(FarmInHand(&farm, CARD_WHEAT) == 300 && FarmStored(&farm, CARD_WHEAT) == 0);
    CHECK(FarmStore(&farm, -1, 0, CARD_WHEAT, 60) == 50 && FarmInHand(&farm, CARD_WHEAT) == 250);

    // Only the hand can be discarded.
    CHECK(FarmDiscard(&farm, CARD_WHEAT, 300) == 500 && FarmStored(&farm, CARD_WHEAT) == 50 && farm.crops[CROP_WHEAT] == 50);

    FarmGive(&farm, 50, 10);
    CHECK(farm.coins == 550 && FarmInHand(&farm, CARD_WHEAT) == 10 && FarmInHand(&farm, CARD_APPLE) == 10);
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

static void TestToolReach(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    int plots[7];
    for (int i = 0; i < 7; i++) plots[i] = AddSoil(&farm, i*80.0f, 0);
    farm.seeds[CROP_WHEAT] = 9;
    for (int tool = 0; tool < TOOL_COUNT; tool++) farm.toolPlots[tool] = 99;

    // One plot without the tools, and the nearest 4 that have no seed yet with them.
    CHECK(FarmStackCard(&farm, plots[1], CARD_WHEAT_SEED) == 1);
    farm.tools[TOOL_HOE] = TOOL_ON;
    CHECK(FarmStackCard(&farm, plots[0], CARD_WHEAT_SEED) == 4 && farm.seeds[CROP_WHEAT] == 4);
    CHECK(StackSeed(&farm.stacks[plots[4]]) == CARD_WHEAT_SEED && StackSeed(&farm.stacks[plots[5]]) == CARD_NONE);
    CHECK(FarmStackCard(&farm, plots[0], CARD_WHEAT_SEED) == 0 && farm.seeds[CROP_WHEAT] == 4);

    // It uses no seeds from piles, and doesn't spread over them.
    const int pile = FarmPlaceCard(&farm, 0, 300, CARD_WHEAT_SEED);
    CHECK(FarmStackCard(&farm, pile, CARD_WHEAT_SEED) == 1 && FarmStackCard(&farm, pile, CARD_WHEAT_SEED) == 1);
    CHECK(FarmStackCard(&farm, plots[6], CARD_WHEAT_SEED) == 1 && farm.seeds[CROP_WHEAT] == 3);

    farm.tools[TOOL_WATERING_CAN] = TOOL_ON;
    CHECK(FarmStackCard(&farm, plots[3], CARD_WATER) == 4);
    Run(&farm, 1.1f);
    CHECK(StackIsGrowing(&farm.stacks[plots[3]]) && !StackIsGrowing(&farm.stacks[plots[6]]));
    CHECK(FarmStackCard(&farm, plots[3], CARD_SUN) == 1);       // No tool spreads sun

    int targets[MAX_STACKS];
    MakeRipe(&farm, plots[0], CROP_WHEAT);
    MakeRipe(&farm, plots[6], CROP_WHEAT);
    CHECK(FarmTargets(&farm, plots[6], CARD_NONE, targets) == 1);
    farm.tools[TOOL_SICKLE] = TOOL_ON;
    CHECK(FarmTargets(&farm, plots[6], CARD_NONE, targets) == 2 && targets[0] == plots[6] && targets[1] == plots[0]);
    CHECK(FarmTargets(&farm, plots[1], CARD_NONE, targets) == 0);
}

static void TestToolWear(void)
{
    Farm farm;
    Harvest harvests[CROP_COUNT];
    FarmReset(&farm, 1);
    farm.coins = 30;
    farm.seeds[CROP_WHEAT] = 99;
    int plots[7];
    for (int i = 0; i < 7; i++) plots[i] = AddSoil(&farm, i*80.0f, 0);

    // Only the plots it works on count, and it never does more than it has left.
    SettingSet(SET_TOOL_PLOTS, 5);
    FarmBuyTool(&farm, TOOL_HOE);
    CHECK(FarmStackCard(&farm, plots[0], CARD_WHEAT_SEED) == 4 && farm.toolPlots[TOOL_HOE] == 1);
    CHECK(FarmStackCard(&farm, plots[0], CARD_WHEAT_SEED) == 0 && farm.toolPlots[TOOL_HOE] == 1);
    FarmPlaceCard(&farm, 0, 300, CARD_WHEAT_SEED);
    CHECK(farm.toolPlots[TOOL_HOE] == 1);
    FarmToggleTool(&farm, TOOL_HOE);
    CHECK(FarmStackCard(&farm, plots[4], CARD_WHEAT_SEED) == 1 && farm.toolPlots[TOOL_HOE] == 1);
    FarmToggleTool(&farm, TOOL_HOE);
    CHECK(FarmStackCard(&farm, plots[6], CARD_WHEAT_SEED) == 1 && farm.tools[TOOL_HOE] == TOOL_FOR_SALE);
    CHECK(StackSeed(&farm.stacks[plots[6]]) != CARD_NONE && StackSeed(&farm.stacks[plots[5]]) == CARD_NONE);

    SettingSet(SET_TOOL_PLOTS, 3);
    CHECK(FarmBuyTool(&farm, TOOL_SICKLE) && farm.toolPlots[TOOL_SICKLE] == 3);
    for (int i = 0; i < 4; i++) MakeRipe(&farm, plots[i], (i == 1) ? CROP_CORN : CROP_WHEAT);
    CHECK(FarmHarvestAround(&farm, plots[0], harvests) == 3);
    CHECK(harvests[CROP_WHEAT].yield == 2 && harvests[CROP_CORN].yield == 1);
    CHECK(StackIsRipe(&farm.stacks[plots[3]]) && farm.tools[TOOL_SICKLE] == TOOL_FOR_SALE);
    CHECK(FarmHarvestAround(&farm, plots[3], harvests) == 1);
    CHECK(FarmHarvestAround(&farm, plots[3], harvests) == 0);
    ResetSettings();
}

static void TestApples(void)
{
    Farm farm;
    Harvest harvest;
    FarmReset(&farm, 12345);
    const int plot = AddSoil(&farm, 0, 0);
    const Stack *stack = &farm.stacks[plot];
    CHECK(farm.seeds[CROP_APPLE] == 0);

    // The market
    farm.coins = 14;
    CHECK(!FarmBuyAppleSeed(&farm) && farm.coins == 14 && farm.seeds[CROP_APPLE] == 0);
    farm.coins = 31;
    CHECK(FarmBuyAppleSeed(&farm) && FarmBuyAppleSeed(&farm) && !FarmBuyAppleSeed(&farm));
    CHECK(farm.coins == 1 && farm.seeds[CROP_APPLE] == 2);
    CHECK(farm.gained.seeds[CROP_APPLE] == 2);

    // 1 s of water, then 30 s of growth. The tree is gone after the harvest.
    CHECK(FarmStackCard(&farm, plot, CARD_APPLE_SEED) == 1);
    CHECK(StackSeed(stack) == CARD_APPLE_SEED && farm.seeds[CROP_APPLE] == 1);
    FarmStackCard(&farm, plot, CARD_WATER);
    Run(&farm, 30.9f);
    CHECK(StackIsGrowing(stack));
    Run(&farm, 0.2f);
    CHECK(FarmHarvest(&farm, plot, &harvest));
    CHECK(stack->count == 1 && farm.crops[CROP_APPLE] == harvest.yield);
    CHECK(farm.seeds[CROP_APPLE] == 1 + harvest.seeds);
    CHECK(farm.gained.crops[CROP_APPLE] == harvest.yield && farm.gained.seeds[CROP_APPLE] == 2 + harvest.seeds);

    // 2 to 5 apples and 1 or 2 seeds, each equally often
    int apples[6] = { 0 };
    int seeds[3] = { 0 };
    for (int i = 0; i < 4000; i++) {
        MakeRipe(&farm, plot, CROP_APPLE);
        FarmHarvest(&farm, plot, &harvest);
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
    MakeRipe(&farm, plot, CROP_APPLE);
    FarmHarvest(&farm, plot, &harvest);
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

    const int plot = FarmPlaceCard(&farm, 0, 0, CARD_SOIL);
    Run(&farm, 1.1f);
    FarmStackCard(&farm, plot, CARD_WHEAT_SEED);
    FarmStackCard(&farm, plot, CARD_WATER);
    CHECK(FarmStackCard(&farm, plot, CARD_WATER) == 0);     // A card that can't be placed doesn't count
    FarmPlaceCard(&farm, 200, 0, CARD_WATER);               // Neither does a loose one
    Run(&farm, 11.1f);
    CHECK(FarmHarvest(&farm, plot, &harvest));

    Sample sample = HistorySample(&farm);
    CHECK(sample.cardsUsed[CARD_SOIL] == 1 && sample.cardsUsed[CARD_WATER] == 1 && sample.cardsUsed[CARD_SUN] == 0);
    CHECK(sample.gained.crops[CROP_WHEAT] == 1 && sample.owned.crops[CROP_WHEAT] == 1);
    CHECK(sample.gained.seeds[CROP_WHEAT] == 3 + harvest.seeds && sample.used.seeds[CROP_WHEAT] == 1);

    FarmDiscard(&farm, CARD_WHEAT, 1);
    FarmGive(&farm, 50, 10);
    FarmPlaceCard(&farm, 300, 0, CARD_WAREHOUSE);
    FarmBuyTool(&farm, TOOL_WATERING_CAN);
    FarmPlaceCard(&farm, 0, 200, CARD_SOIL);
    CHECK(FarmStackCard(&farm, plot, CARD_WATER) == 2);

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
    TestStackingAhead();
    TestSunLasts();
    TestPlacing();
    TestPiles();
    TestSeedsPerHarvest();
    TestSettings();
    TestShovel();
    TestWeeds();
    TestDandelions();
    TestLastSeed();
    TestDiscard();
    TestWarehouse();
    TestBuildingStacks();
    TestSeedVault();
    TestHand();
    TestBuyingTools();
    TestToolReach();
    TestToolWear();
    TestApples();
    TestTotals();
    TestHistoryLength();
    printf(failures ? "%d checks failed\n" : "All farm checks passed\n", failures);
    return failures ? 1 : 0;
}
