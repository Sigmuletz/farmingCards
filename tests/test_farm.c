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

// A farm with plenty of everything
static void Rich(Farm *farm)
{
    FarmReset(farm, 1);
    farm->coins = 1000;
    for (int crop = 0; crop < CROP_COUNT; crop++) farm->crops[crop] = 50;
    for (int crop = 0; crop < CROP_PLANTED_COUNT; crop++) farm->seeds[crop] = 50;
    farm->items[CARD_SOIL] = farm->items[CARD_WATER] = farm->items[CARD_SUN] = farm->items[CARD_FERTILIZER] = 50;
    farm->items[CARD_HOE] = farm->items[CARD_AXE] = farm->items[CARD_STRAW_HAT] = 5;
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

static int Pile(Farm *farm, float x, float y, Card card, int count)
{
    const int pile = FarmPlaceCard(farm, x, y, card);
    for (int i = 1; i < count; i++) CHECK(FarmStackCard(farm, pile, card));
    return pile;
}

static bool IsAt(const Farm *farm, int human, int stack)
{
    return farm->humans[human].on == stack && farm->humans[human].hopLeft <= 0;
}

static void TestStart(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    CHECK(farm.coins == 5 && farm.humanCount == 1 && FarmInHand(&farm, CARD_HUMAN) == 1);
    CHECK(FarmInHand(&farm, CARD_SOIL) == 1 && FarmInHand(&farm, CARD_WATER) == 0);
    CHECK(farm.stacks[0].cards[0] == CARD_WELL && !StackIsPile(&farm.stacks[0]));
    for (int crop = 0; crop < CROP_PLANTED_COUNT; crop++) CHECK(farm.seeds[crop] == 0);

    // The first crop, from nothing but the start
    CHECK(FarmBuy(&farm, CARD_WHEAT_SEED) && farm.coins == 4);
    const int plot = FarmPlaceCard(&farm, 100, 100, CARD_SOIL);
    CHECK(FarmPlaceCard(&farm, 300, 100, CARD_SOIL) < 0);       // There was only one
    CHECK(FarmStackCard(&farm, 0, CARD_HUMAN) && FarmInHand(&farm, CARD_HUMAN) == 0);
    Run(&farm, 2.9f);
    CHECK(FarmInHand(&farm, CARD_WATER) == 0);
    Run(&farm, 0.2f);
    CHECK(FarmInHand(&farm, CARD_WATER) == 1);
    Run(&farm, 3);
    CHECK(FarmInHand(&farm, CARD_WATER) == 2 && IsAt(&farm, 0, 0));     // He goes on until you take him away
    CHECK(FarmStackCard(&farm, plot, CARD_WHEAT_SEED) && FarmStackCard(&farm, plot, CARD_WATER));
    CHECK(farm.seeds[CROP_WHEAT] == 0 && FarmInHand(&farm, CARD_WATER) == 1);

    // Nothing is planted without him.
    const Stack *stack = &farm.stacks[plot];
    Run(&farm, 5);
    CHECK(stack->applied == 1);
    const int human = farm.humans[0].stack;
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 2.1f);
    CHECK(stack->applied == 3 && StackIsGrowing(stack));
    CHECK(farm.humans[0].on < 0 && farm.stacks[human].count == 1);      // He makes room
    CHECK(FarmCheckRestack(&farm, human, 0, plot) != NULL);             // Nothing to do while it grows
    Run(&farm, 10.1f);
    CHECK(StackIsRipe(stack) && farm.crops[CROP_WHEAT] == 0);
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 1.1f);
    CHECK(farm.crops[CROP_WHEAT] == 1 && farm.seeds[CROP_WHEAT] >= 1 && stack->count == 1);
    CHECK(farm.eventCount > 0 && farm.events[farm.eventCount - 1].type == EVENT_HARVEST);
}

// Cards can be stacked in any order. They are applied one after the other.
static void TestGrowing(void)
{
    Farm farm;
    Rich(&farm);
    const int plot = AddSoil(&farm, 0, 0);
    const Stack *stack = &farm.stacks[plot];
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) && FarmStackCard(&farm, plot, CARD_WATER) && FarmStackCard(&farm, plot, CARD_CORN_SEED));
    CHECK(!FarmStackCard(&farm, plot, CARD_SUN) && !FarmStackCard(&farm, plot, CARD_WATER) && !FarmStackCard(&farm, plot, CARD_WHEAT_SEED));
    CHECK(!FarmStackCard(&farm, plot, CARD_CORN) && !FarmStackCard(&farm, plot, CARD_HOE));
    CHECK(stack->count == PLOT_CARDS && farm.items[CARD_SUN] == 49 && farm.seeds[CROP_CORN] == 49);
    CHECK(FarmStackCard(&farm, plot, CARD_HUMAN) && FarmWorkerOn(&farm, plot) == 0);
    FarmUpdate(&farm, 1.5f);
    CHECK(stack->applied == 2 && StackApplying(stack) == CARD_WATER && stack->sunCrops == 3);
    CHECK(fabsf(FarmWorkProgress(&farm, 0) - 0.5f) < 0.01f);
    FarmUpdate(&farm, 1.5f);
    FarmUpdate(&farm, 2);                       // Growing from second 3 on, twice as fast
    CHECK(fabsf(stack->growth - 0.4f) < 0.001f);

    // One sun card speeds up 3 crops.
    for (int crop = 0; crop < 3; crop++) {
        CHECK(stack->sunCrops == 3 - crop && StackHas(stack, CARD_SUN));
        MakeRipe(&farm, plot, CROP_CORN);
        farm.stacks[plot].cards[3] = CARD_SUN;
        farm.stacks[plot].count = farm.stacks[plot].applied = 4;
        farm.stacks[plot].sunCrops = 3 - crop;
        CHECK(FarmRestackCards(&farm, farm.humans[0].stack, 0, plot) == 1);
        Run(&farm, 1.1f);
    }
    CHECK(stack->count == 1 && stack->sunCrops == 0);
}

static void TestTakingOver(void)
{
    Farm farm;
    Rich(&farm);
    farm.humans[farm.humanCount++] = (Human){ .stack = -1, .on = -1, .job = CARD_HUMAN, .making = CARD_NONE };
    const int plot = AddSoil(&farm, 0, 0);
    CHECK(FarmCheckStack(&farm, plot, CARD_HUMAN) != NULL);         // Bare soil
    FarmStackCard(&farm, plot, CARD_WHEAT_SEED);
    CHECK(FarmStackCard(&farm, plot, CARD_HUMAN) && !FarmStackCard(&farm, plot, CARD_HUMAN));

    // Taking him away stops the work, and it goes on from there.
    Run(&farm, 0.5f);
    CHECK(FarmTakeCards(&farm, farm.humans[0].stack, 0) && FarmInHand(&farm, CARD_HUMAN) == 2);
    Run(&farm, 5);
    CHECK(farm.stacks[plot].applied == 1);
    CHECK(FarmStackCard(&farm, plot, CARD_HUMAN));
    Run(&farm, 0.6f);
    CHECK(farm.stacks[plot].applied == 2);

    // A held human waits.
    CHECK(FarmStackCard(&farm, 0, CARD_HUMAN));
    farm.humans[1].held = true;
    Run(&farm, 5);
    CHECK(farm.items[CARD_WATER] == 50);

    // He stays with a plot that moves.
    MakeRipe(&farm, plot, CROP_WHEAT);
    farm.humans[1].held = false;
    CHECK(FarmRestackCards(&farm, farm.humans[1].stack, 0, plot) == 1);
    CHECK(FarmMoveCards(&farm, plot, 0, 300, 300) == plot && farm.humans[1].on == plot);
}

static void TestPlacing(void)
{
    Farm farm;
    Rich(&farm);
    farm.stacks[0].count = 0;

    // It stays where you drop it, and moves just far enough to be on the board and next to other stacks.
    const Stack *first = &farm.stacks[FarmPlaceCard(&farm, 200, 150, CARD_SOIL)];
    CHECK(first->x == 200 && first->y == 150);
    const Stack *second = &farm.stacks[FarmPlaceCard(&farm, 210, 150, CARD_SOIL)];
    CHECK(second->x == 200 + BOARD_CARD_WIDTH + STACK_GAP && second->y == 150);
    const Stack *corner = &farm.stacks[FarmPlaceCard(&farm, 9999, -50, CARD_WATER)];
    CHECK(corner->x == BOARD_WIDTH - BOARD_CARD_WIDTH && corner->y == 0);

    // Fill the board with plots. Nothing overlaps or gets lost.
    Rich(&farm);
    farm.stacks[0].count = 0;
    farm.items[CARD_SOIL] = 200;
    int plots = 0;
    while (FarmPlaceCard(&farm, 0, 0, CARD_SOIL) >= 0) plots++;
    CHECK(plots == 21*7 && farm.items[CARD_SOIL] == 200 - plots);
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

    // A human can still work on a full board, and goes back into the hand after that.
    MakeRipe(&farm, 5, CROP_WHEAT);
    CHECK(FarmPlaceCard(&farm, 0, 0, CARD_HUMAN) < 0 && FarmStackCard(&farm, 5, CARD_HUMAN));
    Run(&farm, 1.1f);
    CHECK(farm.crops[CROP_WHEAT] == 51 && FarmInHand(&farm, CARD_HUMAN) == 1);
}

static void TestFields(void)
{
    Farm farm;
    bool field[MAX_STACKS];
    Rich(&farm);
    farm.stacks[0].count = 0;

    // Soil snaps to a side of soil that is near, and stays on its own further away.
    const int first = AddSoil(&farm, 200, 150);
    const int right = AddSoil(&farm, 200 + PLOT_WIDTH + 30, 170);
    const int below = AddSoil(&farm, 190, 150 + PLOT_HEIGHT - 20);
    const int away = AddSoil(&farm, 400, 300);
    CHECK(farm.stacks[right].x == 200 + PLOT_WIDTH && farm.stacks[right].y == 150);
    CHECK(farm.stacks[below].x == 200 && farm.stacks[below].y == 150 + PLOT_HEIGHT);
    CHECK(farm.stacks[away].x == 400 && farm.stacks[away].y == 300);
    CHECK(FarmField(&farm, below, field) == 3 && field[first] && field[right] && field[below] && !field[away]);
    CHECK(FarmField(&farm, away, field) == 1 && FarmPlotAt(&farm, 400, 300) == away && FarmPlotAt(&farm, 401, 300) < 0);

    // Other cards leave room for the fence.
    const int pile = FarmPlaceCard(&farm, 200 - BOARD_CARD_WIDTH, 150, CARD_WATER);
    CHECK(farm.stacks[pile].x <= 200 - BOARD_CARD_WIDTH - FENCE_ROOM);
    FarmTakeCards(&farm, pile, 0);

    // A field moves as one, with whoever works there, and stops at the edge of the board.
    FarmStackCard(&farm, below, CARD_WATER);
    FarmStackCard(&farm, below, CARD_HUMAN);
    FarmField(&farm, first, field);
    CHECK(FarmMovePlots(&farm, field, first, 100, 100) && farm.humans[0].on == below);
    CHECK(farm.stacks[first].x == 100 && farm.stacks[first].y == 100 && farm.stacks[below].y == 100 + PLOT_HEIGHT);
    CHECK(FarmMovePlots(&farm, field, right, -500, -500) && farm.stacks[first].x == FENCE_ROOM && farm.stacks[first].y == FENCE_ROOM);
    CHECK(FarmField(&farm, first, field) == 3);

    // Two fields become one. Here the right plot ends up above the one that was on its own.
    CHECK(FarmMovePlots(&farm, field, right, 390, 300 - PLOT_HEIGHT + 10));
    CHECK(farm.stacks[right].x == 400 && farm.stacks[right].y == 300 - PLOT_HEIGHT && FarmField(&farm, away, field) == 4);

    // One plot can leave the field.
    CHECK(FarmMoveCards(&farm, right, 0, 100, 20) == right);
    CHECK(FarmField(&farm, first, field) == 3 && FarmField(&farm, away, field) == 3 && FarmField(&farm, right, field) == 1);

    // Someone who waits in the way steps aside.
    Run(&farm, 3);
    Stack *human = &farm.stacks[farm.humans[0].stack];
    CHECK(farm.humans[0].on < 0);
    human->x = 100 + PLOT_WIDTH;
    human->y = 20;
    const int next = AddSoil(&farm, 100 + PLOT_WIDTH, 20);
    CHECK(farm.stacks[next].x == 100 + PLOT_WIDTH && farm.stacks[next].y == 20 && farm.humans[0].hopLeft > 0);
    CHECK(fabsf(human->x - farm.stacks[next].x) >= PLOT_WIDTH || human->y >= 20 + PLOT_HEIGHT);
}

static void TestPiles(void)
{
    Farm farm;
    Rich(&farm);

    // Loose cards still belong to you, but aren't in the hand.
    const int pile = FarmPlaceCard(&farm, 0, 0, CARD_CORN);
    const Card cards[] = { CARD_WHEAT_SEED, CARD_WATER, CARD_SUN, CARD_WHEAT_SEED };
    for (int i = 0; i < 4; i++) CHECK(FarmStackCard(&farm, pile, cards[i]));
    CHECK(farm.stacks[pile].count == 5 && StackIsPile(&farm.stacks[pile]));
    CHECK(farm.crops[CROP_CORN] == 50 && FarmInHand(&farm, CARD_CORN) == 49 && FarmInHand(&farm, CARD_WATER) == 49);
    CHECK(FarmCheckStack(&farm, pile, CARD_SOIL) != NULL && FarmCheckStack(&farm, pile, CARD_HUMAN) == NULL);

    // The upper cards come along.
    const int upper = FarmMoveCards(&farm, pile, 3, 300, 300);
    CHECK(upper != pile && farm.stacks[pile].count == 3 && farm.stacks[upper].count == 2);
    CHECK(FarmRestackCards(&farm, upper, 0, pile) == 2 && farm.stacks[upper].count == 0 && farm.stacks[pile].count == 5);

    // Soil takes one of each and leaves the rest.
    const int plot = AddSoil(&farm, 200, 0);
    CHECK(FarmRestackCards(&farm, pile, 0, plot) == 3);
    CHECK(farm.stacks[plot].count == 4 && farm.stacks[pile].count == 2 && farm.seeds[CROP_WHEAT] == 49 && farm.items[CARD_WATER] == 49);
    CHECK(FarmCheckRestack(&farm, pile, 0, plot) != NULL && FarmCheckRestack(&farm, plot, 0, pile) != NULL);
    CHECK(FarmTakeCards(&farm, pile, 0) && FarmInHand(&farm, CARD_CORN) == 50);
    CHECK(!FarmTakeCards(&farm, plot, 0) && !FarmTakeCards(&farm, 0, 0));       // Not a planted plot, nor the well

    // Empty soil comes back, with what isn't applied yet.
    const int empty = AddSoil(&farm, 300, 0);
    FarmStackCard(&farm, empty, CARD_WATER);
    const int soil = farm.items[CARD_SOIL];
    CHECK(FarmTakeCards(&farm, empty, 0) && farm.items[CARD_SOIL] == soil + 1 && farm.items[CARD_WATER] == 49);

    // A pile has a limit, and moves up when it would grow off the board.
    const int tall = FarmPlaceCard(&farm, 500, BOARD_HEIGHT, CARD_WATER);
    int count = 1;
    while (FarmStackCard(&farm, tall, CARD_WATER)) count++;
    CHECK(count == MAX_STACK_CARDS && farm.stacks[tall].y + StackHeight(&farm.stacks[tall]) <= BOARD_HEIGHT);
}

static void TestRecipes(void)
{
    Farm farm;
    Rich(&farm);
    int pile = Pile(&farm, 0, 0, CARD_WHEAT, 9);
    CHECK(StackRecipe(&farm.stacks[pile]) == CARD_NONE && !FarmStackCard(&farm, pile, CARD_HUMAN));
    FarmStackCard(&farm, pile, CARD_WHEAT);
    CHECK(StackRecipe(&farm.stacks[pile]) == CARD_STRAW_HAT);
    Run(&farm, 20);
    CHECK(farm.stacks[pile].count == 10);                       // Only a human makes something of it
    CHECK(FarmStackCard(&farm, pile, CARD_HUMAN));
    Run(&farm, 4.9f);
    CHECK(farm.items[CARD_STRAW_HAT] == 5);
    Run(&farm, 0.2f);
    CHECK(farm.items[CARD_STRAW_HAT] == 6 && FarmInHand(&farm, CARD_STRAW_HAT) == 5 && farm.crops[CROP_WHEAT] == 40);
    CHECK(farm.stacks[pile].count == 1 && farm.stacks[pile].cards[0] == CARD_STRAW_HAT && farm.humans[0].on < 0);

    // The order doesn't matter. A pile that changes starts over.
    const int human = farm.humans[0].stack;
    pile = Pile(&farm, 200, 0, CARD_CORN, 5);
    for (int i = 0; i < 10; i++) FarmStackCard(&farm, pile, CARD_WHEAT);
    CHECK(StackRecipe(&farm.stacks[pile]) == CARD_SEED_VAULT && FarmRestackCards(&farm, human, 0, pile) == 1);
    Run(&farm, 5);
    FarmStackCard(&farm, pile, CARD_WHEAT);
    Run(&farm, 0.1f);
    CHECK(farm.humans[0].on < 0);                               // It isn't a recipe any more
    CHECK(FarmTakeCards(&farm, pile, farm.stacks[pile].count - 1) && FarmRestackCards(&farm, human, 0, pile) == 1);
    Run(&farm, 9.9f);
    CHECK(StackIsPile(&farm.stacks[pile]));
    Run(&farm, 0.2f);
    CHECK(farm.stacks[pile].cards[0] == CARD_SEED_VAULT && FarmCapacity(&farm, CARD_SEED_VAULT) == 50);

    // A house brings a human, up to the most that fit.
    farm.crops[CROP_WHEAT] = farm.crops[CROP_APPLE] = 200;
    for (int i = 1; i < MAX_HUMANS + 1; i++) {
        pile = Pile(&farm, 400, 300, CARD_WHEAT, 10);
        for (int j = 0; j < 5; j++) FarmStackCard(&farm, pile, CARD_APPLE);
        CHECK((FarmCheckRestack(&farm, human, 0, pile) == NULL) == (i < MAX_HUMANS));
        FarmRestackCards(&farm, human, 0, pile);
        Run(&farm, 10.1f);
        farm.stacks[pile].count = 0;
        CHECK(farm.humanCount == ((i < MAX_HUMANS) ? i + 1 : MAX_HUMANS));
    }

    // A recipe that needs nothing is never made by accident.
    SettingSet(SET_HAT_WHEAT, 0);
    Rich(&farm);
    CHECK(StackRecipe(&farm.stacks[FarmPlaceCard(&farm, 0, 0, CARD_WATER)]) == CARD_NONE);
    ResetSettings();
}

static void TestTools(void)
{
    Farm farm;
    Rich(&farm);
    int plots[6];
    for (int i = 0; i < 6; i++) plots[i] = AddSoil(&farm, i*80.0f, 200);
    const int human = FarmPlaceCard(&farm, 0, 0, CARD_HUMAN);

    // One tool, unless it is more of the same
    CHECK(FarmStackCard(&farm, human, CARD_HOE) && farm.items[CARD_HOE] == 4 && farm.humans[0].tools[TOOL_HOE] == 10);
    CHECK(!FarmStackCard(&farm, human, CARD_AXE) && FarmStackCard(&farm, human, CARD_HOE));
    CHECK(farm.humans[0].tools[TOOL_HOE] == 20 && !FarmStackCard(&farm, human, CARD_SUN));

    // A hoe doesn't plant more plots at once, and that doesn't wear it.
    FarmStackCard(&farm, plots[0], CARD_WHEAT_SEED);
    CHECK(FarmRestackCards(&farm, human, 0, plots[0]) == 1);
    Run(&farm, 1.1f);
    CHECK(farm.seeds[CROP_WHEAT] == 49 && farm.humans[0].tools[TOOL_HOE] == 20 && StackSeed(&farm.stacks[plots[1]]) == CARD_NONE);
    for (int i = 1; i < 5; i++) {
        FarmStackCard(&farm, plots[i], CARD_WHEAT_SEED);
        FarmRestackCards(&farm, human, 0, plots[i]);
        Run(&farm, 1.1f + 3);
    }

    // A straw hat makes room for both.
    CHECK(FarmStackCard(&farm, human, CARD_STRAW_HAT) && !FarmStackCard(&farm, human, CARD_STRAW_HAT));
    CHECK(farm.stacks[human].cards[0] == CARD_FARMER && farm.humans[0].tools[TOOL_HOE] == 20);

    // An axe gives extra wood from trees, and only they wear it.
    SettingSet(SET_APPLE_WOOD_CHANCE, 0);
    SettingSet(SET_CHERRY_WOOD_CHANCE, 0);
    SettingSet(SET_AXE_WOOD, 5);
    CHECK(FarmStackCard(&farm, human, CARD_AXE) && farm.humans[0].tools[TOOL_AXE] == 10);
    farm.humans[0].tools[TOOL_AXE] = 3;
    const Crop crops[5] = { CROP_CARROT, CROP_APPLE, CROP_CHERRY, CROP_WOOD, CROP_APPLE };
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 6; j++) farm.stacks[plots[j]].count = farm.stacks[plots[j]].applied = 1;
        MakeRipe(&farm, plots[i], crops[i]);
        const int wood = farm.crops[CROP_WOOD];
        farm.eventCount = 0;
        FarmRestackCards(&farm, human, 0, plots[i]);
        Run(&farm, 1.1f);
        const int more = farm.crops[CROP_WOOD] - wood;
        CHECK(crops[i] == CROP_WOOD ? more >= 7 && more <= 9 : more == ((i == 1 || i == 2) ? 5 : 0));
        CHECK(farm.humans[0].tools[TOOL_AXE] == ((i == 0) ? 3 : (i < 3) ? 3 - i : 0));
        CHECK(farm.eventCount == ((i == 3) ? 2 : 1));      // It wore out
    }
    CHECK(farm.toolPlotsUsed[TOOL_AXE] == 3);
    ResetSettings();
}

static void TestFarmer(void)
{
    Farm farm;
    Rich(&farm);
    int plots[3];
    for (int i = 0; i < 3; i++) plots[i] = AddSoil(&farm, i*120.0f, 300);
    const int farmer = FarmPlaceCard(&farm, 0, 100, CARD_HUMAN);
    CHECK(!FarmStackCard(&farm, farmer, CARD_SUN));
    FarmStackCard(&farm, farmer, CARD_STRAW_HAT);

    // He carries water and seeds, which still belong to you.
    farm.humans[0].held = true;
    for (int i = 0; i < 3; i++) CHECK(FarmStackCard(&farm, farmer, CARD_WATER) && FarmStackCard(&farm, farmer, CARD_CORN_SEED));
    CHECK(farm.items[CARD_WATER] == 50 && FarmInHand(&farm, CARD_WATER) == 47 && HumanCarries(&farm.humans[0]) == 6);
    farm.humans[0].held = false;

    // Then he plants and waters one plot after the other by himself, and hops in between.
    FarmUpdate(&farm, 0.01f);
    CHECK(farm.humans[0].on == plots[0] && farm.humans[0].hopLeft > 0);
    Run(&farm, 1.0f);
    CHECK(StackSeed(&farm.stacks[plots[0]]) == CARD_NONE);      // Still on his way
    Run(&farm, 2.5f);
    CHECK(StackIsGrowing(&farm.stacks[plots[0]]) && farm.humans[0].on == plots[1] && farm.humans[0].hopLeft > 0);
    Run(&farm, 7);
    for (int i = 0; i < 3; i++) CHECK(StackIsGrowing(&farm.stacks[plots[i]]));
    CHECK(HumanCarries(&farm.humans[0]) == 0 && farm.items[CARD_WATER] == 47 && farm.seeds[CROP_CORN] == 47);

    // When he is free, he harvests what is ripe.
    Run(&farm, 25);
    CHECK(farm.crops[CROP_CORN] == 53 && farm.humans[0].on < 0);

    // He leaves weeds alone, even with seeds to plant. You can still put him there.
    farm.humans[0].held = true;
    for (int i = 0; i < 3; i++) farm.stacks[plots[i]].fallow = 0;
    Run(&farm, 60.1f);
    CHECK(FarmStackCard(&farm, farmer, CARD_CORN_SEED));
    farm.humans[0].held = false;
    Run(&farm, 10);
    for (int i = 0; i < 3; i++) CHECK(StackHasWeeds(&farm.stacks[plots[i]]));
    CHECK(farm.humans[0].on < 0 && HumanCarries(&farm.humans[0]) == 1);
    CHECK(FarmRestackCards(&farm, farmer, 0, plots[0]) == 1);
    Run(&farm, 3.5f);
    CHECK(!StackHasWeeds(&farm.stacks[plots[0]]) && HumanCarries(&farm.humans[0]) == 0);

    // He picks up a pile, and brings back what he didn't use.
    farm.humans[0].held = true;
    const int pile = Pile(&farm, 400, 100, CARD_WATER, 3);
    FarmStackCard(&farm, pile, CARD_WHEAT);
    CHECK(FarmRestackCards(&farm, farmer, 0, pile) == 1 && HumanCarries(&farm.humans[0]) == 3 && farm.stacks[pile].count == 1);
    CHECK(farm.humans[0].on < 0 && FarmInHand(&farm, CARD_WATER) == 44);
    CHECK(FarmTakeCards(&farm, farmer, 0) && FarmInHand(&farm, CARD_WATER) == 47 && FarmInHand(&farm, CARD_FARMER) == 1);

    // Planting goes before harvesting, also if the ripe plot is nearer.
    Rich(&farm);
    const int near = AddSoil(&farm, 100, 100);
    FarmStackCard(&farm, near, CARD_CORN_SEED);
    FarmStackCard(&farm, near, CARD_WATER);
    FarmStackCard(&farm, near, CARD_HUMAN);
    Run(&farm, 15);
    CHECK(StackIsRipe(&farm.stacks[near]));
    const int far = AddSoil(&farm, 400, 400);
    const int planter = farm.humans[0].stack;
    farm.humans[0].held = true;
    FarmStackCard(&farm, planter, CARD_STRAW_HAT);
    FarmStackCard(&farm, planter, CARD_CORN_SEED);
    farm.humans[0].held = false;
    FarmUpdate(&farm, 0.01f);
    CHECK(farm.humans[0].on == far);
    Run(&farm, 10);
    CHECK(!StackIsRipe(&farm.stacks[near]) && farm.humans[0].on < 0);
}

// A farmer with a hoe plants all free soil, then clears weeds, and harvests last.
static void TestHoe(void)
{
    Farm farm;
    Rich(&farm);
    SettingSet(SET_DANDELION_CHANCE, 100);
    SettingSet(SET_WHEAT_GROW_TIME, 1000);
    const int farmer = FarmPlaceCard(&farm, 20, 20, CARD_HUMAN);
    const int ripe = AddSoil(&farm, 20, 200);
    const int weeds = AddSoil(&farm, 200, 200);
    const int dry = AddSoil(&farm, 400, 200);
    const int soil = AddSoil(&farm, 700, 200);
    MakeRipe(&farm, ripe, CROP_CARROT);
    farm.stacks[weeds].fallow = INFINITY;
    farm.stacks[dry].cards[1] = CARD_WHEAT_SEED;
    farm.stacks[dry].count = farm.stacks[dry].applied = 2;
    farm.humans[0].held = true;
    FarmStackCard(&farm, farmer, CARD_STRAW_HAT);
    CHECK(FarmStackCard(&farm, farmer, CARD_HOE) && farm.humans[0].tools[TOOL_HOE] == 10);
    for (int i = 0; i < 2; i++) FarmStackCard(&farm, farmer, CARD_WHEAT_SEED);
    for (int i = 0; i < 3; i++) FarmStackCard(&farm, farmer, CARD_WATER);
    farm.humans[0].held = false;

    const int order[4] = { soil, dry, weeds, ripe };
    int done = 0;
    for (int i = 0; i < 4000 && done < 4; i++) {
        FarmUpdate(&farm, 0.01f);
        if (farm.humans[0].on == order[done]) done++;
        else CHECK(farm.humans[0].on < 0 || (done > 0 && farm.humans[0].on == order[done - 1]));
    }
    CHECK(done == 4 && StackSeed(&farm.stacks[weeds]) == CARD_WHEAT_SEED && farm.crops[CROP_DANDELION] == 51);
    CHECK(farm.humans[0].tools[TOOL_HOE] == 9 && farm.toolPlotsUsed[TOOL_HOE] == 1);
    Run(&farm, 10);

    // Without a seed he leaves weeds alone. If you put him there, it doesn't wear the hoe.
    farm.stacks[weeds].count = farm.stacks[weeds].applied = 1;
    farm.stacks[weeds].fallow = farm.stacks[ripe].fallow = INFINITY;
    Run(&farm, 5);
    CHECK(StackHasWeeds(&farm.stacks[weeds]) && StackHasWeeds(&farm.stacks[ripe]) && farm.humans[0].on < 0);
    CHECK(FarmRestackCards(&farm, farmer, 0, weeds) == 1);
    Run(&farm, 4);
    CHECK(!StackHasWeeds(&farm.stacks[weeds]) && farm.humans[0].tools[TOOL_HOE] == 9);

    // The last weeds wear it out, and then he leaves weeds alone again.
    farm.humans[0].tools[TOOL_HOE] = 1;
    farm.stacks[weeds].fallow = INFINITY;
    for (int i = 0; i < 2; i++) CHECK(FarmStackCard(&farm, farmer, CARD_CORN_SEED));
    farm.eventCount = 0;
    Run(&farm, 15);
    CHECK(StackHasWeeds(&farm.stacks[weeds]) != StackHasWeeds(&farm.stacks[ripe]) && farm.humans[0].tools[TOOL_HOE] == 0);
    CHECK(farm.eventCount == 2 && farm.events[1].type == EVENT_WORN && farm.events[1].card == CARD_HOE);

    // He leaves weeds that a rabbit goes to.
    farm.humans[0].tools[TOOL_HOE] = 5;
    farm.stacks[weeds].count = farm.stacks[weeds].applied = 1;
    farm.stacks[weeds].fallow = INFINITY;
    farm.stacks[ripe].count = 0;
    CHECK(HumanCarries(&farm.humans[0]) == 1);
    farm.animals[farm.animalCount++] = (Animal){ .card = CARD_RABBIT, .stack = -1, .target = weeds, .pen = -1 };
    Run(&farm, 5);
    CHECK(StackHasWeeds(&farm.stacks[weeds]) && farm.humans[0].on < 0);
    ResetSettings();
}

static void TestWeeds(void)
{
    Farm farm;
    Rich(&farm);
    const int plot = AddSoil(&farm, 0, 0);
    const Stack *stack = &farm.stacks[plot];
    FarmStackCard(&farm, plot, CARD_SUN);
    Run(&farm, 60.1f);
    CHECK(StackHasWeeds(stack) && !FarmStackCard(&farm, plot, CARD_CORN_SEED) && !FarmTakeCards(&farm, plot, 0));

    // Any human clears them. The rest of the work comes after that.
    CHECK(FarmStackCard(&farm, plot, CARD_HUMAN));
    Run(&farm, 1.9f);
    CHECK(StackHasWeeds(stack));
    Run(&farm, 1.3f);
    CHECK(!StackHasWeeds(stack) && stack->applied == 2);

    const int before = farm.crops[CROP_DANDELION];
    int cleared = 0;
    for (int i = 0; i < 1000; i++) {
        farm.stacks[plot].fallow = INFINITY;
        CHECK(FarmRestackCards(&farm, farm.humans[0].stack, 0, plot) == 1);
        FarmUpdate(&farm, 2.01f);
        cleared += !StackHasWeeds(stack);
    }
    CHECK(cleared == 1000 && abs(farm.crops[CROP_DANDELION] - before - 500) < 60);
}

static void TestMarket(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.coins = 30;
    CHECK(!FarmBuy(&farm, CARD_CARROT_SEED) && !FarmBuy(&farm, CARD_HOE) && !FarmBuy(&farm, CARD_WATER) && farm.coins == 30);
    CHECK(FarmBuy(&farm, CARD_SOIL) && FarmInHand(&farm, CARD_SOIL) == 2 && farm.coins == 27);
    CHECK(FarmUpgrade(&farm) && farm.coins == 17 && farm.marketLevel == 1);
    CHECK(FarmBuy(&farm, CARD_APPLE_SEED) && farm.coins == 2 && farm.seeds[CROP_APPLE] == 1);
    CHECK(!FarmBuy(&farm, CARD_CARROT_SEED) && !FarmUpgrade(&farm));
    farm.coins = 35;
    CHECK(FarmUpgrade(&farm) && FarmBuy(&farm, CARD_HOE) && farm.coins == 0 && FarmInHand(&farm, CARD_HOE) == 1);
    farm.coins = 1000;
    CHECK(FarmBuy(&farm, CARD_ACORN) && FarmBuy(&farm, CARD_CHERRY_SEED) && farm.coins == 970 && !FarmBuy(&farm, CARD_COW));
    CHECK(FarmUpgrade(&farm) && !FarmUpgrade(&farm) && farm.coins == 910);
    CHECK(farm.trades.bought[CARD_HOE].coins == 10 && farm.trades.bought[CARD_SOIL].count == 1);

    // You can always go on: a wheat seed is free if there is nothing left.
    FarmReset(&farm, 1);
    farm.coins = 0;
    CHECK(FarmPrice(&farm, CARD_WHEAT_SEED) == 0 && FarmBuy(&farm, CARD_WHEAT_SEED) && !FarmBuy(&farm, CARD_WHEAT_SEED));
    CHECK(farm.coins == 0 && farm.seeds[CROP_WHEAT] == 1);
    const int plot = AddSoil(&farm, 0, 0);
    FarmStackCard(&farm, plot, CARD_WHEAT_SEED);
    CHECK(FarmPrice(&farm, CARD_WHEAT_SEED) == 1);
}

static void TestDiscard(void)
{
    Farm farm;
    Rich(&farm);
    farm.coins = 0;
    CHECK(FarmDiscard(&farm, CARD_SOIL, 1) == 0 && FarmDiscard(&farm, CARD_HUMAN, 1) == 0 && FarmDiscard(&farm, CARD_HOE, 1) == 0);
    CHECK(FarmDiscard(&farm, CARD_WHEAT, 1) == 2 && FarmDiscard(&farm, CARD_WHEAT, 99) == 98 && farm.crops[CROP_WHEAT] == 0);
    CHECK(FarmDiscard(&farm, CARD_APPLE, 2) == 6 && FarmDiscard(&farm, CARD_CARROT, 1) == 2 && FarmDiscard(&farm, CARD_CORN, -1) == 0);
    CHECK(FarmDiscard(&farm, CARD_CORN_SEED, 99) == 50 && farm.seeds[CROP_CORN] == 0);

    // A pile keeps what is worth nothing.
    farm.coins = 0;
    const int pile = FarmPlaceCard(&farm, 0, 0, CARD_CORN);
    FarmStackCard(&farm, pile, CARD_WATER);
    FarmStackCard(&farm, pile, CARD_WHEAT_SEED);
    CHECK(FarmDiscardCards(&farm, pile, 0) == 3 && farm.coins == 3 && farm.stacks[pile].count == 1);
    CHECK(farm.trades.sold[CARD_WATER].count == 0);
}

static void AddBuilding(Farm *farm, int index, float x, Card first, Card second)
{
    farm->stacks[index] = (Stack){ .x = x, .cards = { first, second }, .count = (second == CARD_NONE) ? 1 : 2 };
}

static void TestStorage(void)
{
    Farm farm;
    Rich(&farm);
    AddBuilding(&farm, 1, 0, CARD_WAREHOUSE, CARD_SEED_VAULT);
    AddBuilding(&farm, 2, 200, CARD_WAREHOUSE, CARD_NONE);
    CHECK(FarmCapacity(&farm, CARD_WAREHOUSE) == 100 && FarmCapacity(&farm, CARD_SEED_VAULT) == 50);
    CHECK(FarmCheckStack(&farm, 1, CARD_HUMAN) != NULL && !FarmStackCard(&farm, 2, CARD_WHEAT_SEED));
    CHECK(FarmStackCard(&farm, 1, CARD_CORN) && FarmStackCard(&farm, 1, CARD_CORN_SEED));
    CHECK(FarmStored(&farm, CARD_CORN) == 1 && FarmInHand(&farm, CARD_CORN) == 49 && farm.crops[CROP_CORN] == 50);
    CHECK(BuildingStored(&farm.stacks[1], 0) == 1 && BuildingStored(&farm.stacks[1], 1) == 1);

    // Stacking buildings and taking them apart keeps what is in them.
    CHECK(FarmRestackCards(&farm, 2, 0, 1) == 1 && farm.stacks[1].count == 3);
    CHECK(FarmStackCard(&farm, 1, CARD_DANDELION) && BuildingStored(&farm.stacks[1], 2) == 1);     // The highest one
    const int top = FarmMoveCards(&farm, 1, 2, 300, 300);
    CHECK(BuildingStored(&farm.stacks[top], 0) == 1 && farm.stacks[1].count == 2);

    CHECK(FarmStore(&farm, -1, 0, CARD_WHEAT, 99) == 50 && FarmStore(&farm, -1, 0, CARD_APPLE, 99) == 48);
    CHECK(FarmStore(&farm, -1, 0, CARD_CARROT, 1) == 0 && !FarmStackCard(&farm, top, CARD_CARROT));
    CHECK(FarmDiscard(&farm, CARD_WHEAT, 9) == 0);              // Take it out first
    CHECK(FarmTakeStored(&farm, -1, 0, CARD_WHEAT, 99) == 50 && FarmInHand(&farm, CARD_WHEAT) == 50);

    // Admin can make them smaller than what is in them.
    SettingSet(SET_WAREHOUSE_STORAGE, 1);
    CHECK(FarmStored(&farm, CARD_APPLE) == 48 && FarmStore(&farm, -1, 0, CARD_CARROT, 1) == 0);
    ResetSettings();
}

static void TestHarvests(void)
{
    Farm farm;
    Rich(&farm);
    int counts[5] = { 0 }, apples[7] = { 0 };
    const int plot = AddSoil(&farm, 0, 0);
    FarmPlaceCard(&farm, 300, 300, CARD_HUMAN);
    for (int i = 0; i < 6000; i++) {
        const Crop crop = (i%2 == 0) ? CROP_CORN : CROP_APPLE;
        MakeRipe(&farm, plot, crop);
        farm.eventCount = 0;
        FarmRestackCards(&farm, farm.humans[0].stack, 0, plot);
        FarmUpdate(&farm, 1.01f);
        const Harvest harvest = farm.events[0].harvest;
        CHECK(farm.eventCount == 1 && harvest.crop == crop && harvest.seeds >= 1 && harvest.seeds <= 3 && harvest.yield <= 5);
        if (crop == CROP_CORN) counts[harvest.seeds]++;
        else apples[harvest.yield]++;
    }
    // 52%, 33% and 15%, give or take 3 points
    CHECK(abs(counts[1] - 1560) < 90 && abs(counts[2] - 990) < 90 && abs(counts[3] - 450) < 90);
    for (int i = 2; i <= 5; i++) CHECK(abs(apples[i] - 750) < 100);
}

// Makes an animal from its recipe, with a human who then waits on the board.
static int MakeAnimal(Farm *farm, float x, float y, Card card)
{
    const int pile = Pile(farm, x, y, (card == CARD_MULE) ? CARD_DANDELION : CARD_CARROT, 10);
    CHECK(StackRecipe(&farm->stacks[pile]) == card);
    CHECK((farm->humans[0].stack < 0) ? FarmStackCard(farm, pile, CARD_HUMAN) : FarmRestackCards(farm, farm->humans[0].stack, 0, pile) == 1);
    Run(farm, 10.1f);
    CHECK(StackIsAnimal(&farm->stacks[pile]) && !StackIsPile(&farm->stacks[pile]) && farm->humans[0].on < 0);
    return pile;
}

static void TestHunger(void)
{
    Farm farm;
    Rich(&farm);
    const int rabbit = MakeAnimal(&farm, 0, 0, CARD_RABBIT);
    const int mule = MakeAnimal(&farm, 200, 0, CARD_MULE);
    CHECK(farm.animalCount == 2 && farm.crops[CROP_CARROT] == 40 && farm.crops[CROP_DANDELION] == 40);

    // Mules eat when they are half hungry. After 3 minutes all animals need it.
    CHECK(!FarmStackCard(&farm, rabbit, CARD_WHEAT));
    CHECK(FarmStackCard(&farm, mule, CARD_CARROT) && AnimalCarries(&farm.animals[1]) == 1 && farm.crops[CROP_CARROT] == 40);
    farm.animals[0].sinceMeal = farm.animals[1].sinceMeal = 0;
    Run(&farm, 179);
    CHECK(!AnimalIsHungry(&farm.animals[0]));
    Run(&farm, 2);
    CHECK(AnimalIsHungry(&farm.animals[0]) && AnimalIsHungry(&farm.animals[1]));
    CHECK(FarmStackCard(&farm, mule, CARD_WHEAT) && AnimalIsHungry(&farm.animals[1]));     // It still takes cards
    CHECK(FarmStackCard(&farm, mule, CARD_CARROT) && FarmStackCard(&farm, rabbit, CARD_CARROT));
    Run(&farm, 0.1f);
    CHECK(farm.crops[CROP_CARROT] == 38 && !AnimalIsHungry(&farm.animals[0]) && !AnimalIsHungry(&farm.animals[1]));
    CHECK(AnimalCarries(&farm.animals[1]) == 2);

    // A human can bring the carrot.
    farm.animals[0].sinceMeal = 1000;
    const int human = farm.humans[0].stack;
    CHECK(FarmCheckRestack(&farm, human, 0, rabbit) != NULL);
    CHECK(FarmStackCard(&farm, human, CARD_CARROT) && FarmRestackCards(&farm, human, 0, rabbit) == 1);
    farm.animals[0].digesting = 0;
    Run(&farm, 0.1f);
    CHECK(!AnimalIsHungry(&farm.animals[0]) && farm.crops[CROP_CARROT] == 37 && HumanCarries(&farm.humans[0]) == 0);
    CHECK(farm.humans[0].on < 0);

    // In the hand they keep their hunger, and the load is yours again.
    const int inHand = FarmInHand(&farm, CARD_WHEAT);
    farm.animals[1].sinceMeal = 1000;
    CHECK(FarmTakeCards(&farm, mule, 0) && FarmInHand(&farm, CARD_MULE) == 1 && FarmInHand(&farm, CARD_WHEAT) == inHand + 1);
    CHECK(FarmPlaceCard(&farm, 200, 200, CARD_MULE) >= 0 && AnimalIsHungry(&farm.animals[1]) && FarmInHand(&farm, CARD_MULE) == 0);

    // There is a limit.
    while (farm.animalCount < MAX_ANIMALS) farm.animals[farm.animalCount++] = (Animal){ .card = CARD_RABBIT, .stack = -1, .target = -1, .pen = -1 };
    const int pile = Pile(&farm, 400, 300, CARD_CARROT, 10);
    CHECK(FarmCheckRestack(&farm, human, 0, pile) != NULL);
}

static void TestFertilizer(void)
{
    Farm farm;
    Rich(&farm);
    farm.items[CARD_FERTILIZER] = 0;
    const int rabbit = MakeAnimal(&farm, 400, 0, CARD_RABBIT);
    const Animal *animal = &farm.animals[0];

    // It eats the first carrot and keeps 5 more. Every 30 seconds one becomes fertilizer.
    CHECK(FarmStackCard(&farm, rabbit, CARD_CARROT));
    Run(&farm, 0.1f);
    CHECK(AnimalCarries(animal) == 0 && farm.crops[CROP_CARROT] == 39 && AnimalProgress(animal) > 0);
    for (int i = 0; i < 5; i++) CHECK(FarmStackCard(&farm, rabbit, CARD_CARROT));
    CHECK(!FarmStackCard(&farm, rabbit, CARD_CARROT) && farm.crops[CROP_CARROT] == 39 && FarmInHand(&farm, CARD_CARROT) == 34);
    Run(&farm, 29.5f);
    CHECK(farm.items[CARD_FERTILIZER] == 0);
    Run(&farm, 1);
    CHECK(FarmInHand(&farm, CARD_FERTILIZER) == 1 && AnimalCarries(animal) == 4 && farm.crops[CROP_CARROT] == 38);

    // In the hand it stops. The carrots it didn't eat are yours again, and the one it ate isn't lost.
    CHECK(FarmTakeCards(&farm, rabbit, 0) && FarmInHand(&farm, CARD_CARROT) == 38);
    Run(&farm, 60);
    CHECK(farm.items[CARD_FERTILIZER] == 1);
    CHECK(FarmPlaceCard(&farm, 400, 0, CARD_RABBIT) >= 0);
    Run(&farm, 31);
    CHECK(farm.items[CARD_FERTILIZER] == 2 && animal->digesting == 0);

    // A human brings as many carrots as it takes.
    const int human = farm.humans[0].stack;
    for (int i = 0; i < 7; i++) CHECK(FarmStackCard(&farm, human, CARD_CARROT));
    CHECK(FarmRestackCards(&farm, human, 0, animal->stack) == 1 && HumanCarries(&farm.humans[0]) == 2 && AnimalCarries(animal) == 5);
    Run(&farm, 5);
    CHECK(farm.humans[0].on < 0);
    farm.animalCount = 0;       // The rabbit has done its job
    farm.stacks[animal->stack].count = 0;

    // Fertilizer goes on a plot once, also as the fifth card. A human applies it, and it disappears into the soil.
    const int plot = AddSoil(&farm, 20, 200);
    Stack *stack = &farm.stacks[plot];
    CHECK(FarmStackCard(&farm, plot, CARD_SUN) && FarmStackCard(&farm, plot, CARD_CORN_SEED) && FarmStackCard(&farm, plot, CARD_WATER));
    CHECK(FarmStackCard(&farm, plot, CARD_FERTILIZER) && !FarmStackCard(&farm, plot, CARD_FERTILIZER));
    CHECK(stack->count == 5 && farm.items[CARD_FERTILIZER] == 1 && farm.cardsUsed[CARD_FERTILIZER] == 1);
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 4.1f);
    CHECK(stack->fertilized && stack->count == 4 && stack->applied == 4 && !FarmStackCard(&farm, plot, CARD_FERTILIZER));

    // The harvest has 2 more crops, only once.
    int corn = farm.crops[CROP_CORN];
    stack->growth = 1;
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 1.1f);
    CHECK(farm.crops[CROP_CORN] == corn + 3 && !stack->fertilized && StackHas(stack, CARD_SUN));
    MakeRipe(&farm, plot, CROP_CORN);
    corn = farm.crops[CROP_CORN];
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 1.1f);
    CHECK(farm.crops[CROP_CORN] == corn + 1);

    // On a ripe plot it is applied before the harvest.
    MakeRipe(&farm, plot, CROP_CORN);
    stack->cards[stack->count++] = CARD_FERTILIZER;
    corn = farm.crops[CROP_CORN];
    CHECK(FarmRestackCards(&farm, human, 0, plot) == 1);
    Run(&farm, 2.2f);
    CHECK(farm.crops[CROP_CORN] == corn + 3);

    // A farmer uses the fertilizer you give, after planting and watering.
    Rich(&farm);
    const int first = AddSoil(&farm, 100, 200);
    const int second = AddSoil(&farm, 174, 200);
    const int farmer = FarmPlaceCard(&farm, 400, 200, CARD_HUMAN);
    CHECK(FarmStackCard(&farm, farmer, CARD_STRAW_HAT));
    for (int i = 0; i < 2; i++)
        CHECK(FarmStackCard(&farm, farmer, CARD_APPLE_SEED) && FarmStackCard(&farm, farmer, CARD_WATER) && FarmStackCard(&farm, farmer, CARD_FERTILIZER));
    Run(&farm, 15);
    CHECK(farm.stacks[first].fertilized && farm.stacks[second].fertilized && HumanCarries(&farm.humans[0]) == 0);
    CHECK(StackIsGrowing(&farm.stacks[first]) && StackIsGrowing(&farm.stacks[second]) && farm.items[CARD_FERTILIZER] == 48);
}

static void TestRabbitWeeds(void)
{
    Farm farm;
    Rich(&farm);
    SettingSet(SET_DANDELION_CHANCE, 100);
    SettingSet(SET_RABBIT_REST, 0);
    SettingSet(SET_RABBIT_FERTILIZER, 0);
    const int rabbit = MakeAnimal(&farm, 400, 200, CARD_RABBIT);
    Animal *animal = &farm.animals[0];
    const Stack *card = &farm.stacks[rabbit];
    const float homeX = card->x, homeY = card->y;
    const int first = AddSoil(&farm, 20, 200);
    const int second = AddSoil(&farm, 94, 200);
    Run(&farm, 5);
    CHECK(card->x == homeX && !animal->away);       // Nothing to eat yet

    // It eats all weeds by itself, also when it is hungry, and goes back. The dandelions are yours.
    farm.stacks[first].fallow = farm.stacks[second].fallow = INFINITY;
    animal->sinceMeal = 1000;
    const int dandelions = farm.crops[CROP_DANDELION];
    farm.eventCount = 0;
    Run(&farm, 0.1f);
    CHECK(animal->away && animal->target == second && StackHasWeeds(&farm.stacks[second]));
    Run(&farm, 10);
    CHECK(!StackHasWeeds(&farm.stacks[first]) && !StackHasWeeds(&farm.stacks[second]) && farm.stacks[first].count == 1);
    CHECK(farm.crops[CROP_DANDELION] == dandelions + 2 && farm.events[0].card == CARD_RABBIT);
    CHECK(!animal->away && animal->target < 0 && card->x == homeX && card->y == homeY && !AnimalIsHungry(animal));

    // It keeps making fertilizer on the way.
    CHECK(FarmStackCard(&farm, rabbit, CARD_CARROT));
    Run(&farm, 27);
    farm.stacks[first].fallow = INFINITY;
    Run(&farm, 4);
    CHECK(animal->away && farm.items[CARD_FERTILIZER] == 51);
    Run(&farm, 6);

    // Two rabbits don't go to the same weeds, and none goes where a human is.
    farm.animals[farm.animalCount++] = (Animal){ .card = CARD_RABBIT, .stack = -1, .target = -1, .pen = -1 };
    CHECK(FarmPlaceCard(&farm, 400, 400, CARD_RABBIT) >= 0);
    farm.stacks[first].fallow = farm.stacks[second].fallow = INFINITY;
    Run(&farm, 0.1f);
    CHECK(animal->target >= 0 && farm.animals[1].target >= 0 && animal->target != farm.animals[1].target);
    Run(&farm, 10);
    farm.stacks[first].fallow = INFINITY;
    CHECK(FarmRestackCards(&farm, farm.humans[0].stack, 0, first) == 1);
    Run(&farm, 1);
    CHECK(!animal->away && !farm.animals[1].away);
    Run(&farm, 5);

    // If you put it somewhere else or move the plot, it looks again.
    CHECK(FarmTakeCards(&farm, farm.animals[1].stack, 0));
    farm.stacks[second].fallow = INFINITY;
    Run(&farm, 0.5f);
    CHECK(animal->away && FarmMoveCards(&farm, rabbit, 0, 300, 450) == rabbit && !animal->away && animal->target < 0);
    Run(&farm, 0.1f);
    CHECK(animal->away && FarmMoveCards(&farm, second, 0, 200, 30) == second);
    Run(&farm, 15);
    CHECK(!StackHasWeeds(&farm.stacks[second]) && !animal->away && card->x == 300 && card->y == 450);
    ResetSettings();

    // It rests for a minute after each plot.
    farm.stacks[first].fallow = farm.stacks[second].fallow = INFINITY;
    Run(&farm, 15);
    CHECK(StackHasWeeds(&farm.stacks[first]) != StackHasWeeds(&farm.stacks[second]) && !animal->away);
    Run(&farm, 40);
    CHECK(StackHasWeeds(&farm.stacks[first]) != StackHasWeeds(&farm.stacks[second]) && !animal->away);
    Run(&farm, 20);
    CHECK(animal->resting > 0 && StackHasWeeds(&farm.stacks[first]) + StackHasWeeds(&farm.stacks[second]) <= 1);
}

// Sometimes it drops a fertilizer on the board after eating weeds, but not after a carrot.
static void TestRabbitFertilizer(void)
{
    Farm farm;
    Rich(&farm);
    SettingSet(SET_RABBIT_REST, 0);
    const int rabbit = MakeAnimal(&farm, 400, 200, CARD_RABBIT);
    const int plot = AddSoil(&farm, 200, 200);
    int dropped = 0;
    for (int i = 0; i < 1000; i++) {
        farm.stacks[plot].fallow = INFINITY;
        for (int j = 0; j < 200 && (StackHasWeeds(&farm.stacks[plot]) || farm.animals[0].away); j++) FarmUpdate(&farm, 0.05f);
        CHECK(!StackHasWeeds(&farm.stacks[plot]));
        const int found = FarmOnBoard(&farm, CARD_FERTILIZER);
        CHECK(found <= 1 && farm.items[CARD_FERTILIZER] == 50 + dropped + found && FarmInHand(&farm, CARD_FERTILIZER) == 50 + dropped);
        dropped += found;
        for (int j = 0; found > 0 && j < MAX_STACKS; j++)
            if (farm.stacks[j].count > 0 && farm.stacks[j].cards[0] == CARD_FERTILIZER) FarmTakeCards(&farm, j, 0);
        farm.eventCount = 0;
    }
    CHECK(dropped > 150 && dropped < 250);
    FarmStackCard(&farm, rabbit, CARD_CARROT);
    Run(&farm, 32);
    CHECK(FarmOnBoard(&farm, CARD_FERTILIZER) == 0 && farm.items[CARD_FERTILIZER] == 51 + dropped);
    ResetSettings();
}

static void TestMule(void)
{
    Farm farm;
    Rich(&farm);
    const int near = AddSoil(&farm, 100, 200);
    const int mule = MakeAnimal(&farm, 200, 200, CARD_MULE);
    const int human = farm.humans[0].stack;
    Animal *animal = &farm.animals[0];

    // The harvest jumps onto a mule near the field. It still belongs to you.
    MakeRipe(&farm, near, CROP_WHEAT);
    farm.eventCount = 0;
    FarmRestackCards(&farm, human, 0, near);
    Run(&farm, 1.1f);
    CHECK(animal->carried[CARD_WHEAT] == 1 && animal->carried[CARD_WHEAT_SEED] >= 1 && farm.crops[CROP_WHEAT] == 51);
    CHECK(FarmInHand(&farm, CARD_WHEAT) == 50 && FarmInHand(&farm, CARD_WHEAT_SEED) == 50);
    CHECK(farm.eventCount == 3 && farm.events[1].type == EVENT_LOADED && farm.events[1].card == CARD_WHEAT);

    // Also when it is hungry, but not when it is far away
    animal->sinceMeal = 1000;
    MakeRipe(&farm, near, CROP_WHEAT);
    FarmRestackCards(&farm, human, 0, near);
    Run(&farm, 1.1f);
    CHECK(animal->carried[CARD_WHEAT] == 2 && farm.crops[CROP_WHEAT] == 52);
    animal->sinceMeal = 0;
    CHECK(FarmMoveCards(&farm, mule, 0, 500, 480) == mule);
    MakeRipe(&farm, near, CROP_WHEAT);
    FarmRestackCards(&farm, human, 0, near);
    Run(&farm, 1.1f);
    CHECK(animal->carried[CARD_WHEAT] == 2 && FarmInHand(&farm, CARD_WHEAT) == 51);

    // It needs somewhere to go. Then a human takes it there and back, to every building it needs.
    CHECK(FarmCheckRestack(&farm, human, 0, mule) != NULL);
    AddBuilding(&farm, 40, 0, CARD_WAREHOUSE, CARD_NONE);
    AddBuilding(&farm, 41, 400, CARD_SEED_VAULT, CARD_NONE);
    CHECK(FarmStackCard(&farm, human, CARD_APPLE) && FarmRestackCards(&farm, human, 0, mule) == 1);
    CHECK(animal->carried[CARD_APPLE] == 1 && HumanCarries(&farm.humans[0]) == 0);
    Run(&farm, 0.5f);
    CHECK(animal->away && farm.humans[0].on == mule);
    Run(&farm, 15);
    CHECK(AnimalCarries(animal) == 0 && FarmStored(&farm, CARD_WHEAT) == 2 && FarmStored(&farm, CARD_APPLE) == 1 && FarmStored(&farm, CARD_WHEAT_SEED) >= 1);
    CHECK(!animal->away && farm.stacks[mule].x == 500 && farm.stacks[mule].y == 480 && farm.humans[0].on < 0);
    CHECK(FarmInHand(&farm, CARD_WHEAT) == 51 && FarmCheckRestack(&farm, human, 0, mule) != NULL);

    // It holds 20 cards. When it is full, a free human goes there without help.
    for (int i = 0; i < 19; i++) CHECK(FarmStackCard(&farm, mule, CARD_CORN));
    Run(&farm, 5);
    CHECK(farm.humans[0].on < 0 && AnimalCarries(animal) == 19);
    CHECK(FarmStackCard(&farm, mule, CARD_CORN) && !FarmStackCard(&farm, mule, CARD_CORN));
    Run(&farm, 0.1f);
    CHECK(farm.humans[0].on == mule);
    Run(&farm, 15);
    CHECK(FarmStored(&farm, CARD_CORN) == 20 && AnimalCarries(animal) == 0 && farm.humans[0].on < 0);

    // Nobody goes if it is hungry, or if nothing fits.
    for (int i = 0; i < 20; i++) FarmStackCard(&farm, mule, CARD_CORN);
    animal->sinceMeal = 1000;
    Run(&farm, 5);
    CHECK(farm.humans[0].on < 0 && AnimalCarries(animal) == 20);
    animal->sinceMeal = 0;
    farm.stacks[40].buildings[0].stored[CROP_CARROT] = 50;
    Run(&farm, 5);
    CHECK(farm.humans[0].on < 0 && AnimalCarries(animal) == 20);
    farm.stacks[40].buildings[0].stored[CROP_CARROT] = 0;

    // The trip goes on if you move the warehouse, and ends at home if you take the human away.
    Run(&farm, 0.1f);
    while (!animal->away) FarmUpdate(&farm, 0.02f);
    CHECK(FarmMoveCards(&farm, 40, 0, 0, 480) == 40);
    Run(&farm, 15);
    CHECK(FarmStored(&farm, CARD_CORN) == 40 && !animal->away && farm.stacks[mule].x == 500);
    for (int i = 0; i < 20; i++) FarmStackCard(&farm, mule, CARD_CORN_SEED);
    Run(&farm, 0.1f);
    while (!animal->away) FarmUpdate(&farm, 0.02f);
    farm.stacks[41].count = 0;
    CHECK(FarmTakeCards(&farm, human, 0));
    Run(&farm, 15);
    CHECK(!animal->away && animal->hopLeft <= 0 && farm.stacks[mule].x == 500 && AnimalCarries(animal) == 20);

    // Only what fits jumps on.
    farm.stacks[40].count = 0;
    CHECK(FarmTakeCards(&farm, mule, 0));
    const int again = FarmPlaceCard(&farm, 200, 200, CARD_MULE);
    for (int i = 0; i < 19; i++) FarmStackCard(&farm, again, CARD_CORN);
    MakeRipe(&farm, near, CROP_CARROT);
    FarmStackCard(&farm, near, CARD_HUMAN);
    Run(&farm, 1.1f);
    CHECK(MuleIsFull(animal) && animal->carried[CARD_CARROT] == 1 && farm.crops[CROP_CARROT] == 52);
}

// Every human carries up to 20 cards.
static void TestCarrying(void)
{
    Farm farm;
    Rich(&farm);
    AddBuilding(&farm, 1, 0, CARD_WAREHOUSE, CARD_NONE);
    const int human = FarmPlaceCard(&farm, 200, 200, CARD_HUMAN);
    CHECK(FarmStackCard(&farm, human, CARD_HOE));
    for (int i = 0; i < 20; i++) CHECK(FarmStackCard(&farm, human, (i%2 == 0) ? CARD_WHEAT : CARD_WATER));
    CHECK(!FarmStackCard(&farm, human, CARD_WHEAT) && FarmInHand(&farm, CARD_WHEAT) == 40);
    CHECK(FarmRestackCards(&farm, human, 0, 1) == 1 && FarmStored(&farm, CARD_WHEAT) == 10 && HumanCarries(&farm.humans[0]) == 10);
    CHECK(farm.humans[0].on < 0 && FarmCheckRestack(&farm, human, 0, 1) != NULL);
}

// Oaks give the most wood, and a fruit tree sometimes a bit.
static void TestTrees(void)
{
    Farm farm;
    Rich(&farm);
    const int plot = AddSoil(&farm, 12, 12);
    FarmPlaceCard(&farm, 300, 300, CARD_HUMAN);
    int wood[CROP_COUNT] = { 0 };
    for (int i = 0; i < 3000; i++) {
        const Crop crop = (Crop)(CROP_CARROT + i%4);        // Carrot, apple, cherry and oak
        const int before = farm.crops[CROP_WOOD];
        MakeRipe(&farm, plot, crop);
        farm.eventCount = 0;
        FarmRestackCards(&farm, farm.humans[0].stack, 0, plot);
        FarmUpdate(&farm, 1.01f);
        const int found = farm.crops[CROP_WOOD] - before;
        CHECK(farm.events[0].harvest.crop == crop);
        CHECK((crop == CROP_WOOD) ? found >= 2 && found <= 4 : farm.events[0].harvest.wood == found);
        wood[crop] += found;
    }
    CHECK(wood[CROP_CARROT] == 0 && abs(wood[CROP_APPLE] - 247) < 45 && abs(wood[CROP_CHERRY] - 247) < 45 && abs(wood[CROP_WOOD] - 2250) < 90);
    CHECK(CropCard(CROP_WOOD) == CARD_WOOD && CardCrop(CARD_ACORN) == CROP_WOOD && CropCard(CROP_FLOUR) == CARD_FLOUR);
    CHECK(CropSetting(CROP_WOOD, SET_WHEAT_YIELD) == SET_OAK_YIELD && SET_WHEAT_SEED_PRICE + CROP_WOOD == SET_ACORN_PRICE);
}

// Flax gives fiber, a chef's hat makes a cook, and only a cook bakes flour into bread.
static void TestBakery(void)
{
    Farm farm;
    Rich(&farm);
    CHECK(CropCard(CROP_FIBER) == CARD_FIBER && CardCrop(CARD_FLAX_SEED) == CROP_FIBER && CropCard(CROP_BREAD) == CARD_BREAD);
    CHECK(CropSetting(CROP_FIBER, SET_WHEAT_YIELD) == SET_FLAX_YIELD && SET_WHEAT_SEED_PRICE + CROP_FIBER == SET_FLAX_SEED_PRICE);
    CHECK(MarketLevel(CARD_FLAX_SEED) == 2 && MarketLevel(CARD_FIBER) < 0 && CardCoins(CARD_BREAD) == 20 && CardCoins(CARD_FIBER) == 3);

    const int plot = AddSoil(&farm, 600, 400);
    CHECK(FarmStackCard(&farm, plot, CARD_FLAX_SEED) && FarmStackCard(&farm, plot, CARD_WATER) && FarmStackCard(&farm, plot, CARD_HUMAN));
    Run(&farm, 23);
    CHECK(StackIsRipe(&farm.stacks[plot]));
    const int human = farm.humans[0].stack;
    farm.humans[0].tools[TOOL_AXE] = 5;
    FarmRestackCards(&farm, human, 0, plot);
    Run(&farm, 1.1f);
    CHECK(farm.crops[CROP_FIBER] >= 51 && farm.crops[CROP_FIBER] <= 52 && farm.seeds[CROP_FIBER] >= 50 && farm.humans[0].tools[TOOL_AXE] == 5);
    farm.crops[CROP_FIBER] = 50;

    const int bakery = Pile(&farm, 0, 0, CARD_WOOD, 10);
    for (int i = 0; i < 5; i++) FarmStackCard(&farm, bakery, CARD_CORN);
    CHECK(StackRecipe(&farm.stacks[bakery]) == CARD_BAKERY && FarmRestackCards(&farm, human, 0, bakery) == 1);
    Run(&farm, 10.1f);
    CHECK(farm.stacks[bakery].cards[0] == CARD_BAKERY && farm.crops[CROP_WOOD] == 40 && farm.crops[CROP_CORN] == 45);

    // A human can bring flour, but doesn't bake.
    CHECK(FarmStackCard(&farm, bakery, CARD_FLOUR) && FarmStackCard(&farm, bakery, CARD_FLOUR) && !FarmStackCard(&farm, bakery, CARD_WHEAT));
    CHECK(FarmCheckRestack(&farm, human, 0, bakery) != NULL && FarmStackCard(&farm, human, CARD_FLOUR));
    CHECK(FarmRestackCards(&farm, human, 0, bakery) == 1 && HumanCarries(&farm.humans[0]) == 0);
    Run(&farm, 10);
    CHECK(farm.stacks[bakery].buildings[0].stored[CROP_FLOUR] == 3 && farm.crops[CROP_BREAD] == 50 && farm.humans[0].on < 0);

    const int hat = Pile(&farm, 300, 0, CARD_FIBER, 5);
    for (int i = 0; i < 3; i++) FarmStackCard(&farm, hat, CARD_FLOUR);
    CHECK(StackRecipe(&farm.stacks[hat]) == CARD_CHEF_HAT && FarmRestackCards(&farm, human, 0, hat) == 1);
    Run(&farm, 5.1f);
    CHECK(farm.stacks[hat].cards[0] == CARD_CHEF_HAT && farm.items[CARD_CHEF_HAT] == 1 && farm.crops[CROP_FIBER] == 45 && farm.crops[CROP_FLOUR] == 47);

    // The cook goes to the bakery without help, and leaves when there isn't enough flour.
    farm.eventCount = 0;
    CHECK(FarmRestackCards(&farm, hat, 0, human) == 1 && farm.humans[0].job == CARD_COOK && farm.stacks[human].cards[0] == CARD_COOK);
    CHECK(!FarmStackCard(&farm, human, CARD_STRAW_HAT) && HumanToolSlots(&farm.humans[0]) == 1);
    Run(&farm, 15);
    CHECK(farm.crops[CROP_BREAD] == 51 && farm.crops[CROP_FLOUR] == 45 && farm.stacks[bakery].buildings[0].stored[CROP_FLOUR] == 1);
    CHECK(farm.humans[0].on < 0 && farm.eventCount == 1 && farm.events[0].type == EVENT_GOODS && farm.events[0].harvest.crop == CROP_BREAD);
    FarmStackCard(&farm, bakery, CARD_FLOUR);
    Run(&farm, 8);
    CHECK(farm.crops[CROP_BREAD] == 52 && farm.crops[CROP_FLOUR] == 43);

    // In the hand it is a cook too.
    CHECK(FarmTakeCards(&farm, human, 0) && FarmInHand(&farm, CARD_COOK) == 1 && FarmInHand(&farm, CARD_HUMAN) == 0 && FarmPlaceCard(&farm, 400, 200, CARD_COOK) >= 0);
}

static void Wear(Farm *farm, Card job)
{
    farm->humans[0].job = job;
    farm->stacks[farm->humans[0].stack].cards[0] = job;
}

static void Craft2(Farm *farm, Card makes, Card first, int many, Card second, int more)
{
    const int pile = Pile(farm, 600, 400, first, many);
    for (int i = 0; i < more; i++) CHECK(FarmStackCard(farm, pile, second));
    CHECK(StackRecipe(&farm->stacks[pile]) == makes);
    CHECK(FarmRestackCards(farm, farm->humans[0].stack, 0, pile) == 1);
    Run(farm, 10.2f);
    CHECK(farm->stacks[pile].cards[0] == makes && farm->stacks[pile].count == 1);
    farm->stacks[pile].count = 0;
}

// Fiber becomes cloth, and the crafts turn wood into boards, dig up stone and iron, and make iron tools.
static void TestCrafts(void)
{
    Farm farm;
    Rich(&farm);
    const int human = FarmPlaceCard(&farm, 500, 200, CARD_HUMAN);
    CHECK(CropCard(CROP_IRON) == CARD_IRON && CardCrop(CARD_BOARD) == CROP_BOARD && CardCoins(CARD_CLOTH) == 18);

    // 5 fiber make 1 cloth, and 15 make 3 at once.
    int cloth = Pile(&farm, 0, 0, CARD_FIBER, 4);
    CHECK(StackRecipe(&farm.stacks[cloth]) == CARD_NONE);
    for (int i = 0; i < 11; i++) FarmStackCard(&farm, cloth, CARD_FIBER);
    CHECK(StackRecipe(&farm.stacks[cloth]) == CARD_CLOTH && FarmRestackCards(&farm, human, 0, cloth) == 1);
    Run(&farm, 14);
    CHECK(farm.stacks[cloth].cards[0] == CARD_FIBER);
    Run(&farm, 1.2f);
    CHECK(farm.stacks[cloth].cards[2] == CARD_CLOTH && farm.stacks[cloth].count == 3 && farm.crops[CROP_CLOTH] == 53 && farm.crops[CROP_FIBER] == 35);
    CHECK(FarmTakeCards(&farm, cloth, 0) && FarmInHand(&farm, CARD_CLOTH) == 53);

    Craft2(&farm, CARD_CARPENTER_HAT, CARD_CLOTH, 2, CARD_WOOD, 5);
    Craft2(&farm, CARD_MINER_HAT, CARD_CLOTH, 2, CARD_STONE, 5);
    Craft2(&farm, CARD_HAMMER, CARD_WOOD, 5, CARD_STONE, 5);
    Craft2(&farm, CARD_PICKAXE, CARD_WOOD, 5, CARD_STONE, 10);
    Craft2(&farm, CARD_MASON_HAT, CARD_CLOTH, 2, CARD_BOARD, 5);
    Craft2(&farm, CARD_BRICKYARD, CARD_BOARD, 5, CARD_STONE, 5);
    Craft2(&farm, CARD_SMITH_HAT, CARD_CLOTH, 2, CARD_IRON, 5);
    Craft2(&farm, CARD_QUARRY, CARD_BOARD, 5, CARD_WOOD, 5);
    Craft2(&farm, CARD_SMITHY, CARD_BOARD, 5, CARD_STONE, 10);
    Craft2(&farm, CARD_SAWMILL, CARD_WOOD, 15, CARD_NONE, 0);
    CHECK(farm.items[CARD_CARPENTER_HAT] == 1 && farm.items[CARD_MINER_HAT] == 1 && farm.items[CARD_SMITH_HAT] == 1);
    Rich(&farm);
    farm.allFree = true;
    FarmPlaceCard(&farm, 500, 200, CARD_HUMAN);

    // Only a carpenter saws, and goes there without help.
    const int sawmill = FarmGetFree(&farm, CARD_SAWMILL, 0, 0);
    for (int i = 0; i < 4; i++) CHECK(FarmStackCard(&farm, sawmill, CARD_WOOD));
    Run(&farm, 3);
    CHECK(farm.humans[0].on < 0 && FarmCheckRestack(&farm, farm.humans[0].stack, 0, sawmill) != NULL);
    farm.items[CARD_CARPENTER_HAT] = 1;
    CHECK(FarmStackCard(&farm, farm.humans[0].stack, CARD_CARPENTER_HAT) && farm.humans[0].job == CARD_CARPENTER);
    CHECK(farm.stacks[farm.humans[0].stack].cards[0] == CARD_CARPENTER && !FarmStackCard(&farm, farm.humans[0].stack, CARD_STRAW_HAT));
    Run(&farm, 16);
    CHECK(farm.crops[CROP_BOARD] == 52 && farm.crops[CROP_WOOD] == 46 && farm.humans[0].on < 0);

    // Everyone digs up stone, 10 at a time. A miner is faster.
    Wear(&farm, CARD_HUMAN);
    const int quarry = FarmGetFree(&farm, CARD_QUARRY, 300, 0);
    CHECK(!FarmStackCard(&farm, quarry, CARD_STONE) && FarmRestackCards(&farm, farm.humans[0].stack, 0, quarry) == 1);
    Run(&farm, 79);
    CHECK(farm.humans[0].on == quarry);
    Run(&farm, 2);
    CHECK(farm.crops[CROP_STONE] == 60 && farm.crops[CROP_IRON] == 50 && farm.humans[0].on < 0);
    Wear(&farm, CARD_MINER);
    for (int i = 0; i < 20; i++) {
        Run(&farm, 2);
        CHECK(farm.humans[0].on < 0 && FarmRestackCards(&farm, farm.humans[0].stack, 0, quarry) == 1);
        Run(&farm, 40.5f);
    }
    CHECK(farm.crops[CROP_STONE] == 260 && farm.crops[CROP_IRON] == 50 && farm.crops[CROP_COAL] == 50);

    // With a pickaxe a miner digs up coal and iron instead, and with a hammer stone and rarely a jewel. Both wear out.
    Human *miner = &farm.humans[0];
    miner->tools[TOOL_PICKAXE] = 1000;
    for (int i = 0; i < 20; i++) {
        Run(&farm, 2);
        CHECK(FarmRestackCards(&farm, miner->stack, 0, quarry) == 1);
        Run(&farm, 40.5f);
    }
    CHECK(farm.crops[CROP_STONE] == 260 && miner->tools[TOOL_PICKAXE] == 800);
    CHECK(farm.crops[CROP_IRON] + farm.crops[CROP_COAL] == 300 && farm.crops[CROP_IRON] > 115 && farm.crops[CROP_COAL] > 115);
    CHECK(farm.crops[CROP_JEWEL] == 50);
    miner->tools[TOOL_PICKAXE] = 0;
    farm.items[CARD_HAMMER] = 1;
    CHECK(FarmStackCard(&farm, miner->stack, CARD_HAMMER) && miner->tools[TOOL_HAMMER] == 30 && !FarmStackCard(&farm, miner->stack, CARD_AXE));
    miner->tools[TOOL_HAMMER] = 1000;
    for (int i = 0; i < 40; i++) {
        Run(&farm, 2);
        CHECK(FarmRestackCards(&farm, miner->stack, 0, quarry) == 1);
        Run(&farm, 40.5f);
    }
    CHECK(farm.crops[CROP_STONE] + farm.crops[CROP_JEWEL] == 710 && farm.crops[CROP_JEWEL] > 50 && farm.crops[CROP_JEWEL] < 80);
    miner->tools[TOOL_HAMMER] = 0;

    // They do nothing for others.
    Wear(&farm, CARD_HUMAN);
    miner->tools[TOOL_PICKAXE] = 5;
    farm.crops[CROP_STONE] = 50;
    const int coal = farm.crops[CROP_COAL];
    Run(&farm, 2);
    FarmRestackCards(&farm, miner->stack, 0, quarry);
    Run(&farm, 81);
    CHECK(farm.crops[CROP_STONE] == 60 && farm.crops[CROP_COAL] == coal && miner->tools[TOOL_PICKAXE] == 5);
    miner->tools[TOOL_PICKAXE] = 0;

    // A mason turns 2 stone into 1 brick, and nobody else can.
    const int brickyard = FarmGetFree(&farm, CARD_BRICKYARD, 600, 300);
    farm.crops[CROP_STONE] = 50;
    CHECK(!FarmStackCard(&farm, brickyard, CARD_WOOD));
    for (int i = 0; i < 5; i++) CHECK(FarmStackCard(&farm, brickyard, CARD_STONE));
    Run(&farm, 15);
    CHECK(farm.crops[CROP_BRICK] == 50 && FarmCheckRestack(&farm, farm.humans[0].stack, 0, brickyard) != NULL);
    Wear(&farm, CARD_MASON);
    Run(&farm, 16);
    CHECK(farm.crops[CROP_BRICK] == 52 && farm.crops[CROP_STONE] == 46 && farm.humans[0].on < 0 && CardCoins(CARD_BRICK) == 12);

    // A blacksmith turns a hoe or axe, 3 iron and 2 coal into an iron one, which lasts for 50 uses.
    const int smithy = FarmGetFree(&farm, CARD_SMITHY, 600, 0);
    farm.crops[CROP_IRON] = farm.crops[CROP_COAL] = 50;
    Wear(&farm, CARD_BLACKSMITH);
    CHECK(FarmStackCard(&farm, smithy, CARD_AXE) && FarmStackCard(&farm, smithy, CARD_HOE) && !FarmStackCard(&farm, smithy, CARD_IRON_HOE) && !FarmStackCard(&farm, smithy, CARD_WOOD));
    CHECK(FarmInHand(&farm, CARD_AXE) == 4 && FarmInHand(&farm, CARD_HOE) == 4 && FarmSiteHolds(&farm.stacks[smithy], CARD_AXE) == 1);
    Run(&farm, 3);
    CHECK(farm.humans[0].on < 0);
    for (int i = 0; i < 7; i++) CHECK(FarmStackCard(&farm, smithy, CARD_IRON));
    Run(&farm, 15);
    CHECK(farm.humans[0].on < 0 && farm.crops[CROP_IRON] == 50);      // No coal yet
    for (int i = 0; i < 5; i++) CHECK(FarmStackCard(&farm, smithy, CARD_COAL));
    Run(&farm, 30);
    CHECK(farm.items[CARD_IRON_HOE] == 1 && farm.items[CARD_IRON_AXE] == 1 && farm.items[CARD_HOE] == 4 && farm.items[CARD_AXE] == 4);
    CHECK(farm.crops[CROP_COAL] == 46 && farm.crops[CROP_IRON] == 44 && FarmSiteHolds(&farm.stacks[smithy], CARD_IRON) == 1 && farm.humans[0].on < 0);
    CHECK(FarmStackCard(&farm, farm.humans[0].stack, CARD_IRON_AXE) && farm.humans[0].tools[TOOL_AXE] == 50 && FarmInHand(&farm, CARD_IRON_AXE) == 0);
    CHECK(MarketLevel(CARD_IRON_AXE) < 0 && !FarmStackCard(&farm, farm.humans[0].stack, CARD_IRON_HOE));
}

// Houses go on each other, and come off again.
static void TestHouseStack(void)
{
    Farm farm;
    Rich(&farm);
    farm.allFree = true;
    const int first = FarmGetFree(&farm, CARD_HOUSE, 0, 300);
    const int second = FarmGetFree(&farm, CARD_HOUSE, 400, 300);
    const int well = 0;
    CHECK(FarmRestackCards(&farm, second, 0, first) == 1 && farm.stacks[first].count == 2 && farm.stacks[second].count == 0 && farm.humanCount == 3);
    CHECK(FarmCheckRestack(&farm, first, 0, well) != NULL && FarmCheckStack(&farm, first, CARD_BUCKET) != NULL && FarmCheckStack(&farm, first, CARD_WOOD) != NULL);
    const int again = FarmMoveCards(&farm, first, 1, 400, 300);
    CHECK(again >= 0 && again != first && farm.stacks[first].count == 1 && farm.stacks[again].cards[0] == CARD_HOUSE);
}

static void TestMill(void)
{
    Farm farm;
    Rich(&farm);
    const int mill = Pile(&farm, 0, 0, CARD_WOOD, 10);
    CHECK(StackRecipe(&farm.stacks[mill]) == CARD_STABLE);
    for (int i = 0; i < 5; i++) FarmStackCard(&farm, mill, CARD_WHEAT);
    CHECK(StackRecipe(&farm.stacks[mill]) == CARD_MILL && FarmStackCard(&farm, mill, CARD_HUMAN));
    Run(&farm, 10.1f);
    CHECK(farm.stacks[mill].cards[0] == CARD_MILL && farm.crops[CROP_WOOD] == 40 && farm.crops[CROP_WHEAT] == 45);

    // It needs wheat, 2 for each flour.
    const int human = farm.humans[0].stack;
    CHECK(FarmCheckRestack(&farm, human, 0, mill) != NULL && !FarmStackCard(&farm, mill, CARD_CORN));
    const int wheat = Pile(&farm, 300, 0, CARD_WHEAT, 5);
    CHECK(FarmRestackCards(&farm, wheat, 0, mill) == 5 && FarmInHand(&farm, CARD_WHEAT) == 40 && farm.crops[CROP_WHEAT] == 45);
    CHECK(FarmRestackCards(&farm, human, 0, mill) == 1);
    farm.eventCount = 0;
    Run(&farm, 5.1f);
    CHECK(farm.crops[CROP_FLOUR] == 51 && farm.crops[CROP_WHEAT] == 43 && farm.events[0].type == EVENT_GOODS && IsAt(&farm, 0, mill));
    Run(&farm, 6);
    CHECK(farm.crops[CROP_FLOUR] == 52 && farm.humans[0].on < 0 && farm.stacks[mill].buildings[0].stored[CROP_WHEAT] == 1);
    CHECK(CardCoins(CARD_FLOUR) == 7 && FarmInHand(&farm, CARD_WHEAT) == 40);

    // A human can bring the wheat along.
    CHECK(FarmStackCard(&farm, human, CARD_WHEAT) && FarmRestackCards(&farm, human, 0, mill) == 1 && HumanCarries(&farm.humans[0]) == 0);
    Run(&farm, 5.1f);
    CHECK(farm.crops[CROP_FLOUR] == 53 && farm.humans[0].on < 0);

    for (int i = 0; i < 20; i++) CHECK(FarmStackCard(&farm, mill, CARD_WHEAT));
    CHECK(!FarmStackCard(&farm, mill, CARD_WHEAT));
}

// Makes a stable, and unlocks cows and horses.
static int MakeStable(Farm *farm, float x, float y)
{
    const int stable = Pile(farm, x, y, CARD_WOOD, 10);
    farm->marketLevel = MARKET_LEVELS;
    farm->coins = 1000;
    CHECK((farm->humans[0].stack < 0) ? FarmStackCard(farm, stable, CARD_HUMAN) : FarmRestackCards(farm, farm->humans[0].stack, 0, stable) == 1);
    Run(farm, 10.1f);
    CHECK(farm->stacks[stable].cards[0] == CARD_STABLE);
    return stable;
}

static bool IsInPen(const Farm *farm, int animal, int stable, int place)
{
    const Stack *stack = &farm->stacks[farm->animals[animal].stack];
    return farm->animals[animal].pen == stable && farm->animals[animal].place == place &&
        stack->x == farm->stacks[stable].x + (place + 1)*PLOT_WIDTH && stack->y == farm->stacks[stable].y;
}

static void TestStable(void)
{
    Farm farm;
    Rich(&farm);
    farm.marketLevel = MARKET_LEVELS;
    CHECK(FarmCheckBuy(&farm, CARD_COW) != NULL && !FarmBuy(&farm, CARD_HORSE));    // They need a stable

    // The enclosure is as wide as 2 more cards. Next to the edge it moves over.
    const int stable = MakeStable(&farm, BOARD_WIDTH, 200);
    const Stack *stack = &farm.stacks[stable];
    CHECK(StackWidth(stack) == 218 && stack->x == BOARD_WIDTH - 218 - FENCE_ROOM);
    CHECK(FarmBuy(&farm, CARD_COW) && FarmBuy(&farm, CARD_HORSE) && farm.coins == 900);
    CHECK(IsInPen(&farm, 0, stable, 0) && IsInPen(&farm, 1, stable, 1) && !FarmBuy(&farm, CARD_COW));

    // Nothing else fits in it.
    float x = stack->x + 80;
    float y = stack->y;
    CHECK(FarmFindRoom(&farm, &x, &y, BOARD_CARD_HEIGHT, -1) && (y >= stack->y + BOARD_CARD_HEIGHT + FENCE_ROOM || y <= stack->y - BOARD_CARD_HEIGHT - FENCE_ROOM));
    const int plot = AddSoil(&farm, stack->x + 80, stack->y);
    CHECK(fabsf(farm.stacks[plot].y - stack->y) >= BOARD_CARD_HEIGHT + 2*FENCE_ROOM || farm.stacks[plot].x + BOARD_CARD_WIDTH + 2*FENCE_ROOM <= stack->x);

    // The animals move along. A cow never leaves, and a horse can.
    CHECK(FarmMoveCards(&farm, stable, 0, 20, 400) == stable && stack->x == 20 && IsInPen(&farm, 0, stable, 0) && IsInPen(&farm, 1, stable, 1));
    const int cow = farm.animals[0].stack;
    const int horse = farm.animals[1].stack;
    CHECK(FarmMoveCards(&farm, cow, 0, 500, 0) == cow && IsInPen(&farm, 0, stable, 0) && !FarmTakeCards(&farm, cow, 0));
    CHECK(FarmMoveCards(&farm, horse, 0, 400, 450) == horse && farm.animals[1].pen < 0 && farm.stacks[horse].x == 400);
    CHECK(!FarmBuy(&farm, CARD_HORSE));                         // Its place stays its own
    CHECK(FarmMoveCards(&farm, cow, 0, 170, 400) == cow && IsInPen(&farm, 0, stable, 1));
    CHECK(FarmTakeCards(&farm, horse, 0) && FarmInHand(&farm, CARD_HORSE) == 1);
    CHECK(FarmPlaceCard(&farm, 110, 420, CARD_HORSE) >= 0 && IsInPen(&farm, 1, stable, 0));
    MakeStable(&farm, 20, 20);
    CHECK(farm.stacks[stable].x == 20 && FarmBuy(&farm, CARD_HORSE) && farm.animals[2].pen != stable && farm.animals[2].pen >= 0);
    CHECK(!FarmTakeCards(&farm, stable, 0));

    // Without room for the enclosure nobody starts on it.
    FarmReset(&farm, 1);
    farm.items[CARD_SOIL] = 200;
    farm.crops[CROP_WOOD] = 10;
    const int pile = Pile(&farm, 0, 0, CARD_WOOD, 10);
    while (FarmPlaceCard(&farm, 0, BOARD_HEIGHT, CARD_SOIL) >= 0) {}
    CHECK(FarmCheckStack(&farm, pile, CARD_HUMAN) != NULL);
}

static void TestCow(void)
{
    Farm farm;
    Rich(&farm);
    farm.items[CARD_FERTILIZER] = 0;
    const int stable = MakeStable(&farm, 200, 200);
    CHECK(FarmBuy(&farm, CARD_COW));
    const Animal *cow = &farm.animals[0];

    // By hand
    CHECK(!FarmStackCard(&farm, cow->stack, CARD_CARROT) && FarmStackCard(&farm, cow->stack, CARD_CORN));
    Run(&farm, 0.1f);
    CHECK(farm.crops[CROP_CORN] == 49 && AnimalProgress(cow) > 0 && farm.crops[CROP_CARROT] == 50);
    Run(&farm, 30);
    CHECK(farm.items[CARD_FERTILIZER] == 2 && cow->digesting <= 0 && cow->pen == stable);

    // From the stable, one after the other. It keeps corn and carrots.
    CHECK(!FarmStackCard(&farm, stable, CARD_WHEAT) && FarmStackCard(&farm, stable, CARD_CARROT));
    for (int i = 0; i < 3; i++) CHECK(FarmStackCard(&farm, stable, CARD_CORN));
    CHECK(FarmInHand(&farm, CARD_CORN) == 46 && farm.crops[CROP_CORN] == 49);
    Run(&farm, 91);
    CHECK(farm.items[CARD_FERTILIZER] == 8 && farm.crops[CROP_CORN] == 46 && FarmInHand(&farm, CARD_CORN) == 46);
    CHECK(farm.stacks[stable].buildings[0].stored[CROP_CARROT] == 1);

    // A human can bring it.
    const int human = farm.humans[0].stack;
    CHECK(FarmCheckRestack(&farm, human, 0, stable) != NULL && FarmStackCard(&farm, human, CARD_CORN));
    CHECK(FarmRestackCards(&farm, human, 0, stable) == 1 && farm.humans[0].on < 0 && farm.stacks[stable].buildings[0].stored[CROP_CORN] == 1);
    Run(&farm, 300);
    CHECK(AnimalIsHungry(cow) && farm.items[CARD_FERTILIZER] == 10);
}

static void TestHorse(void)
{
    Farm farm;
    Rich(&farm);
    const int stable = MakeStable(&farm, 12, 400);
    const int human = farm.humans[0].stack;
    CHECK(FarmBuy(&farm, CARD_HORSE));
    Animal *horse = &farm.animals[0];
    const int card = horse->stack;

    // It eats from the stable when it is half hungry.
    CHECK(FarmStackCard(&farm, stable, CARD_CARROT));
    Run(&farm, 88);
    CHECK(farm.crops[CROP_CARROT] == 50);
    Run(&farm, 3);
    CHECK(farm.crops[CROP_CARROT] == 49 && AnimalFood(horse) > 0.9f);

    // It carries more than a mule can.
    CHECK(FarmMoveCards(&farm, human, 0, 500, 480) == human);
    const int plot = AddSoil(&farm, 12, 12);
    CHECK(FarmMoveCards(&farm, card, 0, 110, 12) == card && horse->pen < 0);
    CHECK(FarmStackCard(&farm, card, CARD_WATER) && FarmStackCard(&farm, card, CARD_WOOD) && !FarmStackCard(&farm, card, CARD_SOIL));
    MakeRipe(&farm, plot, CROP_WOOD);
    FarmRestackCards(&farm, human, 0, plot);
    Run(&farm, 1.1f);
    CHECK(horse->carried[CARD_WOOD] >= 3 && horse->carried[CARD_ACORN] >= 1);

    // Mules leave wood alone.
    const int mule = MakeAnimal(&farm, 200, 12, CARD_MULE);
    CHECK(!FarmStackCard(&farm, mule, CARD_WOOD));

    // Wood goes to the warehouse, and water stays on the horse. It comes back to its place in the enclosure.
    CHECK(FarmMoveCards(&farm, card, 0, 86, 400) == card && horse->pen == stable);
    AddBuilding(&farm, 40, 300, CARD_WAREHOUSE, CARD_NONE);
    CHECK(FarmRestackCards(&farm, human, 0, card) == 1);
    Run(&farm, 0.3f);
    CHECK(horse->away);
    CHECK(FarmMoveCards(&farm, stable, 0, 60, 440) == stable);
    Run(&farm, 10);
    CHECK(FarmStored(&farm, CARD_WOOD) >= 3 && AnimalCarries(horse) == 1 + horse->carried[CARD_ACORN] && !horse->away);
    CHECK(IsInPen(&farm, 0, stable, 0) && farm.humans[0].on < 0);

    // The player decides what is spent: water from a well next to a horse goes to the hand, and farmers take nothing from it.
    Rich(&farm);
    farm.animals[0] = (Animal){ .card = CARD_HORSE, .stack = -1, .target = -1, .pen = -1 };
    farm.animalCount = 1;
    farm.stacks[0].x = 494;
    farm.stacks[0].y = 24;
    const int field = AddSoil(&farm, 300, 24);
    const int again = FarmPlaceCard(&farm, 410, 24, CARD_HORSE);
    CHECK(FarmStackCard(&farm, 0, CARD_HUMAN));
    Run(&farm, 10);
    CHECK(AnimalCarries(horse) == 0 && farm.items[CARD_WATER] == 53);
    CHECK(FarmStackCard(&farm, again, CARD_CORN_SEED) && FarmStackCard(&farm, again, CARD_WATER));
    FarmTakeCards(&farm, farm.humans[0].stack, 0);
    farm.humans[0].job = CARD_FARMER;
    farm.stacks[field].fallow = 0;
    CHECK(FarmPlaceCard(&farm, 200, 300, CARD_FARMER) >= 0);
    Run(&farm, 5);
    CHECK(AnimalCarries(horse) == 2 && StackSeed(&farm.stacks[field]) == CARD_NONE && HumanCarries(&farm.humans[0]) == 0);
}

// The cards that lie in piles on the board
static int CardsInPiles(const Farm *farm)
{
    int count = 0;
    for (int i = 0; i < MAX_STACKS; i++) if (StackIsPile(&farm->stacks[i])) count += farm->stacks[i].count;
    return count;
}

// Shaking a human or an animal makes it drop its cards, also when it is hungry.
static void TestDropCarried(void)
{
    Farm farm;
    Rich(&farm);
    const int mule = MakeAnimal(&farm, 200, 200, CARD_MULE);
    for (int i = 0; i < 15; i++) CHECK(FarmStackCard(&farm, mule, CARD_CORN));
    CHECK(FarmStackCard(&farm, mule, CARD_WHEAT_SEED));
    farm.animals[0].sinceMeal = 1000;
    const int human = farm.humans[0].stack;
    const int corn = FarmInHand(&farm, CARD_CORN);
    CHECK(CardsInPiles(&farm) == 0 && FarmDropCarried(&farm, mule, 0, 200, 200) == 16);
    CHECK(AnimalCarries(&farm.animals[0]) == 0 && CardsInPiles(&farm) == 16 && FarmInHand(&farm, CARD_CORN) == corn);
    CHECK(farm.crops[CROP_CORN] == 50 && FarmDropCarried(&farm, mule, 0, 200, 200) == 0);

    // More than 20 cards need a second pile, and a human keeps the tools.
    const int count = CardsInPiles(&farm);
    farm.humans[0].carried[CARD_WATER] = 25;
    farm.humans[0].tools[TOOL_HOE] = 5;
    CHECK(FarmDropCarried(&farm, human, 0, 600, 200) == 25 && CardsInPiles(&farm) == count + 25);
    CHECK(HumanCarries(&farm.humans[0]) == 0 && farm.humans[0].tools[TOOL_HOE] == 5);
    CHECK(FarmDropCarried(&farm, 0, 0, 0, 0) == 0);      // A well

    // On a full board they go to the hand.
    for (int i = 0; i < MAX_STACKS; i++) if (farm.stacks[i].count == 0) farm.stacks[i] = (Stack){ .cards = { CARD_SUN }, .count = 1, .x = 1000, .y = 800 };
    const int water = FarmInHand(&farm, CARD_WATER);
    farm.humans[0].carried[CARD_WATER] = 4;
    CHECK(FarmInHand(&farm, CARD_WATER) == water - 4);
    CHECK(FarmDropCarried(&farm, human, 0, 600, 200) == 4 && FarmInHand(&farm, CARD_WATER) == water);
}

// A longer shake makes a human drop the tools too. Worn tools stay worn.
static void TestDropTools(void)
{
    Farm farm;
    Rich(&farm);
    const int human = FarmPlaceCard(&farm, 200, 200, CARD_HUMAN);
    Human *holder = &farm.humans[0];
    CHECK(FarmDropTools(&farm, human, 200, 200) == 0 && FarmDropTools(&farm, 0, 0, 0) == 0);
    CHECK(FarmStackCard(&farm, human, CARD_HOE) && farm.items[CARD_HOE] == 4);
    CHECK(FarmDropTools(&farm, human, 200, 200) == 1 && farm.items[CARD_HOE] == 5 && FarmOnBoard(&farm, CARD_HOE) == 1);
    CHECK(holder->tools[TOOL_HOE] == 0 && FarmStackCard(&farm, human, CARD_AXE) && holder->tools[TOOL_AXE] == 10);

    // Two axes with 13 uses left are two cards. The first one you use again has 3 uses.
    CHECK(FarmStackCard(&farm, human, CARD_AXE) && holder->tools[TOOL_AXE] == 20);
    holder->tools[TOOL_AXE] = 13;
    CHECK(FarmDropTools(&farm, human, 200, 200) == 2 && farm.items[CARD_AXE] == 5 && farm.worn[CARD_AXE] == 7);
    CHECK(FarmStackCard(&farm, human, CARD_AXE) && holder->tools[TOOL_AXE] == 3 && farm.worn[CARD_AXE] == 0);
    CHECK(FarmStackCard(&farm, human, CARD_AXE) && holder->tools[TOOL_AXE] == 13);

    // An iron tool stays one, also when little of it is left. Tools that aren't iron wear out first.
    farm.items[CARD_IRON_AXE] = 1;
    CHECK(FarmStackCard(&farm, human, CARD_IRON_AXE) && holder->tools[TOOL_AXE] == 63 && holder->iron[TOOL_AXE] == 50);
    holder->tools[TOOL_AXE] = holder->iron[TOOL_AXE] = 4;
    CHECK(FarmDropTools(&farm, human, 200, 200) == 1 && farm.items[CARD_IRON_AXE] == 1 && farm.items[CARD_AXE] == 3);
    for (int i = 0; i < MAX_STACKS; i++) if (farm.stacks[i].cards[0] == CARD_IRON_AXE) FarmTakeCards(&farm, i, 0);
    CHECK(FarmStackCard(&farm, human, CARD_IRON_AXE) && holder->tools[TOOL_AXE] == 4 && holder->iron[TOOL_AXE] == 4);
}

// A human with a carrot feeds a hungry mule before the trip. Without one he can only hand over his crops.
static void TestHungryMule(void)
{
    Farm farm;
    Rich(&farm);
    const int mule = MakeAnimal(&farm, 200, 200, CARD_MULE);
    AddBuilding(&farm, 40, 0, CARD_WAREHOUSE, CARD_NONE);
    Animal *animal = &farm.animals[0];
    const int human = farm.humans[0].stack;
    for (int i = 0; i < 18; i++) FarmStackCard(&farm, mule, CARD_CORN);
    animal->sinceMeal = 1000;
    CHECK(FarmCheckRestack(&farm, human, 0, mule) != NULL);
    CHECK(FarmStackCard(&farm, human, CARD_APPLE) && FarmRestackCards(&farm, human, 0, mule) == 1);
    CHECK(animal->carried[CARD_APPLE] == 1 && HumanCarries(&farm.humans[0]) == 0);
    Run(&farm, 5);
    CHECK(AnimalIsHungry(animal) && AnimalCarries(animal) == 19 && farm.humans[0].on < 0);

    // It is full now, but nobody can feed it until the human gets a carrot.
    CHECK(FarmStackCard(&farm, mule, CARD_CORN));
    Run(&farm, 5);
    CHECK(farm.humans[0].on < 0);
    const int carrots = farm.crops[CROP_CARROT];
    CHECK(FarmStackCard(&farm, human, CARD_CARROT));
    Run(&farm, 15);
    CHECK(farm.crops[CROP_CARROT] == carrots - 1 && HumanCarries(&farm.humans[0]) == 0 && !AnimalIsHungry(animal));
    CHECK(FarmStored(&farm, CARD_CORN) == 19 && AnimalCarries(animal) == 0 && farm.humans[0].on < 0);
}

// For testing, everything can be free, also what is locked.
static void TestAllFree(void)
{
    Farm farm;
    FarmReset(&farm, 1);
    farm.coins = 0;
    CHECK(!FarmBuy(&farm, CARD_HORSE) && !FarmBuy(&farm, CARD_AXE) && FarmGetFree(&farm, CARD_MILL, 100, 100) < 0);
    farm.allFree = true;
    CHECK(FarmBuy(&farm, CARD_HORSE) && FarmBuy(&farm, CARD_AXE) && farm.coins == 0 && farm.marketLevel == 0);
    CHECK(FarmInHand(&farm, CARD_HORSE) == 1 && FarmInHand(&farm, CARD_AXE) == 1);

    for (int i = 0; i < RECIPE_COUNT; i++) {
        const int stack = FarmGetFree(&farm, RECIPES[i], 700, 400);
        CHECK(stack >= 0 && farm.stacks[stack].cards[0] == RECIPES[i]);
    }
    CHECK(farm.humanCount == 2 && farm.animalCount == 3 && farm.items[CARD_STRAW_HAT] == 1 && FarmInHand(&farm, CARD_STRAW_HAT) == 0);
    for (int crop = 0; crop < CROP_COUNT; crop++) CHECK(farm.crops[crop] == ((crop == CROP_CLOTH) ? 1 : 0));
    for (int i = 0; i < 2*MAX_ANIMALS; i++) FarmGetFree(&farm, CARD_RABBIT, 700, 400);
    CHECK(farm.animalCount == MAX_ANIMALS && !FarmBuy(&farm, CARD_COW));

    farm.allFree = false;
    CHECK(!FarmBuy(&farm, CARD_AXE) && FarmGetFree(&farm, CARD_MILL, 100, 100) < 0);
}

// A farmer with nothing to do takes a mule to storage before it is full.
static void TestIdleFarmer(void)
{
    Farm farm;
    Rich(&farm);
    const int mule = MakeAnimal(&farm, 200, 200, CARD_MULE);
    AddBuilding(&farm, 40, 0, CARD_WAREHOUSE, CARD_NONE);
    CHECK(FarmStackCard(&farm, mule, CARD_CORN));
    Run(&farm, 12);
    CHECK(FarmStored(&farm, CARD_CORN) == 0 && farm.humans[0].on < 0);     // Other humans wait for you
    CHECK(FarmStackCard(&farm, farm.humans[0].stack, CARD_STRAW_HAT));
    Run(&farm, 9.8f);
    CHECK(farm.humans[0].on < 0);
    Run(&farm, 0.4f);
    CHECK(farm.humans[0].on == mule);
    Run(&farm, 10);
    CHECK(FarmStored(&farm, CARD_CORN) == 1 && farm.humans[0].on < 0);
    Run(&farm, 15);
    CHECK(farm.humans[0].on < 0 && !farm.animals[0].away);                  // Nothing left to carry
}

static void TestBucket(void)
{
    Farm farm;
    Rich(&farm);
    const int pile = Pile(&farm, 200, 200, CARD_WOOD, 5);
    CHECK(StackRecipe(&farm.stacks[pile]) == CARD_BUCKET && FarmStackCard(&farm, pile, CARD_HUMAN));
    Run(&farm, 5.1f);
    CHECK(farm.crops[CROP_WOOD] == 45 && farm.stacks[pile].cards[0] == CARD_BUCKET);
    const int bucket = pile;
    const int *water = &farm.stacks[bucket].buildings[0].stored[0];
    const int human = farm.humans[0].stack;

    // It fills up with 2 cards between it and the well, but not with 3.
    const float card = BOARD_CARD_WIDTH + STACK_GAP;
    CHECK(FarmMoveCards(&farm, bucket, 0, farm.stacks[0].x - 4*card, farm.stacks[0].y) == bucket);
    CHECK(FarmRestackCards(&farm, human, 0, 0) == 1);
    Run(&farm, 3.1f);
    CHECK(*water == 0 && FarmInHand(&farm, CARD_WATER) == 51);
    CHECK(FarmMoveCards(&farm, bucket, 0, farm.stacks[0].x - 3*card, farm.stacks[0].y) == bucket);

    // After 10 water the human leaves the well.
    Run(&farm, 24);
    CHECK(*water == 8 && farm.humans[0].on == 0);
    Run(&farm, 13);
    CHECK(*water == 9 && farm.humans[0].on < 0 && farm.items[CARD_WATER] == 60);

    // Sent back, he goes on. A full bucket leaves the water in the hand.
    CHECK(FarmRestackCards(&farm, human, 0, 0) == 1);
    Run(&farm, 6.1f);
    CHECK(*water == 10 && FarmInHand(&farm, CARD_WATER) == 52 && farm.humans[0].on == 0);

    // Shaking empties it, and you can put water in it yourself.
    CHECK(FarmCheckStack(&farm, bucket, CARD_WATER) != NULL && FarmCheckStack(&farm, bucket, CARD_CORN) != NULL);
    FarmTakeCards(&farm, human, 0);
    CHECK(FarmDropCarried(&farm, bucket, 0, 100, 400) == 10 && *water == 0 && FarmOnBoard(&farm, CARD_WATER) == 10);
    for (int i = 0; i < 3; i++) CHECK(FarmStackCard(&farm, bucket, CARD_WATER));
    CHECK(*water == 3);

    // A human without water takes it all, and one with water puts it in.
    CHECK(FarmStackCard(&farm, bucket, CARD_HUMAN) && *water == 0 && farm.humans[0].carried[CARD_WATER] == 3);
    Run(&farm, 2);
    CHECK(FarmRestackCards(&farm, farm.humans[0].stack, 0, bucket) == 1 && *water == 3 && HumanCarries(&farm.humans[0]) == 0);
    Run(&farm, 2);

    // A farmer without water fetches what the planted plots need, and only then.
    farm.humans[0].job = CARD_FARMER;
    farm.stacks[farm.humans[0].stack].cards[0] = CARD_FARMER;
    const int plots[2] = { AddSoil(&farm, 300, 600), AddSoil(&farm, 600, 600) };
    Run(&farm, 3);
    CHECK(*water == 3 && farm.humans[0].on < 0);
    CHECK(FarmStackCard(&farm, farm.humans[0].stack, CARD_CORN_SEED) && FarmStackCard(&farm, farm.humans[0].stack, CARD_CORN_SEED));
    const int left = farm.items[CARD_WATER];
    for (int i = 0; i < 300 && !(StackIsGrowing(&farm.stacks[plots[0]]) && StackIsGrowing(&farm.stacks[plots[1]])); i++) Run(&farm, 0.1f);
    CHECK(StackIsGrowing(&farm.stacks[plots[0]]) && StackIsGrowing(&farm.stacks[plots[1]]));
    CHECK(*water == 1 && farm.items[CARD_WATER] == left - 2 && HumanCarries(&farm.humans[0]) == 0);
}

// Buckets go on each other, and each keeps its own water.
static void TestBucketStack(void)
{
    Farm farm;
    Rich(&farm);
    farm.allFree = true;
    const float card = BOARD_CARD_WIDTH + STACK_GAP;
    const int stack = FarmGetFree(&farm, CARD_BUCKET, farm.stacks[0].x - card, farm.stacks[0].y);
    const int other = FarmGetFree(&farm, CARD_BUCKET, 200, 500);
    for (int i = 0; i < 4; i++) CHECK(FarmStackCard(&farm, other, CARD_WATER));
    CHECK(FarmRestackCards(&farm, other, 0, stack) == 1 && farm.stacks[other].count == 0 && farm.stacks[stack].count == 2);
    CHECK(StackWater(&farm.stacks[stack]) == 4 && farm.stacks[stack].buildings[1].stored[0] == 4 && FarmInHand(&farm, CARD_WATER) == 46);
    CHECK(FarmCheckStack(&farm, stack, CARD_WAREHOUSE) != NULL && FarmCheckStack(&farm, 0, CARD_BUCKET) != NULL);

    // The well fills all of them.
    for (int i = 0; i < 2; i++) {
        FarmStackCard(&farm, 0, CARD_HUMAN);
        if (i > 0) FarmRestackCards(&farm, farm.humans[0].stack, 0, 0);
        Run(&farm, 32);
    }
    CHECK(StackWater(&farm.stacks[stack]) == 20 && FarmInHand(&farm, CARD_WATER) == 50 && FarmCheckStack(&farm, stack, CARD_WATER) != NULL);

    // Take one off, with its water, and shake only that one.
    const int top = FarmMoveCards(&farm, stack, 1, 200, 500);
    CHECK(top >= 0 && top != stack && StackWater(&farm.stacks[stack]) == 10 && StackWater(&farm.stacks[top]) == 10);
    CHECK(FarmRestackCards(&farm, top, 0, stack) == 1 && FarmDropCarried(&farm, stack, 1, 200, 500) == 10 && StackWater(&farm.stacks[stack]) == 10);

    // A human takes the water of all of them.
    farm.stacks[stack].buildings[1].stored[0] = 5;
    farm.items[CARD_WATER] += 5;
    CHECK(FarmRestackCards(&farm, farm.humans[0].stack, 0, stack) == 1);
    CHECK(farm.humans[0].carried[CARD_WATER] == 15 && StackWater(&farm.stacks[stack]) == 0);
}

static void TestSettings(void)
{
    Farm farm;
    SettingSet(SET_CORN_START_SEEDS, 7.4);
    SettingSet(SET_SOIL_TIME, 0);
    SettingSet(SET_START_WATER, 3);
    FarmReset(&farm, 1);
    CHECK(farm.seeds[CROP_CORN] == 7 && FarmInHand(&farm, CARD_WATER) == 3);
    CHECK(farm.stacks[FarmPlaceCard(&farm, 0, 0, CARD_SOIL)].applied == 1);     // Right away, also while paused
    SettingSet(SET_CORN_GROW_TIME, -5);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);
    SettingSet(SET_CORN_GROW_TIME, NAN);
    CHECK(SettingGet(SET_CORN_GROW_TIME) > 0);
    ResetSettings();
    CHECK(CropSetting(CROP_CARROT, SET_WHEAT_SEED_COINS) == SET_CARROT_SEED_COINS && CropSetting(CROP_APPLE, SET_WHEAT_YIELD) == SET_APPLE_YIELD);
    CHECK(CropCard(CROP_APPLE) == CARD_APPLE && CardCrop(CARD_CARROT_SEED) == CROP_CARROT);
}

// Owning plus using has to match gaining, whatever happens on the farm.
static void TestTotals(void)
{
    static History history;
    Farm farm;
    FarmReset(&farm, 1);
    HistoryReset(&history, &farm);
    CHECK(history.samples[0].gained.coins == 5 && history.samples[0].used.coins == 0);

    FarmGive(&farm, 50, 10);
    FarmBuy(&farm, CARD_CORN_SEED);
    const int plot = AddSoil(&farm, 0, 0);
    FarmStackCard(&farm, plot, CARD_CORN_SEED);
    FarmDiscard(&farm, CARD_WHEAT, 1);
    FarmUpgrade(&farm);
    const Sample sample = HistorySample(&farm);
    CHECK(sample.cardsUsed[CARD_SOIL] == 1 && sample.cardsUsed[CARD_CORN_SEED] == 1 && sample.used.seeds[CROP_CORN] == 1);
    CHECK(sample.gained.crops[CROP_WHEAT] == 10 && sample.used.crops[CROP_WHEAT] == 1);
    CHECK(sample.gained.coins == 57 && sample.used.coins == 11 && sample.owned.coins == 46);
    CHECK(sample.trades.sold[CARD_WHEAT].coins == 2 && sample.trades.bought[CARD_CORN_SEED].count == 1);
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
    TestStart();
    TestGrowing();
    TestTakingOver();
    TestPlacing();
    TestFields();
    TestPiles();
    TestRecipes();
    TestTools();
    TestFarmer();
    TestHoe();
    TestWeeds();
    TestMarket();
    TestDiscard();
    TestStorage();
    TestHarvests();
    TestHunger();
    TestFertilizer();
    TestRabbitWeeds();
    TestRabbitFertilizer();
    TestMule();
    TestCarrying();
    TestTrees();
    TestMill();
    TestBakery();
    TestCrafts();
    TestHouseStack();
    TestStable();
    TestCow();
    TestHorse();
    TestDropCarried();
    TestDropTools();
    TestHungryMule();
    TestAllFree();
    TestIdleFarmer();
    TestBucket();
    TestBucketStack();
    TestSettings();
    TestTotals();
    TestHistoryLength();
    printf(failures ? "%d checks failed\n" : "All farm checks passed\n", failures);
    return failures ? 1 : 0;
}
