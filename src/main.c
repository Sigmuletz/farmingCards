// Farming Cards: drawing and input. The rules are in farm.c, the numbers in settings.c.

#include "farm.h"
#include "history.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "settings.h"
#include "sprites.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define SIDE_X 892
#define SIDE_WIDTH 380
#define STATUS_X 14             // Below the board
#define STATUS_Y 546

#define MOST_ZOOM 1.5f
#define ZOOM_STEP 1.15f         // For one notch of the wheel
#define PAN_EDGE 36             // Cards you drag this close to the edge of the board move the view
#define JUMP_EVERY 4.0f         // Seconds between the jumps of a hungry animal
#define JUMP_SECONDS 0.7f       // Both jumps together
#define JUMP_HEIGHT 18          // In pixels
#define SHAKE_TURNS 3           // Turns that make a shake. Twice as many also shake off the tools of a human.
#define SHAKE_DISTANCE 20       // How far back a turn goes, in pixels
#define SHAKE_SECONDS 0.6f      // Between two turns
#define PAN_SPEED 600           // In pixels per second

// The hand is an arch along the bottom of the screen. Its cards stick out below the edge until they are raised.
#define HAND_CARD_WIDTH 120
#define HAND_CARD_HEIGHT 156
#define HAND_TOP 602            // Top of the card in the middle
#define HAND_RAISE 40
#define HAND_STEP 88.0f         // Between two types of card
#define HAND_TWIN_STEP 34.0f    // Between two cards of the same type
#define HAND_MIN_STEP 26.0f     // Every type stays at least this visible, however big the hand is
#define HAND_MAX_WIDTH 1000.0f  // From the middle of the first card to the middle of the last
#define HAND_MAX_ANGLE 0.227f   // Of the outer cards, in radians
#define HAND_MIN_RADIUS 1100.0f
#define HAND_CARDS_DRAWN 250    // More would overlap completely
#define BOARD_SCALE ((float)BOARD_CARD_WIDTH/HAND_CARD_WIDTH)       // Of a card on the board, without zoom
#define HOP_LENGTH 38.0f        // Of one hop of a human, in pixels
#define HOP_HEIGHT 16.0f
#define SNAP_DISTANCE 22.0f     // How far a dragged card can be from a stack and still snap to it, in pixels
#define GROWTH 0.06f            // How much bigger the selected cards are

#define MAX_FRAME_SECONDS 0.1f  // So a tab that was in the background doesn't jump ahead
#define POPUP_SECONDS 1.4f
#define POPUP_WATER CROP_COUNT
#define POPUP_FERTILIZER (CROP_COUNT + 1)
#define POPUP_COUNT (CROP_COUNT + 2)
#define MESSAGE_SECONDS 2.5f
#define FLIGHT_SECONDS 0.55f    // Of a card that jumps onto a mule or off it
#define FLIGHT_DELAY 0.07f      // Between two of them
#define FLIGHT_COUNT 48

static const Color INK = { 62, 48, 34, 255 };
static const Color INK_SOFT = { 122, 101, 76, 255 };
static const Color PAPER = { 250, 241, 214, 255 };
static const Color PANEL = { 236, 220, 180, 255 };
static const Color BORDER = { 70, 98, 50, 255 };
static const Color LEAF = { 74, 140, 62, 255 };
static const Color LEAF_DARK = { 48, 104, 46, 255 };
static const Color SOIL = { 138, 98, 62, 255 };
static const Color WHEAT = { 232, 184, 64, 255 };
static const Color APPLE = { 204, 52, 44, 255 };
static const Color CARROT = { 240, 138, 44, 255 };
static const Color CHERRY = { 226, 110, 150, 255 };
static const Color WOOD = { 150, 100, 60, 255 };
static const Color FLOUR = { 214, 190, 140, 255 };
static const Color FLAX = { 98, 146, 226, 255 };
static const Color BREAD = { 196, 122, 54, 255 };
static const Color CLOTH = { 214, 196, 152, 255 };
static const Color BOARDS = { 206, 150, 88, 255 };
static const Color STONE = { 142, 148, 158, 255 };
static const Color BRICK = { 178, 84, 62, 255 };
static const Color COAL = { 72, 70, 82, 255 };
static const Color JEWEL = { 196, 60, 150, 255 };
static const Color IRON = { 104, 128, 168, 255 };
static const Color WEED = { 152, 178, 48, 255 };
static const Color WATER = { 70, 150, 214, 255 };
static const Color SUN = { 255, 196, 40, 255 };
static const Color FERTILIZER = { 150, 170, 92, 255 };
static const Color FENCE = { 176, 118, 66, 255 };
static const Color FENCE_LIGHT = { 222, 170, 108, 255 };
static const Color FENCE_DARK = { 82, 50, 30, 255 };
static const Color ROPE = { 226, 188, 120, 255 };
static const Color STRAW = { 206, 176, 104, 255 };    // On the ground of an enclosure
static const Color FIELD = { 158, 124, 74, 255 };
static const Color BAD = { 206, 66, 48, 255 };

typedef enum { SPEED_NORMAL, SPEED_FAST, SPEED_SUPER, SPEED_COUNT } Speed;

typedef struct {
    Vector2 position;
    float age;
    Harvest harvest;
    int cards;          // Water or fertilizer
} Popup;

typedef struct {
    float age;
    int coins;
} CoinPopup;

// A card that jumps from one place on the screen to another
typedef struct {
    Card card;
    Vector2 from, to;   // Its middle
    float age;          // Below 0 it waits for the ones before it
} Flight;

// Where a card is drawn now. It slides from there to its place.
typedef struct {
    Card card;
    Vector2 position;   // Middle of the card
    float angle;        // In degrees
    float scale;
    float raised;       // In pixels
} HandCard;

static Farm farm;
static History history;
static Speed speed = SPEED_NORMAL;
static bool paused = false;
static Card dragged = CARD_NONE;    // The lowest one, if it is a stack
static int draggedAmount;           // How many of that card come from the hand or storage. From the board it is a stack.
static bool draggedFromStorage = false;     // These are in the hand for the farm, and go back if you don't use them.
static int storageStack, storageIndex;      // The building they come from, or stack -1 for all buildings
static int draggedStack = -1;       // The stack on the board that it comes from, or -1
static int draggedFirst;            // The lowest card of that stack that moves
static bool draggedPlots[MAX_STACKS];   // The plots that move: a whole field, or one plot of it with Shift
static HandCard draggedPose;
static Vector2 dragOffset;          // From the pointer to the middle of the dragged card
static Vector2 dragStart;
static int shakeTurns;              // How often the dragged card turned back, quickly after each other
static float shakeAge;              // Seconds since the last turn
static Vector2 shakeFar;            // The farthest it got since it turned
static Vector2 shakeWay;            // The direction it goes, -1 or 1 on both axes, or 0 if that isn't known yet
static bool shakenOff[MAX_STACKS];  // Piles that fell off the dragged card. It doesn't go back on them.
static int snapStack = -1;          // The stack that the dragged card snaps to, or -1
static Vector2 snapPlace;           // On the screen. Stays set while the card leaves.
static float snapped = 0;           // 0 is at the pointer, 1 is in the stack
static Camera2D camera;             // The part of the board you see. Everything on the board is in the pixels of the farm.
static float zoomWanted = 1;        // The camera slides to it
static Vector2 zoomAt;              // This place on the screen stays where it is
static bool onCamera = false;       // While the board is drawn
static bool pastEdge;                // The dragged card has been away from the edge of the view
static bool panning = false;        // You drag the board itself
static Vector2 stackShown[MAX_STACKS];  // Where each stack is drawn. It slides from there to its place.
static HandCard hand[HAND_CARDS_DRAWN];     // Sorted by type, see HAND_ORDER
static float handOffsets[HAND_CARDS_DRAWN]; // Along the arch, from the middle
static float handRadius = HAND_MIN_RADIUS;
static int handCount = 0;
static int hoveredCard = -1;        // Index in hand, or -1
static float stackGrown[MAX_STACKS];    // 0 to 1, for the selected cards
static int stackGrownFirst[MAX_STACKS]; // The lowest selected card
static Vector2 hopFrom[MAX_HUMANS]; // Where a hopping human was drawn when he left
static float hopBefore[MAX_HUMANS]; // Seconds left in the last frame
static Vector2 animalHopFrom[MAX_ANIMALS];  // The same for animals
static float animalHopBefore[MAX_ANIMALS];
static float jumpAge[MAX_ANIMALS];  // Seconds since a hungry animal last started to jump
static Flight flights[FLIGHT_COUNT];
static int flightCount = 0;
static Popup popups[POPUP_COUNT];   // One per crop, so harvests of several plots stay readable. The last ones are for water and fertilizer.
static CoinPopup coinPopup;
static Card lastDiscarded = CARD_NONE;     // On top of the discard pile
static char message[96] = "";
static Color messageColor;
static float messageLeft = 0;

static const char *const CARD_NAMES[CARD_COUNT] = { "Soil", "Wheat seed", "Corn seed", "Carrot seed", "Apple seed", "Cherry seed", "Acorn", "Flax seed",
    "Water", "Sun", "Fertilizer", "Wheat", "Corn", "Carrot", "Apple", "Cherry", "Wood", "Fiber", "Dandelion", "Flour", "Bread", "Cloth", "Board", "Stone", "Brick", "Coal", "Jewel", "Iron", "Hoe", "Axe",
    "Hammer", "Pickaxe",
    "Iron hoe", "Iron axe", "Straw hat", "Chef's hat", "Work cap", "Miner's hat", "Mason's hat", "Smith's hat", "Human", "Farmer", "Cook", "Carpenter", "Miner", "Mason", "Blacksmith",
    "Rabbit", "Mule", "Cow", "Horse", "Warehouse", "Seed vault", "Well", "Bucket", "House", "Mill", "Bakery", "Sawmill", "Quarry", "Brickyard", "Smithy", "Stable" };
// The hand sorts itself in this order: who works and what they use, what goes on the board, seeds, then harvested crops.
static const Card HAND_ORDER[] = { CARD_HUMAN, CARD_FARMER, CARD_COOK, CARD_CARPENTER, CARD_MINER, CARD_MASON, CARD_BLACKSMITH, CARD_HORSE, CARD_MULE, CARD_COW, CARD_RABBIT, CARD_STRAW_HAT, CARD_CHEF_HAT, CARD_CARPENTER_HAT, CARD_MINER_HAT, CARD_MASON_HAT, CARD_SMITH_HAT,
    CARD_IRON_HOE, CARD_IRON_AXE, CARD_HOE, CARD_AXE, CARD_HAMMER, CARD_PICKAXE,
    CARD_SOIL, CARD_WATER, CARD_SUN, CARD_FERTILIZER, CARD_WHEAT_SEED, CARD_CORN_SEED, CARD_CARROT_SEED, CARD_APPLE_SEED, CARD_CHERRY_SEED, CARD_ACORN, CARD_FLAX_SEED,
    CARD_WHEAT, CARD_CORN, CARD_CARROT, CARD_APPLE, CARD_CHERRY, CARD_DANDELION, CARD_FLOUR, CARD_BREAD, CARD_FIBER, CARD_CLOTH, CARD_WOOD, CARD_BOARD, CARD_STONE, CARD_BRICK, CARD_COAL, CARD_JEWEL, CARD_IRON };
#define HAND_TYPES ((int)(sizeof HAND_ORDER/sizeof HAND_ORDER[0]))
static const Card GOODS[] = { CARD_WHEAT_SEED, CARD_CORN_SEED, CARD_SOIL, CARD_CARROT_SEED, CARD_APPLE_SEED, CARD_SUN,
    CARD_HOE, CARD_AXE, CARD_CHERRY_SEED, CARD_ACORN, CARD_FLAX_SEED, CARD_COW, CARD_HORSE };
#define GOODS_COUNT ((int)(sizeof GOODS/sizeof GOODS[0]))
static const char *const TOOL_NAMES[TOOL_COUNT] = { "Hoe", "Axe", "Hammer", "Pickaxe" };
static const char *const CROP_NAMES[CROP_COUNT] = { "Wheat", "Corn", "Carrot", "Apple", "Cherry", "Wood", "Fiber", "Dandelion", "Flour", "Bread", "Cloth", "Board", "Stone", "Brick", "Coal", "Jewel", "Iron" };
static const char *const MANY_CROPS[CROP_COUNT] = { "Wheat", "Corn", "Carrots", "Apples", "Cherries", "Wood", "Fiber", "Dandelions", "Flour", "Bread", "Cloth", "Boards", "Stone", "Bricks", "Coal", "Jewels", "Iron" };
static const char *const SEED_NAMES[CROP_PLANTED_COUNT] = { "Wheat", "Corn", "Carrot", "Apple", "Cherry", "Acorn", "Flax" };
static const char *const PLANT_NAMES[CROP_PLANTED_COUNT] = { "Wheat", "Corn", "Carrot", "Apple tree", "Cherry tree", "Oak tree", "Flax" };

#define RECIPES_SHOWN 13    // On one page. The first page has the farm, the second the crafts.
static int recipePage = 0;

// ---------------------------------------------------------------- Layout

// From the top of a card
#define TITLE_Y 9
#define NOTE_Y 69

// The market has 3 rows of 5: what it sells, and the upgrade. Below it are 3 rows of recipes, with a button for the next page, then what you stored and
// the discard pile.
static Rectangle MarketRect(int item)
{
    return (Rectangle){ SIDE_X + (item%5)*76.5f, 128 + (item/5)*68.0f, 72, 62 };
}

static Rectangle RecipeSlotRect(int slot)
{
    return (Rectangle){ SIDE_X + (slot%5)*76.5f, 336 + (slot/5)*46.5f, 72, 43 };
}

static Rectangle RecipeRect(int recipe)
{
    return RecipeSlotRect(recipe%RECIPES_SHOWN);
}

// Turns the page
static Rectangle RecipePageRect(void)
{
    return RecipeSlotRect(14);
}

// Returns the recipe at this place on the screen, or -1.
static int RecipeAt(Vector2 point)
{
    for (int i = 0; i < RECIPE_COUNT; i++) if (i/RECIPES_SHOWN == recipePage && CheckCollisionPointRec(point, RecipeRect(i))) return i;
    return -1;
}

static Rectangle SlotRect(int slot)
{
    return (Rectangle){ SIDE_X + slot*127.0f, 478, 124, 110 };
}

static Rectangle DiscardRect(void)
{
    return SlotRect(2);
}

// What all buildings of this type store
static Rectangle StorageRect(Card building)
{
    return SlotRect((building == CARD_SEED_VAULT) ? 1 : 0);
}

// How many kinds a building stores. Every crop goes in a warehouse, but not every crop has seeds.
static int StoredKinds(Card building)
{
    return (building == CARD_SEED_VAULT) ? CROP_PLANTED_COUNT : CROP_COUNT;
}

static Rectangle StoredRect(Card building, Crop crop)
{
    const Rectangle area = StorageRect(building);
    const int columns = (building == CARD_SEED_VAULT) ? (CROP_PLANTED_COUNT + 1)/2 : (CROP_COUNT + 2)/3;
    const float width = (area.width - 8)/columns;
    const float height = (building == CARD_SEED_VAULT) ? 45 : 30;
    return (Rectangle){ area.x + 4 + (int)crop%columns*width, area.y + 18 + (int)crop/columns*height, width, height };
}

// While a card is dragged, the left half of the pile takes 1 and the right half takes all.
static Rectangle DiscardHalfRect(bool all)
{
    const Rectangle pile = DiscardRect();
    return (Rectangle){ pile.x + (all ? pile.width/2 : 0), pile.y, pile.width/2, pile.height };
}

// Button 0 is pause, then one for each speed.
static Rectangle SpeedButtonRect(int button)
{
    return (Rectangle){ SIDE_X + button*95.5f, 55, 90, 34 };
}

static const Rectangle BOARD = { 0, 0, BOARD_WIDTH, BOARD_HEIGHT };
static const Rectangle VIEW = { 9, 8, 868, 530 };        // Where you see it on the screen

// Is this place on the screen on the board?
static bool OnBoard(Vector2 point)
{
    return CheckCollisionPointRec(point, VIEW);
}

static Vector2 ToBoard(Vector2 point)
{
    return GetScreenToWorld2D(point, camera);
}

static Vector2 ToScreen(Vector2 place)
{
    return GetWorldToScreen2D(place, camera);
}

// How much smaller a card on the board is than one in the hand
static float BoardScale(void)
{
    return BOARD_SCALE*camera.zoom;
}

// How much of each card peeks out. Fertilizer that waits on a full plot squeezes the others, as a plot can't get higher.
static float StackStep(const Stack *stack)
{
    if (!StackIsPlot(stack) || stack->count <= PLOT_CARDS) return STACK_STEP;
    return (PLOT_CARDS - 1)*(float)STACK_STEP/(stack->count - 1);
}

// The place of one card in a stack that has its top left corner there. Only the last card shows completely.
static Rectangle StackedCardRect(const Stack *stack, Vector2 corner, int index)
{
    return (Rectangle){ corner.x, corner.y + index*StackStep(stack), BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT };
}

#define STORED_COLUMNS 4    // On one row of the front card of a building. More kinds than fit on 2 rows get 3 lower and longer ones.

// How many kinds are in this building
static int KindsInside(const Building *building)
{
    int kinds = 0;
    for (int crop = 0; crop < CROP_COUNT; crop++) kinds += building->stored[crop] > 0;
    return kinds;
}

// Where the front card of a building shows how much it has of a crop. Only what is in it takes room.
static Rectangle StoredColumn(Rectangle card, const Building *building, Crop crop)
{
    const int kinds = KindsInside(building);
    int place = 0;
    for (int i = 0; i < (int)crop; i++) place += building->stored[i] > 0;
    const int most = (kinds > 2*STORED_COLUMNS) ? (int)fmaxf(STORED_COLUMNS + 1, (float)((kinds + 2)/3)) : STORED_COLUMNS;
    const int row = place/most;
    const int rows = (kinds + most - 1)/most;
    const int columns = (row < rows - 1) ? most : kinds - row*most;
    const float width = (card.width - 6)/columns;
    const float height = (rows > 2) ? 25 : 36;
    return (Rectangle){ card.x + 3 + (place%most)*width, card.y + card.height - 1 - (rows - row)*height, width, height };
}

// Around the cards of a stack, on the board
static Rectangle StackRect(int index)
{
    const Stack *stack = &farm.stacks[index];
    const Vector2 corner = (StackIsHuman(stack) || StackIsAnimal(stack)) ? stackShown[index] : (Vector2){ stack->x, stack->y };
    return (Rectangle){ corner.x, corner.y, BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT + (stack->count - 1)*StackStep(stack) };
}

// The place of a human in the stack he works on: on top, but not below the room that a plot has.
static int WorkerPlace(const Stack *stack)
{
    return (StackIsPlot(stack) && stack->count > PLOT_CARDS - 1) ? PLOT_CARDS - 1 : stack->count;
}

// Returns the stack at this place on the board, or -1. Humans are on top, then animals.
static int StackAt(Vector2 point)
{
    int found = -1;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm.stacks[i].count == 0 || !CheckCollisionPointRec(point, StackRect(i))) continue;
        if (StackIsHuman(&farm.stacks[i])) return i;
        if (found < 0 || !StackIsAnimal(&farm.stacks[found])) found = i;
    }
    return found;
}

// Returns which card of the stack is under the point.
static int StackedCardAt(int index, Vector2 point)
{
    const int card = (int)((point.y - StackRect(index).y)/StackStep(&farm.stacks[index]));
    return (card < farm.stacks[index].count) ? card : farm.stacks[index].count - 1;
}

// ---------------------------------------------------------------- Input

static void ShowMessage(const char *text)
{
    snprintf(message, sizeof message, "%s", text);
    messageColor = BAD;
    messageLeft = MESSAGE_SECONDS;
}

static void ShowGoodMessage(const char *text)
{
    ShowMessage(text);
    messageColor = LEAF_DARK;
}

// Cards of one type in the hand, without the ones being dragged
static int HandCount(Card card)
{
    return FarmInHand(&farm, card) - ((dragged == card && draggedStack < 0) ? draggedAmount : 0);
}

static int HandTotal(void)
{
    int total = 0;
    for (int i = 0; i < HAND_TYPES; i++) total += HandCount(HAND_ORDER[i]);
    return total;
}

// Spreads the cards over the arch. Cards of the same type are closer together,
// and a hand that is too wide is squeezed.
static void SpreadHand(void)
{
    int types = 0;
    for (int i = 1; i < handCount; i++) types += hand[i].card != hand[i - 1].card;
    const int twins = (handCount > 0) ? handCount - 1 - types : 0;

    float step = HAND_STEP;
    float twinStep = HAND_TWIN_STEP;
    float width = types*step + twins*twinStep;
    if (width > HAND_MAX_WIDTH) {
        step = fmaxf(step*HAND_MAX_WIDTH/width, HAND_MIN_STEP);
        twinStep = (HAND_MAX_WIDTH - types*step)/twins;
        width = HAND_MAX_WIDTH;
    }
    handRadius = fmaxf(HAND_MIN_RADIUS, width/2/HAND_MAX_ANGLE);

    float offset = -width/2;
    for (int i = 0; i < handCount; i++) {
        if (i > 0) offset += (hand[i].card == hand[i - 1].card) ? twinStep : step;
        handOffsets[i] = offset;
    }
}

// Makes the hand match the farm. New cards slide in from the given place.
static void DealHand(Vector2 from, float scale)
{
    static HandCard before[HAND_CARDS_DRAWN];
    const int beforeCount = handCount;
    const int total = HandTotal();
    memcpy(before, hand, sizeof before);

    int next = 0;
    handCount = 0;
    for (int i = 0; i < HAND_TYPES; i++) {
        const Card card = HAND_ORDER[i];
        int count = HandCount(card);
        // A huge hand shows fewer cards, in the same proportions.
        if (total > HAND_CARDS_DRAWN && count > 0) count = 1 + (int)((float)count/total*(HAND_CARDS_DRAWN - HAND_TYPES));
        for (; next < beforeCount && before[next].card == card; next++)
            if (count > 0) {
                hand[handCount++] = before[next];
                count--;
            }
        for (; count > 0; count--) hand[handCount++] = (HandCard){ card, from, 0, scale, 0 };
    }
    SpreadHand();
}

// New cards normally come from below the screen.
static void DealHandFromBelow(void)
{
    DealHand((Vector2){ SCREEN_WIDTH/2.0f, SCREEN_HEIGHT + HAND_CARD_HEIGHT }, 1);
}

static Vector2 Middle(Rectangle area)
{
    return (Vector2){ area.x + area.width/2, area.y + area.height/2 };
}

// Where a card in the hand belongs
static HandCard HandPlace(int index)
{
    const float angle = handOffsets[index]/handRadius;
    const float middle = HAND_TOP + HAND_CARD_HEIGHT/2.0f;
    return (HandCard){
        .card = hand[index].card,
        .position = { SCREEN_WIDTH/2.0f + handRadius*sinf(angle), middle + handRadius*(1 - cosf(angle)) },
        .angle = angle*RAD2DEG,
        .scale = 1,
        .raised = (index == hoveredCard) ? HAND_RAISE : 0,
    };
}

// raised is how far the card sticks out of its place, so the space it left still counts.
static bool OnHandCard(Vector2 point, int index, float raised)
{
    const HandCard place = HandPlace(index);
    const float angle = place.angle*DEG2RAD;
    const Vector2 from = { point.x - place.position.x, point.y - place.position.y };
    const float x = from.x*cosf(angle) + from.y*sinf(angle);
    const float y = from.y*cosf(angle) - from.x*sinf(angle);
    return fabsf(x) <= HAND_CARD_WIDTH/2.0f && y >= -HAND_CARD_HEIGHT/2.0f - raised && y <= HAND_CARD_HEIGHT/2.0f;
}

// Returns the index of the card in the hand under the point, or -1.
static int HandCardAt(Vector2 point)
{
    if (OnBoard(point)) return -1;    // A raised card can reach over the board.
    // Cards further to the right are on top.
    for (int i = handCount - 1; i >= 0; i--)
        if (OnHandCard(point, i, 0)) return i;
    if (hoveredCard >= 0 && hoveredCard < handCount && OnHandCard(point, hoveredCard, HAND_RAISE)) return hoveredCard;
    return -1;
}

static bool OverHand(Vector2 point)
{
    return point.y >= HAND_TOP - 8;
}

static void StartDrag(Card card, int amount, HandCard pose, Vector2 mouse)
{
    dragged = card;
    draggedAmount = amount;
    draggedPose = pose;
    draggedPose.card = card;
    dragOffset = (Vector2){ pose.position.x - mouse.x, pose.position.y - mouse.y };
    dragStart = shakeFar = mouse;
    shakeWay = (Vector2){ 0 };
    shakeTurns = 0;
    memset(shakenOff, 0, sizeof shakenOff);
    snapStack = -1;
    snapped = 0;
}

// Takes a card from a pile or from buildings with the ones above it, or everything else as a whole.
static void DragFromBoard(int index, Vector2 mouse)
{
    const Stack *stack = &farm.stacks[index];
    draggedStack = index;
    draggedFirst = StackSplits(stack) ? StackedCardAt(index, ToBoard(mouse)) : 0;
    if (StackIsHuman(stack)) farm.humans[FarmHumanOf(&farm, index)].held = true;
    if (StackIsAnimal(stack)) farm.animals[FarmAnimalOf(&farm, index)].held = true;
    memset(draggedPlots, 0, sizeof draggedPlots);
    if (StackIsPlot(stack)) {
        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) draggedPlots[index] = true;
        else FarmField(&farm, index, draggedPlots);
    }
    const Rectangle card = StackedCardRect(&farm.stacks[index], stackShown[index], draggedFirst);
    StartDrag(stack->cards[draggedFirst], 1, (HandCard){ .position = ToScreen(Middle(card)), .scale = BoardScale() }, mouse);
}

// How many of these cards one drag takes from the hand or from storage
static int DragAmount(int available)
{
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    const int most = shift ? (int)SettingGet(SET_SHIFT_CARDS) : 1;
    return (available < most) ? available : most;
}

// Takes cards out of the hand.
static void DragFromHand(int index, Vector2 mouse)
{
    HandCard pose = hand[index];
    const float angle = pose.angle*DEG2RAD;
    pose.position.x += sinf(angle)*pose.raised;
    pose.position.y -= cosf(angle)*pose.raised;
    pose.raised = 0;

    // This card goes, and not another one of the same type.
    handCount--;
    memmove(&hand[index], &hand[index + 1], (handCount - index)*sizeof hand[0]);
    hoveredCard = -1;
    StartDrag(pose.card, (IsHumanCard(pose.card) || IsAnimalCard(pose.card)) ? 1 : DragAmount(FarmInHand(&farm, pose.card)), pose, mouse);
    DealHandFromBelow();
}

static const Card BUILDINGS[] = { CARD_WAREHOUSE, CARD_SEED_VAULT };
#define BUILDING_COUNT ((int)(sizeof BUILDINGS/sizeof BUILDINGS[0]))

static Card StoredCard(Card building, Crop crop)
{
    return (building == CARD_SEED_VAULT) ? (Card)(CARD_WHEAT_SEED + crop) : CropCard(crop);
}

// Pulls cards out of one building, or out of all of them if stack is -1.
static void DragFromStorage(int stack, int index, Card card, int available, Vector2 mouse)
{
    draggedFromStorage = true;
    storageStack = stack;
    storageIndex = index;
    StartDrag(card, FarmTakeStored(&farm, stack, index, card, DragAmount(available)),
        (HandCard){ .position = mouse, .scale = BoardScale() }, mouse);
}

// The crop at this place on the front card, if there is any in the building. Otherwise the one it has most of.
static Crop StoredCropAt(int stack, int index, Vector2 place)
{
    const int *stored = farm.stacks[stack].buildings[index].stored;
    const Rectangle area = StackRect(stack);
    const Vector2 corner = { area.x, area.y };
    if (index == farm.stacks[stack].count - 1 && place.y > area.y + index*STACK_STEP + STACK_STEP)
        for (int crop = 0; crop < CROP_COUNT; crop++)
            if (stored[crop] > 0 && CheckCollisionPointRec(place, StoredColumn(StackedCardRect(&farm.stacks[stack], corner, index), &farm.stacks[stack].buildings[index], crop))) return crop;
    Crop most = 0;
    for (int crop = 1; crop < CROP_COUNT; crop++) if (stored[crop] > stored[most]) most = crop;
    return most;
}

static void DragFromBuilding(int index, Vector2 mouse)
{
    const Stack *stack = &farm.stacks[index];
    const int building = StackedCardAt(index, ToBoard(mouse));
    const char *name = TextToLower(CARD_NAMES[stack->cards[building]]);
    if (BuildingStored(stack, building) == 0) ShowMessage(TextFormat("This %s is empty", name));
    else {
        const Crop crop = StoredCropAt(index, building, ToBoard(mouse));
        DragFromStorage(index, building, StoredCard(stack->cards[building], crop), stack->buildings[building].stored[crop], mouse);
    }
}

// Starts dragging a crop or seed from the boxes that show what is stored.
static void DragFromBoxes(Vector2 mouse)
{
    for (int i = 0; i < BUILDING_COUNT; i++) {
        for (int crop = 0; crop < StoredKinds(BUILDINGS[i]); crop++) {
            const Card card = StoredCard(BUILDINGS[i], crop);
            const int stored = FarmStored(&farm, card);
            if (stored > 0 && CheckCollisionPointRec(mouse, StoredRect(BUILDINGS[i], crop))) DragFromStorage(-1, 0, card, stored, mouse);
        }
    }
}

// Moves a value towards its target, equally fast at any frame rate.
static float Ease(float value, float target, float speedPerSecond, float seconds)
{
    return target + (value - target)*expf(-speedPerSecond*seconds);
}

static void UpdateHand(float seconds)
{
    DealHandFromBelow();
    for (int i = 0; i < handCount; i++) {
        const HandCard place = HandPlace(i);
        HandCard *card = &hand[i];
        card->position.x = Ease(card->position.x, place.position.x, 12, seconds);
        card->position.y = Ease(card->position.y, place.position.y, 12, seconds);
        card->angle = Ease(card->angle, place.angle, 12, seconds);
        card->scale = Ease(card->scale, place.scale, 12, seconds);
        card->raised = Ease(card->raised, place.raised, 20, seconds);
    }
    if (dragged == CARD_NONE) return;

    // Away from the hand the card shrinks to its size on the board.
    const Vector2 mouse = GetMousePosition();
    const float scale = (draggedStack >= 0 || !OverHand(mouse)) ? BoardScale() : 1;
    if (draggedStack < 0) {
        dragOffset.x = Ease(dragOffset.x, 0, 18, seconds);
        dragOffset.y = Ease(dragOffset.y, 0, 18, seconds);
    }
    draggedPose.position = (Vector2){ mouse.x + dragOffset.x, mouse.y + dragOffset.y };
    draggedPose.scale = Ease(draggedPose.scale, scale, 18, seconds);
    // In the hand it leans into the movement.
    const float lean = (scale == 1) ? fmaxf(-12, fminf(12, GetMouseDelta().x)) : 0;
    draggedPose.angle = Ease(draggedPose.angle, lean, 10, seconds);
}

// Where the lowest dragged card would lie on the board if it didn't snap: its top left corner
static Vector2 DraggedCorner(void)
{
    const Vector2 middle = ToBoard(draggedPose.position);
    return (Vector2){ middle.x - BOARD_CARD_WIDTH/2.0f, middle.y - BOARD_CARD_HEIGHT/2.0f };
}

// Seeds and crops go into a building instead of on top of it. So does what you give to a human or an animal.
static bool IsStoring(int target)
{
    const Stack *stack = &farm.stacks[target];
    if (StackIsAnimal(stack)) return !IsHumanCard(dragged);     // He sits on it
    if (IsSiteCard(stack->cards[0])) return !IsHumanCard(dragged) && dragged != stack->cards[0];
    return StackIsHuman(stack) || (StackIsBuildings(stack) && !IsBuildingCard(dragged));
}

static const char *CheckDrop(int target)
{
    if (draggedStack >= 0) return FarmCheckRestack(&farm, draggedStack, draggedFirst, target);
    const char *problem = FarmCheckHave(&farm, dragged);
    return (problem != NULL) ? problem : FarmCheckStack(&farm, target, dragged);
}

// The stack closest to the dragged card, or -1 if none is close. Stacks that can take it go first.
static int DropTarget(void)
{
    // Soil, whole plots and animals never go on a stack. They move beside it.
    if (dragged == CARD_NONE || dragged == CARD_SOIL || (IsSiteCard(dragged) && !StacksOnItself(dragged)) || IsAnimalCard(dragged) || !OnBoard(GetMousePosition())) return -1;

    const Vector2 corner = DraggedCorner();
    int target = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm.stacks[i].count == 0 || shakenOff[i] || (i == draggedStack && draggedFirst == 0)) continue;
        // So do buildings, except on each other.
        if (IsBuildingCard(dragged) && !StackIsBuildings(&farm.stacks[i])) continue;
        if (StacksOnItself(dragged) && (farm.stacks[i].count == 0 || farm.stacks[i].cards[0] != dragged)) continue;
        // Anywhere from the first card of the stack to the place for the next one
        const Rectangle area = StackRect(i);
        const int next = (i == draggedStack) ? draggedFirst : farm.stacks[i].count;
        const float bottom = area.y + next*StackStep(&farm.stacks[i]);
        if (IsHumanCard(dragged) && StackIsHuman(&farm.stacks[i])) continue;
        const float x = corner.x - area.x;
        const float y = corner.y - fmaxf(area.y, fminf(corner.y, bottom));
        float distance = hypotf(x, y);
        if ((IsStoring(i) || IsHumanCard(dragged)) && CheckCollisionPointRec(ToBoard(GetMousePosition()), area)) distance = 0;
        if (distance > SNAP_DISTANCE) continue;
        if (CheckDrop(i) != NULL) distance += SNAP_DISTANCE;
        if (distance >= best) continue;
        best = distance;
        target = i;
    }
    return target;
}

// Is this stable being dragged? Its enclosure and the animals in it go along.
static bool IsDraggedStable(int index)
{
    return dragged == CARD_STABLE && draggedStack == index;
}

static bool IsInDraggedStable(int animal)
{
    return farm.animals[animal].pen >= 0 && !farm.animals[animal].away && IsDraggedStable(farm.animals[animal].pen);
}

static bool IsDraggedPlot(int index)
{
    return dragged != CARD_NONE && draggedStack >= 0 && draggedPlots[index];
}

// Moves a card that hops. before and from are kept between frames. Returns false if it isn't hopping.
static bool ShowHop(Vector2 *shown, Vector2 place, float hopLeft, float hopTime, float *before, Vector2 *from)
{
    if (hopLeft > *before) *from = *shown;
    *before = hopLeft;
    if (hopLeft <= 0) return false;
    const float done = 1 - hopLeft/hopTime;
    const float hopCount = fmaxf(roundf(Vector2Distance(*from, place)/HOP_LENGTH), 1);
    *shown = Vector2Lerp(*from, place, done);
    shown->y -= HOP_HEIGHT*fabsf(sinf(PI*hopCount*done));
    return true;
}

// A hungry animal jumps twice every few seconds to ask for food. Returns how high it is.
static float JumpHeight(int animal, float seconds)
{
    if (!AnimalIsHungry(&farm.animals[animal]) || farm.animals[animal].held) {
        jumpAge[animal] = 0;
        return 0;
    }
    if (!paused) jumpAge[animal] = fmodf(jumpAge[animal] + seconds, JUMP_EVERY);
    return (jumpAge[animal] < JUMP_SECONDS) ? JUMP_HEIGHT*fabsf(sinf(2*PI*jumpAge[animal]/JUMP_SECONDS)) : 0;
}

static void UpdateAnimals(float seconds)
{
    for (int i = 0; i < farm.animalCount; i++) {
        const Animal *animal = &farm.animals[i];
        if (animal->stack < 0) {
            animalHopBefore[i] = 0;
            continue;
        }
        Vector2 *shown = &stackShown[animal->stack];
        const Vector2 place = { farm.stacks[animal->stack].x, farm.stacks[animal->stack].y };
        if (ShowHop(shown, place, animal->held ? 0 : animal->hopLeft, animal->hopTime, &animalHopBefore[i], &animalHopFrom[i])) continue;
        if (IsInDraggedStable(i)) {
            *shown = Vector2Add(DraggedCorner(), (Vector2){ (animal->place + 1)*(float)PLOT_WIDTH, 0 });
            continue;
        }
        shown->x = Ease(shown->x, place.x, 18, seconds);
        shown->y = Ease(shown->y, place.y, 18, seconds);
        const float height = JumpHeight(i, seconds);
        if (height > 0) shown->y = place.y - height;
    }
}

// Humans sit on the stack they work on, and hop from one place to the next.
static void UpdateHumans(float seconds)
{
    for (int i = 0; i < farm.humanCount; i++) {
        const Human *human = &farm.humans[i];
        if (human->stack < 0 || human->held) {
            hopBefore[i] = 0;
            continue;
        }
        Vector2 *shown = &stackShown[human->stack];
        Vector2 place = { farm.stacks[human->stack].x, farm.stacks[human->stack].y };
        if (human->on >= 0) {
            place = (human->on == draggedStack && draggedFirst == 0) ? DraggedCorner() : stackShown[human->on];
            place.y += WorkerPlace(&farm.stacks[human->on])*(float)STACK_STEP;
        }
        if (ShowHop(shown, place, human->hopLeft, human->hopTime, &hopBefore[i], &hopFrom[i])) continue;
        const int animal = FarmAnimalOf(&farm, human->on);
        const bool rides = animal >= 0 && farm.animals[animal].hopLeft > 0;
        if (rides || (animal >= 0 && IsInDraggedStable(animal)) || (human->on >= 0 && IsDraggedPlot(human->on))) *shown = place;
        else {
            shown->x = Ease(shown->x, place.x, 25, seconds);
            shown->y = Ease(shown->y, place.y, 25, seconds);
        }
    }
}

static void UpdateBoard(float seconds)
{
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm.stacks[i].count == 0 || StackIsHuman(&farm.stacks[i]) || StackIsAnimal(&farm.stacks[i])) continue;
        if (IsDraggedPlot(i)) {
            stackShown[i] = Vector2Add(DraggedCorner(), (Vector2){ farm.stacks[i].x - farm.stacks[draggedStack].x,
                farm.stacks[i].y - farm.stacks[draggedStack].y });
            continue;
        }
        if (IsDraggedStable(i)) {
            stackShown[i] = DraggedCorner();
            continue;
        }
        stackShown[i].x = Ease(stackShown[i].x, farm.stacks[i].x, 18, seconds);
        stackShown[i].y = Ease(stackShown[i].y, farm.stacks[i].y, 18, seconds);
    }

    UpdateAnimals(seconds);
    UpdateHumans(seconds);      // After the animals, because some ride one

    // The cards that a click would take grow a bit.
    bool selected[MAX_STACKS] = { false };
    const Vector2 mouse = ToBoard(GetMousePosition());
    const int hovered = (dragged == CARD_NONE && !panning && OnBoard(GetMousePosition())) ? StackAt(mouse) : -1;
    if (hovered >= 0) {
        selected[hovered] = true;
        const bool parts = StackSplits(&farm.stacks[hovered]);
        stackGrownFirst[hovered] = parts ? StackedCardAt(hovered, mouse) : 0;
    }
    for (int i = 0; i < MAX_STACKS; i++) stackGrown[i] = Ease(stackGrown[i], selected[i] ? 1 : 0, 20, seconds);

    const int target = DropTarget();
    snapStack = (target >= 0 && CheckDrop(target) == NULL) ? target : -1;
    const bool snaps = snapStack >= 0 && !IsStoring(snapStack);
    if (snaps) {
        const int place = (snapStack == draggedStack) ? draggedFirst
            : IsHumanCard(dragged) ? WorkerPlace(&farm.stacks[snapStack]) : farm.stacks[snapStack].count;
        const Rectangle card = StackedCardRect(&farm.stacks[snapStack], stackShown[snapStack], place);
        snapPlace = (Vector2){ card.x, card.y };
    }
    snapped = Ease(snapped, snaps ? 1 : 0, 25, seconds);
}

// Where the dragged cards are drawn, on their way into the stack they snap to
static Vector2 DraggedShown(void)
{
    return Vector2Lerp(DraggedCorner(), snapPlace, snapped);
}

// What is left in the place that the dragged cards were pulled out of
static int LeftInStorage(void)
{
    if (storageStack < 0) return FarmStored(&farm, dragged);
    return farm.stacks[storageStack].buildings[storageIndex].stored[CardCrop(dragged)];
}

// "All" means all of that card in the place it was dragged from.
static int DiscardCount(bool all)
{
    if (!all) return draggedAmount;
    return draggedAmount + (draggedFromStorage ? LeftInStorage() : HandCount(dragged));
}

static void SelectSpeed(Speed selected)
{
    speed = selected;
    paused = false;
}

static void PressMarket(int item)
{
    if (item == GOODS_COUNT) {
        static const char *const NOW_SELLS[MARKET_LEVELS] = { "The market now sells carrots, apples and sun.",
            "The market now sells tools, cherry seeds, acorns and flax.", "The market now sells cows and horses." };
        const char *problem = FarmCheckUpgrade(&farm);
        if (FarmUpgrade(&farm)) ShowGoodMessage(NOW_SELLS[farm.marketLevel - 1]);
        else ShowMessage(problem);
        return;
    }
    const Card card = GOODS[item];
    const char *problem = FarmCheckBuy(&farm, card);
    if (!FarmBuy(&farm, card)) {
        ShowMessage((farm.coins < FarmPrice(&farm, card) && MarketLevel(card) <= farm.marketLevel)
            ? TextFormat("This costs %d coins. Discard crops to earn some.", FarmPrice(&farm, card)) : problem);
        return;
    }
    ShowGoodMessage(TextFormat("Bought 1 %s.", TextToLower(CARD_NAMES[card])));
    const int stack = IsAnimalCard(card) ? farm.animals[farm.animalCount - 1].stack : -1;
    if (stack >= 0) {
        ShowGoodMessage((card == CARD_COW) ? "Your cow is in the stable. Give it corn for fertilizer." : "Your horse is in the stable. Put it next to a field.");
        const Vector2 middle = ToBoard(Middle(MarketRect(item)));
        stackShown[stack] = (Vector2){ middle.x - BOARD_CARD_WIDTH/2.0f, middle.y - BOARD_CARD_HEIGHT/2.0f };
    }
    DealHand(Middle(MarketRect(item)), BOARD_SCALE);
}

// While everything is free, a click on a recipe puts what it makes in the middle of the view.
static void PressRecipe(int index)
{
    if (!farm.allFree) return;
    const Card makes = RECIPES[index];
    const char *problem = FarmCheckGetFree(&farm, makes);
    const Vector2 middle = ToBoard(Middle(VIEW));
    const int stack = FarmGetFree(&farm, makes, middle.x - BOARD_CARD_WIDTH/2.0f, middle.y - BOARD_CARD_HEIGHT/2.0f);
    if (stack < 0) {
        ShowMessage(problem);
        return;
    }
    const Vector2 from = ToBoard(Middle(RecipeRect(index)));
    stackShown[stack] = (Vector2){ from.x - BOARD_CARD_WIDTH/2.0f, from.y - BOARD_CARD_HEIGHT/2.0f };
}

// Shows something you got at a place on the board. What comes quickly after each other adds up.
static void ShowPopup(int index, const Event *event, Harvest harvest, int cards)
{
    Popup *popup = &popups[index];
    if (popup->age < POPUP_SECONDS/2) {
        harvest.seeds += popup->harvest.seeds;
        harvest.yield += popup->harvest.yield;
        harvest.wood += popup->harvest.wood;
        cards += popup->cards;
    }
    const Vector2 position = { event->x + BOARD_CARD_WIDTH/2.0f, event->y };
    *popup = (Popup){ position, 0, harvest, cards };
    DealHand(ToScreen((Vector2){ position.x, position.y + BOARD_CARD_HEIGHT/2.0f }), 0.25f);
}

// Lets the cards jump one after the other.
static void ShowFlights(const Event *event)
{
    for (int i = 0; i < event->count && flightCount < FLIGHT_COUNT; i++) {
        float age = 0;      // It goes after the ones that wait at the same place
        const Vector2 from = { event->x + BOARD_CARD_WIDTH/2.0f, event->y + BOARD_CARD_HEIGHT/2.0f };
        for (int j = 0; j < flightCount; j++)
            if (Vector2Distance(flights[j].from, from) < 1) age = fminf(age, flights[j].age - FLIGHT_DELAY);
        flights[flightCount++] = (Flight){ event->card, from,
            { event->toX + BOARD_CARD_WIDTH/2.0f, event->toY + BOARD_CARD_HEIGHT/2.0f }, age };
    }
}

static void UpdateFlights(float seconds)
{
    int left = 0;
    for (int i = 0; i < flightCount; i++) {
        flights[i].age += seconds;
        if (flights[i].age < FLIGHT_SECONDS) flights[left++] = flights[i];
    }
    flightCount = left;
}

// Shows what happened on the farm since the last frame.
static void ReportEvents(void)
{
    for (int i = 0; i < farm.eventCount; i++) {
        const Event *event = &farm.events[i];
        const char *name = TextToLower(CARD_NAMES[event->card]);
        switch (event->type) {
            case EVENT_HARVEST: ShowPopup(event->harvest.crop, event, event->harvest, 0); break;
            case EVENT_WATER: ShowPopup(POPUP_WATER, event, (Harvest){ 0 }, event->count); break;
            case EVENT_FERTILIZER: ShowPopup(POPUP_FERTILIZER, event, (Harvest){ 0 }, event->count); break;
            case EVENT_GOODS: ShowPopup(event->harvest.crop, event, event->harvest, 0); break;
            case EVENT_WEEDS:
                if (event->harvest.yield > 0) ShowPopup(CROP_DANDELION, event, event->harvest, 0);
                else if (event->card != CARD_RABBIT) ShowGoodMessage("Weeds cleared. No dandelion this time.");
                break;
            case EVENT_MADE:
                if (event->card == CARD_HOUSE) ShowGoodMessage("The house is ready, and a new human moved in.");
                else if (event->card == CARD_STRAW_HAT) ShowGoodMessage("The straw hat is ready. Put it on a human.");
                else if (event->card == CARD_CHEF_HAT) ShowGoodMessage("The chef's hat is ready. Put it on a human to get a cook.");
                else if (event->card == CARD_CARPENTER_HAT) ShowGoodMessage("The cap is ready. Put it on a human to get a carpenter.");
                else if (event->card == CARD_MINER_HAT) ShowGoodMessage("The hat is ready. Put it on a human to get a miner.");
                else if (event->card == CARD_HAMMER || event->card == CARD_PICKAXE) ShowGoodMessage(TextFormat("The %s is ready. Give it to a miner.", name));
                else if (event->card == CARD_MASON_HAT) ShowGoodMessage("The hat is ready. Put it on a human to get a mason.");
                else if (event->card == CARD_SMITH_HAT) ShowGoodMessage("The hat is ready. Put it on a human to get a blacksmith.");
                else if (event->card == CARD_SAWMILL) ShowGoodMessage("The sawmill is ready. Put wood in it, then a carpenter.");
                else if (event->card == CARD_QUARRY) ShowGoodMessage("The quarry is ready. Put a human on it to dig up stone.");
                else if (event->card == CARD_BRICKYARD) ShowGoodMessage("The brickyard is ready. Put stone in it, then a mason.");
                else if (event->card == CARD_SMITHY) ShowGoodMessage("The smithy is ready. Put iron, coal and a hoe or axe in it, then a blacksmith.");
                else if (event->card == CARD_BAKERY) ShowGoodMessage("The bakery is ready. Put flour in it, then a cook.");
                else if (event->card == CARD_BUCKET) ShowGoodMessage("The bucket is ready. Put it close to a well.");
                else if (event->card == CARD_MULE) ShowGoodMessage("Your mule is here. Put it next to a field.");
                else if (event->card == CARD_RABBIT) ShowGoodMessage("Your rabbit is here. Give it carrots for fertilizer.");
                else if (event->card == CARD_MILL) ShowGoodMessage("The mill is ready. Put wheat in it, then a human.");
                else if (event->card == CARD_STABLE) ShowGoodMessage("The stable is ready. The market sells cows and horses.");
                else ShowGoodMessage(TextFormat("The %s is ready.", name));
                break;
            case EVENT_WORN: ShowMessage(TextFormat("The %s wore out.", name)); break;
            case EVENT_LOADED:
            case EVENT_UNLOADED: ShowFlights(event); break;
            case EVENT_ATE:
                // Rabbits and cows eat all the time.
                if (event->card == CARD_MULE || event->card == CARD_HORSE) ShowGoodMessage(TextFormat("The %s ate a carrot.", name));
                break;
        }
    }
    farm.eventCount = 0;
}

static void ShowCoins(int earned)
{
    // Quick discards add up in one popup.
    coinPopup.coins = earned + ((coinPopup.age < POPUP_SECONDS/2) ? coinPopup.coins : 0);
    coinPopup.age = 0;
    lastDiscarded = dragged;
    messageLeft = 0;
}

static void DiscardDragged(bool all)
{
    const char *problem = FarmCheckDiscard(&farm, dragged);
    if (problem != NULL) {
        ShowMessage(problem);
        return;
    }
    const int count = DiscardCount(all);
    if (draggedFromStorage && all) draggedAmount += FarmTakeStored(&farm, storageStack, storageIndex, dragged, LeftInStorage());
    const int earned = FarmDiscard(&farm, dragged, count);
    ShowCoins(earned);
}

// Puts the other dragged cards on the stack that took the first one, as far as they fit.
static void StackRest(int target, int played)
{
    for (; played < draggedAmount && FarmCheckStack(&farm, target, dragged) == NULL; played++)
        if (!FarmStackCard(&farm, target, dragged)) break;
}

// Lays the other dragged soil next to the first one, so it is a field right away.
static void PlaceRest(int plot, Vector2 shown)
{
    for (int played = 1; played < draggedAmount && plot >= 0; played++) {
        plot = FarmPlaceCard(&farm, farm.stacks[plot].x + PLOT_WIDTH, farm.stacks[plot].y, CARD_SOIL);
        if (plot >= 0) stackShown[plot] = shown;
    }
}

// Drops cards from the hand, the shop or storage on the board. Returns false if they can't go there.
static bool PlayDragged(void)
{
    const Vector2 shown = DraggedShown();
    const int target = DropTarget();
    if (target >= 0 && draggedFromStorage && target == storageStack) return false;  // Back where they came from

    const char *problem = (target >= 0) ? CheckDrop(target) : FarmCheckHave(&farm, dragged);
    if (problem == NULL && target >= 0) {
        const int human = IsHumanCard(dragged) ? FarmHumanInHand(&farm, dragged, 0) : -1;
        FarmStackCard(&farm, target, dragged);
        if (human >= 0) stackShown[farm.humans[human].stack] = shown;
        StackRest(target, 1);
        return true;
    }
    if (problem == NULL) {
        const Vector2 corner = DraggedCorner();
        float x = corner.x;
        float y = corner.y;
        // Room for all of them, so the pile doesn't move while it grows
        if (dragged != CARD_SOIL) FarmFindRoom(&farm, &x, &y, BOARD_CARD_HEIGHT + (draggedAmount - 1)*(float)STACK_STEP, -1);
        const int placed = FarmPlaceCard(&farm, x, y, dragged);
        if (placed >= 0) {
            stackShown[placed] = shown;
            if (dragged == CARD_SOIL) PlaceRest(placed, shown);
            else StackRest(placed, 1);
            return true;
        }
        problem = "There is no room on the board";
    }
    ShowMessage(problem);
    return false;
}

// Dropping cards on the box that shows what is stored puts them in any building with room.
static Card StorageAt(Vector2 point)
{
    for (int i = 0; i < BUILDING_COUNT; i++)
        if (FarmCapacity(&farm, BUILDINGS[i]) > 0 && CheckCollisionPointRec(point, StorageRect(BUILDINGS[i]))) return BUILDINGS[i];
    return CARD_NONE;
}

static void StoreDragged(Card building)
{
    int stored = 0;
    if (draggedStack < 0) stored = FarmStore(&farm, -1, 0, dragged, (StorageBuilding(dragged) == building) ? draggedAmount : 0);
    else if (StackIsPile(&farm.stacks[draggedStack]))
        for (int i = 0; i < MAX_STACKS; i++)
            if (StackIsBuildings(&farm.stacks[i])) stored += FarmRestackCards(&farm, draggedStack, draggedFirst, i);
    if (stored > 0) return;
    if (StorageBuilding(dragged) == building) ShowMessage(TextFormat("There is no room in your %ss", TextToLower(CARD_NAMES[building])));
    else ShowMessage((building == CARD_SEED_VAULT) ? "A seed vault only takes seeds" : "A warehouse only takes crops");
}

// Moves cards that were on the board already. If they can't go there, they slide back.
static void MoveDragged(void)
{
    const Vector2 shown = DraggedShown();
    const int target = DropTarget();
    if (target >= 0) {
        const char *problem = CheckDrop(target);
        if (problem != NULL) ShowMessage(problem);
        else FarmRestackCards(&farm, draggedStack, draggedFirst, target);
        if (draggedFirst == 0) stackShown[draggedStack] = shown;
        return;
    }
    const Vector2 corner = DraggedCorner();
    if (draggedPlots[draggedStack]) {
        if (!FarmMovePlots(&farm, draggedPlots, draggedStack, corner.x, corner.y)) ShowMessage("There is no room on the board");
        return;
    }
    const int moved = FarmMoveCards(&farm, draggedStack, draggedFirst, corner.x, corner.y);
    if (moved >= 0) stackShown[moved] = shown;
    else ShowMessage("There is no room on the board");
}

// Empty soil goes back into the hand, but only if all of it can.
static void TakeDraggedPlots(void)
{
    for (int i = 0; i < MAX_STACKS; i++) {
        if (!draggedPlots[i] || FarmCheckTake(&farm, i) == NULL) continue;
        ShowMessage(FarmCheckTake(&farm, i));
        return;
    }
    for (int i = 0; i < MAX_STACKS; i++) if (draggedPlots[i]) FarmTakeCards(&farm, i, 0);
}

static void DropFromBoard(Vector2 mouse)
{
    if (OnBoard(mouse)) {
        MoveDragged();
        return;
    }
    if (draggedFirst == 0) stackShown[draggedStack] = DraggedShown();
    if (OverHand(mouse) && draggedPlots[draggedStack]) TakeDraggedPlots();
    else if (OverHand(mouse)) {
        const char *problem = FarmCheckTake(&farm, draggedStack);
        if (!FarmTakeCards(&farm, draggedStack, draggedFirst)) ShowMessage(problem);
    } else if (CheckCollisionPointRec(mouse, DiscardRect())) {
        const int earned = FarmDiscardCards(&farm, draggedStack, draggedFirst);
        if (earned > 0) ShowCoins(earned);
        else ShowMessage("Only seeds and crops give coins");
    } else if (StorageAt(mouse) != CARD_NONE) StoreDragged(StorageAt(mouse));
}

static void DropFromHand(Vector2 mouse)
{
    const HandCard pose = draggedPose;
    const Card card = dragged;
    bool played = false;
    bool keep = false;      // In the hand
    const int before = FarmInHand(&farm, card) - draggedAmount;     // Without the dragged ones
    if (OnBoard(mouse)) {
        played = PlayDragged();
    } else if (OverHand(mouse)) {
        keep = true;
        if (hypotf(mouse.x - dragStart.x, mouse.y - dragStart.y) < 8) ShowMessage("Hold the card and drag it onto the board");
    } else if (CheckCollisionPointRec(mouse, DiscardRect())) {
        DiscardDragged(CheckCollisionPointRec(mouse, DiscardHalfRect(true)));
    } else if (StorageAt(mouse) != CARD_NONE) StoreDragged(StorageAt(mouse));
    else ShowMessage("Drop cards on the board");

    // What you pulled out and didn't use goes back into storage.
    if (draggedFromStorage && !keep) FarmStore(&farm, storageStack, storageIndex, card, FarmInHand(&farm, card) - before);
    dragged = CARD_NONE;
    draggedFromStorage = false;
    // Cards that weren't played slide back from where they were let go.
    if (played) DealHandFromBelow();
    else DealHand(pose.position, pose.scale);
}

static void DropDragged(Vector2 mouse)
{
    if (draggedStack < 0) {
        DropFromHand(mouse);
        return;
    }
    const HandCard pose = draggedPose;
    DropFromBoard(mouse);
    for (int i = 0; i < farm.humanCount; i++) farm.humans[i].held = false;
    for (int i = 0; i < farm.animalCount; i++) farm.animals[i].held = false;
    dragged = CARD_NONE;
    draggedStack = -1;
    DealHand(pose.position, pose.scale);
}

// Keeps the view on the board.
static void LimitCamera(void)
{
    const float width = VIEW.width/camera.zoom;
    const float height = VIEW.height/camera.zoom;
    camera.offset = (Vector2){ VIEW.x, VIEW.y };
    camera.target.x = (width >= BOARD_WIDTH) ? (BOARD_WIDTH - width)/2 : Clamp(camera.target.x, 0, BOARD_WIDTH - width);
    camera.target.y = (height >= BOARD_HEIGHT) ? (BOARD_HEIGHT - height)/2 : Clamp(camera.target.y, 0, BOARD_HEIGHT - height);
}

static void ResetCamera(void)
{
    camera = (Camera2D){ .zoom = 1 };
    camera.target = (Vector2){ (BOARD_WIDTH - VIEW.width)/2, (BOARD_HEIGHT - VIEW.height)/2 };
    zoomWanted = 1;
    panning = false;
    LimitCamera();
}

// The wheel zooms towards the pointer. Dragging empty grass moves the view, and so does a card that you hold at the edge.
static void MoveCamera(float seconds)
{
    const Vector2 mouse = GetMousePosition();
    const float least = fminf(VIEW.width/BOARD_WIDTH, VIEW.height/BOARD_HEIGHT);
    const float wheel = GetMouseWheelMove();
    if (wheel != 0 && OnBoard(mouse)) {
        // A trackpad sends many small steps, and some mice send big ones.
        zoomWanted = Clamp(zoomWanted*powf(ZOOM_STEP, Clamp(wheel, -2, 2)), least, MOST_ZOOM);
        zoomAt = mouse;
    }
    if (camera.zoom != zoomWanted) {
        const Vector2 place = ToBoard(zoomAt);
        const float before = camera.zoom;
        camera.zoom = Ease(camera.zoom, zoomWanted, 16, seconds);
        if (fabsf(camera.zoom - zoomWanted) < 0.002f) camera.zoom = zoomWanted;
        camera.target = Vector2Add(camera.target, Vector2Subtract(place, ToBoard(zoomAt)));
        if (draggedStack >= 0) dragOffset = Vector2Scale(dragOffset, camera.zoom/before);
    }

    const bool pressed = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (!pressed) panning = false;
    if (panning) camera.target = Vector2Subtract(camera.target, Vector2Scale(GetMouseDelta(), 1/camera.zoom));

    // Not on the way in from the hand or the market, so the card has to be inside first.
    const Rectangle inside = { VIEW.x + PAN_EDGE, VIEW.y + PAN_EDGE, VIEW.width - 2*PAN_EDGE, VIEW.height - 2*PAN_EDGE };
    if (dragged == CARD_NONE) pastEdge = false;
    else if (CheckCollisionPointRec(mouse, inside)) pastEdge = true;
    else if (pastEdge && OnBoard(mouse)) {
        const float pan = PAN_SPEED*seconds/camera.zoom;
        if (mouse.x < VIEW.x + PAN_EDGE) camera.target.x -= pan;
        if (mouse.x > VIEW.x + VIEW.width - PAN_EDGE) camera.target.x += pan;
        if (mouse.y < VIEW.y + PAN_EDGE) camera.target.y -= pan;
        if (mouse.y > VIEW.y + VIEW.height - PAN_EDGE) camera.target.y += pan;
    }
    LimitCamera();
}

// Did the pointer turn back along one direction? far and way are kept between frames.
static bool TurnsBack(float position, float *far, float *way)
{
    const float step = position - *far;
    if (*way*step > 0) *far = position;
    if (*way*step >= 0 && *way != 0) return false;
    if (fabsf(step) < SHAKE_DISTANCE) return false;
    const bool turns = *way != 0;
    *way = (step > 0) ? 1 : -1;
    *far = position;
    return turns;
}

// How often was the dragged card shaken now? 1 is a few quick turns, sideways or up and down, and 2 is twice as many
// without a rest. It returns 0 in between.
static int Shaken(Vector2 mouse, float seconds)
{
    shakeAge += seconds;
    if (shakeAge > SHAKE_SECONDS) shakeTurns = 0;
    const bool sideways = TurnsBack(mouse.x, &shakeFar.x, &shakeWay.x);
    const bool upright = TurnsBack(mouse.y, &shakeFar.y, &shakeWay.y);
    if (!sideways && !upright) return 0;
    shakeAge = 0;
    if (++shakeTurns%SHAKE_TURNS != 0) return 0;
    const int shakes = shakeTurns/SHAKE_TURNS;
    if (shakes == 2) shakeTurns = 0;
    return shakes;
}

static bool HoldsTool(const Human *human)
{
    for (int tool = 0; tool < TOOL_COUNT; tool++) if (human->tools[tool] > 0) return true;
    return false;
}

// Shaking a human, an animal or a bucket makes it drop what it carries. A human who is shaken on drops the tools too.
static void ShakeDragged(Vector2 mouse, float seconds)
{
    if (dragged == CARD_NONE || draggedStack < 0 || !(IsHumanCard(dragged) || IsAnimalCard(dragged) || dragged == CARD_BUCKET)) return;
    const int shakes = Shaken(mouse, seconds);
    if (shakes == 0 || !OnBoard(mouse)) return;
    bool taken[MAX_STACKS];
    for (int i = 0; i < MAX_STACKS; i++) taken[i] = farm.stacks[i].count > 0;
    const Vector2 corner = DraggedCorner();
    int count = FarmDropCarried(&farm, draggedStack, draggedFirst, corner.x, corner.y);
    const int tools = (shakes == 2) ? FarmDropTools(&farm, draggedStack, corner.x, corner.y) : 0;
    const int human = FarmHumanOf(&farm, draggedStack);
    const char *more = (human >= 0 && HoldsTool(&farm.humans[human])) ? " Shake on for the tools." : "";
    if (count + tools == 0) {
        if (more[0] != 0) ShowGoodMessage("Shake on to drop the tools.");
        return;
    }
    for (int i = 0; i < MAX_STACKS; i++) {
        if (taken[i] || farm.stacks[i].count == 0) continue;
        shakenOff[i] = true;
        stackShown[i] = corner;
    }
    count += tools;
    ShowGoodMessage(TextFormat("The %s dropped %d card%s.%s", TextToLower(CARD_NAMES[dragged]), count, (count == 1) ? "" : "s", more));
}

static void HandleInput(void)
{
    const Vector2 mouse = GetMousePosition();
    const bool onBoard = OnBoard(mouse);
    const int stack = onBoard ? StackAt(ToBoard(mouse)) : -1;
    // A pile disappears if a human makes something of it while you drag it.
    if (draggedStack >= 0 && farm.stacks[draggedStack].count == 0) {
        dragged = CARD_NONE;
        draggedStack = -1;
    }
    hoveredCard = (dragged == CARD_NONE) ? HandCardAt(mouse) : -1;

    if (IsKeyPressed(KEY_SPACE)) paused = !paused;
    if (IsKeyPressed(KEY_ONE)) SelectSpeed(SPEED_NORMAL);
    if (IsKeyPressed(KEY_TWO)) SelectSpeed(SPEED_FAST);
    if (IsKeyPressed(KEY_THREE)) SelectSpeed(SPEED_SUPER);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (stack >= 0) {
            const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (shift && StackIsBuildings(&farm.stacks[stack])) DragFromBuilding(stack, mouse);
            else DragFromBoard(stack, mouse);
        } else if (onBoard) panning = true;

        if (CheckCollisionPointRec(mouse, SpeedButtonRect(0))) paused = !paused;
        for (int i = 0; i < SPEED_COUNT; i++)
            if (CheckCollisionPointRec(mouse, SpeedButtonRect(i + 1))) SelectSpeed(i);

        if (hoveredCard >= 0) DragFromHand(hoveredCard, mouse);
        else {
            for (int i = 0; i <= GOODS_COUNT; i++) if (CheckCollisionPointRec(mouse, MarketRect(i))) PressMarket(i);
            if (RecipeAt(mouse) >= 0) PressRecipe(RecipeAt(mouse));
            if (CheckCollisionPointRec(mouse, RecipePageRect())) recipePage = !recipePage;
            DragFromBoxes(mouse);
        }
    }

    if (onBoard && (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) panning = true;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && dragged != CARD_NONE) DropDragged(mouse);
}

// ---------------------------------------------------------------- Pictures

static void DrawTextCentered(const char *text, float centerX, float y, int size, Color color)
{
    DrawText(text, (int)centerX - MeasureText(text, size)/2, (int)y, size, color);
}

// Draws an icon around its middle. size is the length of its sides, with the empty space around the picture.
// The icons are pixel art, so they are sharpest at 32, 64 or 128. Seeds and coins also are at 16.
static void DrawIcon(Sprite sprite, float x, float y, float size)
{
    DrawSprite(sprite, (Rectangle){ roundf(x - size/2), roundf(y - size/2), size, size });
}

// Draws a plant or crop standing on (x, bottom). size is that of the icon.
// In its 128 pixel picture it stands 8 above the lower edge.
static void DrawStanding(Sprite sprite, float x, float bottom, float size)
{
    DrawIcon(sprite, x, bottom - size*56/128, size);
}

// growth is 0 to 1
static void DrawCrop(Crop crop, float x, float bottom, float size, float growth)
{
    int stage = (growth >= 1) ? CROP_STAGES - 1 : (int)(growth*(CROP_STAGES - 1));
    if (stage < 0) stage = 0;
    DrawStanding((Sprite)(SPRITE_WHEAT_STAGES + (int)crop*CROP_STAGES + stage), x, bottom, size);
}

// Draws a harvested crop in the same place as DrawCrop.
static void DrawProduce(Crop crop, float x, float bottom, float size)
{
    DrawStanding((Sprite)(SPRITE_WHEAT + (int)crop), x, bottom, size);
}

static void DrawSeed(Crop crop, float x, float y, float size)
{
    DrawIcon((Sprite)(SPRITE_WHEAT_SEED + (int)crop), x, y, size);
}

static Sprite AnimalSprite(Card animal)
{
    switch (animal) {
        case CARD_MULE: return SPRITE_MULE;
        case CARD_COW: return SPRITE_COW;
        case CARD_HORSE: return SPRITE_HORSE;
        default: return SPRITE_RABBIT;
    }
}

static void DrawCoin(float x, float y, float size)
{
    DrawIcon(SPRITE_COIN, x, y, size);
}

// built is 0 to 1
static void DrawBuilding(Card building, float x, float y, float size, float built)
{
    const Sprite finished = (building == CARD_SEED_VAULT) ? SPRITE_SEED_VAULT : SPRITE_WAREHOUSE;
    DrawIcon((built < 1) ? (Sprite)(finished + 1) : finished, x, y, size);
}

// ---------------------------------------------------------------- Board

static void DrawPopups(void)
{
    for (int i = 0; i < POPUP_COUNT; i++) {
        const Popup *popup = &popups[i];
        if (popup->harvest.seeds + popup->harvest.yield + popup->cards == 0 || popup->age >= POPUP_SECONDS) continue;

        const float alpha = 1 - popup->age/POPUP_SECONDS;
        const Crop crop = popup->harvest.crop;
        const char *text = TextFormat("+%d %s", popup->harvest.yield, (popup->harvest.yield == 1) ? CROP_NAMES[crop] : MANY_CROPS[crop]);
        if (popup->cards > 0) text = TextFormat("+%d %s", popup->cards, (i == POPUP_WATER) ? "water" : "fertilizer");
        if (popup->harvest.seeds > 0)
            text = TextFormat("%s  +%d %s%s", text, popup->harvest.seeds, (crop == CROP_WOOD) ? "acorn" : "seed", (popup->harvest.seeds == 1) ? "" : "s");
        if (popup->harvest.wood > 0) text = TextFormat("%s  +%d wood", text, popup->harvest.wood);
        const float width = MeasureText(text, 20) + 16.0f;
        const Vector2 place = ToScreen(popup->position);
        const float x = Clamp(place.x, VIEW.x + width/2, VIEW.x + VIEW.width - width/2);
        const float y = Clamp(place.y - 14 - popup->age*24, 6, VIEW.y + VIEW.height - 28) + ((popup->harvest.yield > 0) ? i*4 : 0);
        DrawRectangleRounded((Rectangle){ x - width/2, y - 4, width, 28 }, 0.4f, 6, Fade(INK, 0.85f*alpha));
        DrawTextCentered(text, x, y, 20, Fade(PAPER, alpha));
    }
}

// ---------------------------------------------------------------- Cards and controls

// Draws what is on a card around (x, y). size is that of its icon.
static void DrawCardPicture(Card card, float x, float y, float size)
{
    switch (card) {
        case CARD_SOIL: DrawIcon(SPRITE_SOIL, x, y, size); break;
        case CARD_WATER: DrawIcon(SPRITE_WATER, x, y, size); break;
        case CARD_SUN: DrawIcon(SPRITE_SUN, x, y, size); break;
        case CARD_FERTILIZER: DrawIcon(SPRITE_FERTILIZER, x, y, size); break;
        case CARD_HOE:
        case CARD_AXE:
        case CARD_HAMMER:
        case CARD_PICKAXE:
        case CARD_IRON_HOE:
        case CARD_IRON_AXE: DrawIcon((Sprite)(SPRITE_HOE + (card - CARD_HOE)), x, y, size); break;
        case CARD_STRAW_HAT: DrawIcon(SPRITE_STRAW_HAT, x, y, size); break;
        case CARD_CHEF_HAT:
        case CARD_CARPENTER_HAT:
        case CARD_MINER_HAT:
        case CARD_MASON_HAT:
        case CARD_SMITH_HAT: DrawIcon((Sprite)(SPRITE_STRAW_HAT + (card - CARD_STRAW_HAT)), x, y, size); break;
        case CARD_COOK:
        case CARD_CARPENTER:
        case CARD_MINER:
        case CARD_MASON:
        case CARD_BLACKSMITH: DrawIcon((Sprite)(SPRITE_HUMAN + (card - CARD_HUMAN)), x, y, size); break;
        case CARD_BAKERY:
        case CARD_SAWMILL:
        case CARD_QUARRY:
        case CARD_BRICKYARD:
        case CARD_SMITHY: DrawIcon((Sprite)(SPRITE_BAKERY + (card - CARD_BAKERY)), x, y, size); break;
        case CARD_HUMAN: DrawIcon(SPRITE_HUMAN, x, y, size); break;
        case CARD_FARMER: DrawIcon(SPRITE_FARMER, x, y, size); break;
        case CARD_MULE:
        case CARD_RABBIT:
        case CARD_COW:
        case CARD_HORSE: DrawIcon(AnimalSprite(card), x, y, size); break;
        case CARD_WELL: DrawIcon(SPRITE_WELL, x, y, size); break;
        case CARD_BUCKET: DrawIcon(SPRITE_BUCKET, x, y, size); break;
        case CARD_HOUSE: DrawIcon(SPRITE_HOUSE, x, y, size); break;
        case CARD_MILL: DrawIcon(SPRITE_MILL, x, y, size); break;
        case CARD_STABLE: DrawIcon(SPRITE_STABLE, x, y, size); break;
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_CARROT_SEED:
        case CARD_APPLE_SEED:
        case CARD_CHERRY_SEED:
        case CARD_ACORN:
        case CARD_FLAX_SEED:
            DrawCrop(CardCrop(card), x - size/16, y + size*7/16, size, 1);
            DrawSeed(CardCrop(card), x + size*9/32, y + size*11/32, size/4);
            DrawSeed(CardCrop(card), x + size*13/32, y + size*5/32, size/4);
            break;
        case CARD_WHEAT:
        case CARD_CORN:
        case CARD_CARROT:
        case CARD_APPLE:
        case CARD_CHERRY:
        case CARD_WOOD:
        case CARD_FIBER:
        case CARD_DANDELION:
        case CARD_BREAD:
        case CARD_CLOTH:
        case CARD_BOARD:
        case CARD_STONE:
        case CARD_BRICK:
        case CARD_COAL:
        case CARD_JEWEL:
        case CARD_IRON:
        case CARD_FLOUR: DrawProduce(CardCrop(card), x, y + size*7/16, size); break;
        case CARD_WAREHOUSE:
        case CARD_SEED_VAULT: DrawBuilding(card, x, y, size, 1); break;
        default: break;
    }
}

static const char *CardNote(Card card)
{
    if (card == CARD_SUN) return TextFormat("%gx, %g crop%s", SettingGet(SET_SUN_BOOST), SettingGet(SET_SUN_CROPS),
        (SettingGet(SET_SUN_CROPS) == 1) ? "" : "s");
    if (card == CARD_FERTILIZER) return TextFormat("+%g crop%s", SettingGet(SET_FERTILIZER_CROPS), (SettingGet(SET_FERTILIZER_CROPS) == 1) ? "" : "s");
    if (IsToolCard(card)) return TextFormat("%d %s", ToolCardUses(card), (CardTool(card) == TOOL_HOE) ? "weeds" : (CardTool(card) == TOOL_AXE) ? "trees" : "digs");
    if (IsHatCard(card)) return "For a human";
    if (IsHumanCard(card)) return "";       // The tools are there
    if (IsAnimalCard(card)) return (FarmAnimalInHand(&farm, card, 0) >= 0 && AnimalIsHungry(&farm.animals[FarmAnimalInHand(&farm, card, 0)])) ? "Hungry" : (card == CARD_COW) ? "Eats corn" : "Eats carrots";
    if (IsCropCard(card)) return TextFormat("%d coin%s", CardCoins(card), (CardCoins(card) == 1) ? "" : "s");
    if (IsSeedCard(card))
        return TextFormat("Ripe in %gs", SettingGet(CropSetting(CardCrop(card), SET_WHEAT_GROW_TIME)));
    return TextFormat("Takes %gs", CardApplyTime(card));
}

// A pile with these crops and a human on it becomes this.
static void DrawRecipe(int index)
{
    const Rectangle area = RecipeRect(index);
    const Card makes = RECIPES[index];
    DrawRectangleRounded(area, 0.12f, 6, ColorBrightness(PANEL, 0.35f));
    DrawRectangleRoundedLinesEx(area, 0.12f, 6, 2, CheckCollisionPointRec(GetMousePosition(), area) ? SUN : INK_SOFT);
    DrawTextCentered(CARD_NAMES[makes], area.x + area.width/2, area.y + 3, 10, INK);
    DrawCardPicture(makes, area.x + 20, area.y + 27, 32);

    if (farm.allFree) {
        DrawTextCentered("Free", area.x + 54, area.y + 23, 10, INK);
        return;
    }
    int kinds = 0;
    for (int crop = 0; crop < CROP_COUNT; crop++) kinds += RecipeNeeds(makes, crop) > 0;
    float y = area.y + ((kinds > 1) ? 20 : 27);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        const int count = RecipeNeeds(makes, crop);
        if (count == 0) continue;
        DrawText(TextFormat("%d", count), (int)area.x + 50 - MeasureText(TextFormat("%d", count), 10), (int)y - 4, 10, (farm.crops[crop] < count) ? BAD : INK);
        DrawProduce(crop, area.x + 60, y + 7, 16);
        y += 15;
    }
}

static void DrawStorage(Card building)
{
    const Rectangle area = StorageRect(building);
    const bool vault = building == CARD_SEED_VAULT;
    const int capacity = FarmCapacity(&farm, building);
    if (capacity == 0) {
        DrawRectangleRoundedLinesEx(area, 0.1f, 8, 2, Fade(INK_SOFT, 0.5f));
        DrawTextCentered(vault ? "No seed vault" : "No warehouse", area.x + area.width/2, area.y + area.height/2 - 5, 10, INK_SOFT);
        return;
    }
    DrawRectangleRounded(area, 0.1f, 8, ColorBrightness(PANEL, -0.12f));
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, INK_SOFT);
    int total = 0;
    for (int crop = 0; crop < StoredKinds(building); crop++) {
        const Rectangle part = StoredRect(building, crop);
        const int count = FarmStored(&farm, StoredCard(building, crop));
        const bool lifted = count > 0 && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), part);
        const float centerX = part.x + part.width/2;
        const float bottom = part.y + (lifted ? 28 : 32);
        total += count;
        if (vault) DrawSeed(crop, centerX, bottom - 14, 32);
        else DrawProduce(crop, centerX, bottom - 13, 20);
        DrawTextCentered(TextFormat("%d", count), centerX, part.y + (vault ? 34 : 19), 10, (count > 0) ? INK : INK_SOFT);
    }
    if (dragged != CARD_NONE && StorageBuilding(dragged) == building && CheckCollisionPointRec(GetMousePosition(), area))
        DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, SUN);
    DrawTextCentered(TextFormat("%s %d/%d", vault ? "Seeds" : "Crops", total, capacity), area.x + area.width/2, area.y + 7, 10, INK);
}

static Color CardEdge(Card card)
{
    static const Color CROP_EDGES[CROP_COUNT] = { WHEAT, LEAF, CARROT, APPLE, CHERRY, WOOD, FLAX, WEED, FLOUR, BREAD, CLOTH, BOARDS, STONE, BRICK, COAL, JEWEL, IRON };
    if (IsSeedCard(card) || IsCropCard(card)) return CROP_EDGES[CardCrop(card)];
    switch (card) {
        case CARD_SOIL: return SOIL;
        case CARD_WATER: return WATER;
        case CARD_SUN: return SUN;
        case CARD_FERTILIZER: return FERTILIZER;
        case CARD_STRAW_HAT:
        case CARD_FARMER: return (Color){ 214, 160, 48, 255 };
        case CARD_CARPENTER_HAT:
        case CARD_CARPENTER: return (Color){ 86, 140, 78, 255 };
        case CARD_MINER_HAT:
        case CARD_MINER: return (Color){ 226, 160, 40, 255 };
        case CARD_MASON_HAT:
        case CARD_MASON: return BRICK;
        case CARD_SMITH_HAT:
        case CARD_BLACKSMITH: return (Color){ 128, 80, 50, 255 };
        case CARD_IRON_HOE:
        case CARD_IRON_AXE: return IRON;
        case CARD_CHEF_HAT:
        case CARD_COOK: return (Color){ 148, 160, 182, 255 };
        case CARD_HUMAN: return (Color){ 200, 80, 60, 255 };
        case CARD_MULE: return (Color){ 134, 98, 70, 255 };
        case CARD_RABBIT: return (Color){ 214, 150, 150, 255 };
        case CARD_COW: return (Color){ 232, 160, 160, 255 };
        case CARD_HORSE: return (Color){ 176, 98, 46, 255 };
        case CARD_HOE:
        case CARD_HAMMER:
        case CARD_PICKAXE:
        case CARD_AXE: return (Color){ 110, 126, 142, 255 };
        default: return INK_SOFT;
    }
}

static Color CardPaper(Card card)
{
    if (IsSeedCard(card)) return (Color){ 226, 238, 200, 255 };
    if (IsCropCard(card)) return (Color){ 255, 233, 184, 255 };
    return PAPER;
}

static Sprite CardSprite(Card card, bool small)
{
    const int kind = IsSeedCard(card) ? 1 : IsCropCard(card) ? 2 : 0;
    return (Sprite)((small ? SPRITE_SMALL_CARD_BASIC : SPRITE_CARD_BASIC) + kind);
}

static Color RibbonColor(Card card)
{
    if (card == CARD_WAREHOUSE) return (Color){ 178, 74, 52, 255 };
    if (card == CARD_SEED_VAULT) return (Color){ 96, 108, 122, 255 };
    if (card == CARD_WELL) return (Color){ 70, 118, 168, 255 };
    if (card == CARD_BUCKET) return (Color){ 142, 90, 50, 255 };
    if (card == CARD_HOUSE) return (Color){ 78, 104, 150, 255 };
    if (card == CARD_MILL) return (Color){ 160, 82, 62, 255 };
    if (card == CARD_SAWMILL) return (Color){ 98, 104, 160, 255 };
    if (card == CARD_QUARRY) return (Color){ 112, 118, 132, 255 };
    if (card == CARD_BRICKYARD) return (Color){ 150, 68, 52, 255 };
    if (card == CARD_SMITHY) return (Color){ 78, 76, 88, 255 };
    if (card == CARD_BAKERY) return (Color){ 196, 104, 40, 255 };
    if (card == CARD_STABLE) return (Color){ 72, 112, 47, 255 };
    if (IsSeedCard(card) || IsCropCard(card)) return ColorLerp(CardEdge(card), CardPaper(card), 0.45f);
    return CardEdge(card);
}

// The part of a card that peeks out of a stack. done is 0 to 1 while the card is being applied.
static void DrawRibbon(Rectangle card, Card type, float done, const char *label)
{
    const Color color = RibbonColor(type);
    const Rectangle ribbon = { card.x + 2, card.y + 2, card.width - 4, STACK_STEP - 2 };
    DrawRectangleRounded(ribbon, 0.4f, 4, (done < 1) ? ColorLerp(color, PAPER, 0.65f) : color);
    if (done > 0 && done < 1) DrawRectangleRec((Rectangle){ ribbon.x + 2, ribbon.y, (ribbon.width - 4)*done, ribbon.height }, color);
    const bool dark = done >= 1 && (type == CARD_SOIL || type == CARD_WATER || type == CARD_HUMAN || type == CARD_MULE || type == CARD_HORSE || (type >= CARD_CARPENTER && type <= CARD_BLACKSMITH) || type == CARD_CARPENTER_HAT || type == CARD_MASON_HAT || type == CARD_SMITH_HAT || IsToolCard(type) || IsBuildingCard(type) || IsSiteCard(type));
    DrawTextCentered(label, card.x + card.width/2, card.y + 3, 10, dark ? WHITE : INK);
}

// What the front card of a plot shows: the soil and what grows on it
static void DrawPlotPicture(const Stack *stack, Rectangle area)
{
    const Card seed = StackSeed(stack);
    const float centerX = area.x + area.width/2;
    const float bottom = area.y + area.height;
    bool wet = false;
    bool planted = false;
    for (int i = 0; i < stack->applied; i++) {
        wet |= stack->cards[i] == CARD_WATER;
        planted |= IsSeedCard(stack->cards[i]);
    }

    DrawSprite((stack->sunCrops > 0) ? SPRITE_SKY_SUNNY : SPRITE_SKY, area);
    if (stack->sunCrops > 0) DrawIcon(SPRITE_SUN, area.x + area.width - 11, area.y + 11, 16);
    if (stack->fertilized) DrawIcon(SPRITE_FERTILIZER, area.x + 11, area.y + 11, 16);
    if (stack->applied > 0) DrawSprite(wet ? SPRITE_GROUND_WET : SPRITE_GROUND_DRY, (Rectangle){ area.x, bottom - 22, area.width, 22 });
    if (StackHasWeeds(stack)) DrawStanding(SPRITE_WEEDS, centerX, bottom - 10, 64);
    if (!planted) return;
    if (stack->growth <= 0) for (int i = -1; i <= 1; i++) DrawSeed(CardCrop(seed), centerX + i*14, bottom - 12, 16);
    else {
        DrawCrop(CardCrop(seed), centerX, bottom - 10, 64, stack->growth);
        if (stack->growth >= 1) return;
        const Rectangle bar = { area.x + 4, bottom - 7, area.width - 8, 4 };
        DrawRectangleRec(bar, Fade(BLACK, 0.45f));
        DrawRectangleRec((Rectangle){ bar.x, bar.y, bar.width*stack->growth, bar.height }, (Color){ 150, 220, 90, 255 });
    }
}

// What the front card of a building shows: the building and how much it has of each crop
static void DrawBuildingPicture(const Stack *stack, int index, Rectangle card)
{
    const Card building = stack->cards[index];
    const float centerX = card.x + card.width/2;
    if (BuildingStored(stack, index) == 0) {
        DrawBuilding(building, centerX, card.y + 50, 64, 1);
        return;
    }
    if (KindsInside(&stack->buildings[index]) <= STORED_COLUMNS) DrawBuilding(building, centerX, card.y + 35, 32, 1);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        const int count = stack->buildings[index].stored[crop];
        if (count == 0) continue;
        const Rectangle column = StoredColumn(card, &stack->buildings[index], crop);
        const float x = column.x + column.width/2;
        if (building == CARD_SEED_VAULT) DrawSeed(crop, x, column.y + 14, 16);
        else DrawProduce(crop, x, column.y + ((column.height < 30) ? 16 : 22), 16);
        DrawTextCentered(TextFormat("%d", count), x, column.y + ((column.height < 30) ? 16 : 24), 10, INK);
    }
}

// What the card of a workshop or stable shows: the building, and what is in it
static void DrawSitePicture(const Stack *stack, Rectangle card)
{
    const Card site = stack->cards[0];
    Card cards[4] = { CARD_CORN, CARD_CARROT };
    int count = 1;
    if (site == CARD_MILL) cards[0] = CARD_WHEAT;
    else if (site == CARD_BAKERY) cards[0] = CARD_FLOUR;
    else if (site == CARD_SAWMILL) cards[0] = CARD_WOOD;
    else if (site == CARD_BRICKYARD) cards[0] = CARD_STONE;
    else if (site == CARD_SMITHY) {
        cards[0] = CARD_IRON;
        cards[1] = CARD_COAL;
        cards[2] = CARD_HOE;
        cards[3] = CARD_AXE;
        count = 4;
    } else count = 2;
    // Four kinds take two rows, with a smaller building above them.
    const bool rows = count > 2;
    DrawCardPicture(site, card.x + card.width/2, card.y + (rows ? 35 : 42), rows ? 40 : 64);
    for (int i = 0; i < count; i++) {
        const int stored = FarmSiteHolds(stack, cards[i]);
        const int columns = rows ? 2 : count;
        const float x = card.x + card.width*(2*(i%columns) + 1)/(2*columns);
        const float y = card.y + ((rows && i < 2) ? 65 : 82);
        DrawCardPicture(cards[i], x - 7, y, 16);
        DrawText(TextFormat("%d", stored), (int)x + 3, (int)y - 4, 10, (stored > 0) ? INK : INK_SOFT);
    }
}

// The tools a human holds, in a row around x
static void DrawToolSlots(const Human *human, float x, float y, float size)
{
    const int slots = HumanToolSlots(human);
    int tool = 0;
    for (int slot = 0; slot < slots; slot++) {
        // The tools he has go first, then the empty places.
        while (tool < TOOL_COUNT && human->tools[tool] <= 0) tool++;
        const Rectangle area = { x + (slot - slots/2.0f)*(size + 2) + 1, y, size, size };
        const bool holds = tool < TOOL_COUNT;
        DrawRectangleRec(area, holds ? PAPER : Fade(PAPER, 0.7f));
        DrawRectangleLinesEx(area, 1, holds ? INK : INK_SOFT);
        if (!holds) continue;
        const bool iron = human->iron[tool] > 0;
        DrawIcon((Sprite)((iron ? SPRITE_IRON_HOE : SPRITE_HOE) + tool), area.x + size/2, area.y + size/2 - 1, size - 2);
        const float left = fminf(human->tools[tool]/(float)(iron ? ToolCardUses(CARD_IRON_HOE) : ToolUses((Tool)tool)), 1);
        DrawRectangleRec((Rectangle){ area.x + 1, area.y + size - 3, (size - 2)*left, 2 }, LEAF);
        tool++;
    }
}

// Whose card this is: one on the board, or one that comes from the hand
static const Human *ShownHuman(const Stack *stack)
{
    for (int i = 0; i < farm.humanCount; i++)
        if (farm.humans[i].stack >= 0 && stack == &farm.stacks[farm.humans[i].stack]) return &farm.humans[i];
    const int human = FarmHumanInHand(&farm, stack->cards[0], 0);
    return &farm.humans[(human < 0) ? 0 : human];
}

static Sprite HumanSprite(const Human *human)
{
    return (Sprite)(SPRITE_HUMAN + (human->job - CARD_HUMAN));
}

// What the card of a human shows: what he makes, what he carries and his tools
static void DrawHumanPicture(const Human *human, Rectangle card)
{
    const float centerX = card.x + card.width/2;
    const int animal = FarmAnimalOf(&farm, human->on);
    if (animal >= 0 && IsCarrier(&farm.animals[animal]) && human->hopLeft <= 0) {
        // He hides the card of the mule or horse, so his own shows both.
        DrawIcon(HumanSprite(human), centerX + 5, card.y + 38, 64);
        DrawIcon(AnimalSprite(farm.animals[animal].card), centerX, card.y + 57, 64);
        return;
    }
    DrawIcon(HumanSprite(human), centerX, card.y + 43, 64);
    DrawToolSlots(human, centerX, card.y + 72, 16);

    int seeds = 0;
    Crop crop = CROP_WHEAT;
    for (int i = CROP_PLANTED_COUNT - 1; i >= 0; i--) {
        if (human->carried[CARD_WHEAT_SEED + i] == 0) continue;
        seeds += human->carried[CARD_WHEAT_SEED + i];
        crop = i;
    }
    const int water = human->carried[CARD_WATER];
    if (water > 0) {
        DrawIcon(SPRITE_WATER, card.x + 11, card.y + 44, 16);
        DrawTextCentered(TextFormat("%d", water), card.x + 11, card.y + 53, 10, INK);
    }
    const int fertilizer = human->carried[CARD_FERTILIZER];
    if (fertilizer > 0) {
        DrawIcon(SPRITE_FERTILIZER, card.x + 11, card.y + 23, 16);
        DrawTextCentered(TextFormat("%d", fertilizer), card.x + 11, card.y + 32, 10, INK);
    }
    if (seeds > 0) {
        DrawSeed(crop, card.x + card.width - 11, card.y + 44, 16);
        DrawTextCentered(TextFormat("%d", seeds), card.x + card.width - 11, card.y + 53, 10, INK);
    }

    int crops = 0;
    crop = CROP_WHEAT;
    for (int i = CROP_COUNT - 1; i >= 0; i--) {
        if (human->carried[CropCard(i)] == 0) continue;
        crops += human->carried[CropCard(i)];
        crop = i;
    }
    if (crops > 0) {
        DrawProduce(crop, card.x + card.width - 11, card.y + 31, 16);
        DrawTextCentered(TextFormat("%d", crops), card.x + card.width - 11, card.y + 32, 10, INK);
    }

    const float done = FarmWorkProgress(&farm, (int)(human - farm.humans));
    if (human->on < 0 || done <= 0) return;
    if (IsBuildingCard(human->making)) DrawBuilding(human->making, card.x + 17, card.y + 58, 32, 0);
    else if (human->making != CARD_NONE) DrawCardPicture(human->making, card.x + 17, card.y + 58, 32);
    const Rectangle bar = { card.x + 6, card.y + 65, card.width - 12, 5 };
    DrawRectangleRec(bar, Fade(BLACK, 0.5f));
    DrawRectangleRec((Rectangle){ bar.x, bar.y, bar.width*done, bar.height }, SUN);
}

static const Animal *ShownAnimal(const Stack *stack)
{
    for (int i = 0; i < farm.animalCount; i++)
        if (farm.animals[i].stack >= 0 && stack == &farm.stacks[farm.animals[i].stack]) return &farm.animals[i];
    const int animal = FarmAnimalInHand(&farm, stack->cards[0], 0);
    return &farm.animals[(animal < 0) ? 0 : animal];
}

// What the card of an animal shows: how long its last meal lasts, or that it wants food. A rabbit or cow also
// shows how far it is with the fertilizer.
static void DrawAnimalPicture(const Animal *animal, Rectangle card)
{
    const float centerX = card.x + card.width/2;
    DrawCardPicture(animal->card, centerX, card.y + 46, 64);
    const float food = AnimalFood(animal);
    const Sprite eats = (AnimalEats(animal->card) == CARD_CORN) ? SPRITE_CORN : SPRITE_CARROT;
    DrawIcon(eats, card.x + 11, card.y + 82, 16);
    const Rectangle bar = { card.x + 21, card.y + 80, card.width - 27, 5 };
    DrawRectangleRec(bar, Fade(BLACK, 0.5f));
    DrawRectangleRec((Rectangle){ bar.x, bar.y, bar.width*food, bar.height }, (food > 0.25f) ? CARROT : BAD);
    if (animal->digesting > 0) {
        const Rectangle made = { bar.x, bar.y - 16, bar.width, bar.height };
        DrawIcon(SPRITE_FERTILIZER, card.x + 11, card.y + 65, 16);
        DrawRectangleRec(made, Fade(BLACK, 0.5f));
        DrawRectangleRec((Rectangle){ made.x, made.y, made.width*AnimalProgress(animal), made.height }, SUN);
    }
    if (food > 0) return;
    const float bounce = 2*sinf((float)GetTime()*5);
    DrawCircle((int)(card.x + card.width - 13), (int)(card.y + 27 + bounce), 12, INK);
    DrawCircle((int)(card.x + card.width - 13), (int)(card.y + 27 + bounce), 10.5f, WHITE);
    DrawIcon(eats, card.x + card.width - 13, card.y + 27 + bounce, 16);
}

// Draws cards first to last of a stack, with the first one at the corner.
static void DrawStackCards(const Stack *stack, int first, int last, Vector2 corner)
{
    corner = (Vector2){ roundf(corner.x), roundf(corner.y) };
    const float height = BOARD_CARD_HEIGHT + (last - first)*StackStep(stack);
    DrawRectangleRounded((Rectangle){ corner.x + 2, corner.y + 3, BOARD_CARD_WIDTH, height }, 0.1f, 4, Fade(BLACK, 0.2f));

    for (int i = first; i <= last; i++) {
        const Card card = stack->cards[i];
        const Rectangle area = StackedCardRect(stack, corner, i - first);
        const float done = StackProgress(stack, i);

        DrawSprite(CardSprite(card, true), area);
        const char *label = CARD_NAMES[card];
        if (card == CARD_SUN && StackIsPlot(stack) && done >= 1) label = TextFormat("Sun x%d", stack->sunCrops);
        if (IsBuildingCard(card) && BuildingStored(stack, i) > 0)
            label = TextFormat("%s %d/%g", (card == CARD_SEED_VAULT) ? "Seeds" : "Crops", BuildingStored(stack, i),
                (double)BuildingStorage(card));
        if (IsAnimalCard(card) && ShownAnimal(stack)->card == card)
            label = TextFormat("%s %d/%d", CARD_NAMES[card], AnimalCarries(ShownAnimal(stack)), AnimalHolds(ShownAnimal(stack)));
        if (card == CARD_BUCKET) label = TextFormat("Bucket %d/%g", stack->buildings[i].stored[0], SettingGet(SET_BUCKET_STORAGE));
        DrawRibbon(area, card, done, label);
        if (i == last) {
            const Rectangle picture = { area.x + 4, area.y + STACK_STEP + 2, area.width - 8, area.height - STACK_STEP - 6 };
            if (StackIsPlot(stack)) DrawPlotPicture(stack, picture);
            else if (IsBuildingCard(card)) DrawBuildingPicture(stack, i, area);
            else if (IsHumanCard(card)) DrawHumanPicture(ShownHuman(stack), area);
            else if (IsAnimalCard(card)) DrawAnimalPicture(ShownAnimal(stack), area);
            else if (card == CARD_MILL || card == CARD_BAKERY || card == CARD_SAWMILL || card == CARD_BRICKYARD || card == CARD_SMITHY || card == CARD_STABLE) DrawSitePicture(stack, area);
            else DrawCardPicture(card, area.x + area.width/2, picture.y + picture.height/2, 64);
        }
    }
}

// The text on tilted, grown or zoomed cards needs smoothing, which would only blur the rest.
static void SmoothText(bool smooth)
{
    rlDrawRenderBatchActive();
    SetTextureFilter(GetFontDefault().texture, (smooth || (onCamera && camera.zoom != 1)) ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
}

// Everything drawn between these two is in the pixels of the board.
static void BeginBoard(void)
{
    BeginMode2D(camera);
    onCamera = true;
    SmoothText(false);
}

static void EndBoard(void)
{
    EndMode2D();
    onCamera = false;
    SmoothText(false);
}

// Like DrawStackCards, but bigger. grown is 0 to 1.
static void DrawGrownCards(const Stack *stack, int first, int last, Vector2 corner, float grown)
{
    if (grown < 0.02f) {
        DrawStackCards(stack, first, last, corner);
        return;
    }
    const float scale = 1 + GROWTH*grown;
    const float x = roundf(corner.x) + BOARD_CARD_WIDTH/2.0f;
    const float y = roundf(corner.y);     // Downwards, so the card below stays readable
    SmoothText(true);
    rlPushMatrix();
    rlTranslatef(x, y, 0);
    rlScalef(scale, scale, 1);
    rlTranslatef(-x, -y, 0);
    DrawStackCards(stack, first, last, corner);
    rlPopMatrix();
    SmoothText(false);
}

// A thin line around count cards, with the first one at the corner
static void DrawStackOutline(Vector2 corner, int count, Color color)
{
    const Rectangle area = { roundf(corner.x) - 1, roundf(corner.y) - 1, BOARD_CARD_WIDTH + 2, BOARD_CARD_HEIGHT + (count - 1)*(float)STACK_STEP + 2 };
    DrawRectangleRoundedLinesEx(area, 0.13f, 5, 1.5f, color);
}

static int DraggedCount(void)
{
    return (draggedStack >= 0) ? farm.stacks[draggedStack].count - draggedFirst : draggedAmount;
}

// Where a dragged plot goes. It is yellow if that joins it to a field.
static void DrawPlotOutline(float x, float y, bool moves)
{
    bool joins = false;
    for (int side = 0; side < 4; side++) {
        const int next = FarmPlotAt(&farm, x + ((side == 0) - (side == 1))*PLOT_WIDTH, y + ((side == 2) - (side == 3))*PLOT_HEIGHT);
        joins |= next >= 0 && !(moves && draggedPlots[next]);
    }
    DrawStackOutline((Vector2){ x, y }, PLOT_CARDS, joins ? SUN : Fade(WHITE, 0.4f));
}

// Shows where the dragged card goes.
static void DrawDropPreview(void)
{
    if (!OnBoard(GetMousePosition())) return;
    const int target = DropTarget();
    if (target >= 0) {
        if (snapStack < 0) DrawStackOutline(stackShown[target], farm.stacks[target].count, BAD);
        else if (IsStoring(target)) DrawStackOutline(stackShown[target], farm.stacks[target].count, SUN);
        return;
    }

    const Vector2 corner = DraggedCorner();
    float x = corner.x;
    float y = corner.y;
    const bool whole = draggedStack >= 0 && draggedFirst == 0;
    if (dragged == CARD_SOIL) {
        const bool moves = draggedStack >= 0;
        if (!FarmFindPlotRoom(&farm, &x, &y, moves ? draggedPlots : NULL, draggedStack)) return;
        if (!moves) DrawPlotOutline(x, y, false);
        for (int i = 0; moves && i < MAX_STACKS; i++)
            if (draggedPlots[i]) DrawPlotOutline(x + farm.stacks[i].x - farm.stacks[draggedStack].x, y + farm.stacks[i].y - farm.stacks[draggedStack].y, true);
        return;
    }
    const float height = BOARD_CARD_HEIGHT + (DraggedCount() - 1)*(float)STACK_STEP;
    if (IsAnimalCard(dragged)) {
        if (!FarmFindAnimalRoom(&farm, &x, &y, dragged, draggedStack)) return;
    } else if (whole ? !FarmFindStackRoom(&farm, &x, &y, draggedStack) : !FarmFindRoom(&farm, &x, &y, height, -1)) return;
    if (dragged == CARD_STABLE)
        DrawRectangleRoundedLinesEx((Rectangle){ x - 6, y - 6, StackWidth(&farm.stacks[draggedStack]) + 12, BOARD_CARD_HEIGHT + 12 },
            0.1f, 5, 1.5f, Fade(WHITE, 0.4f));
    else
        DrawStackOutline((Vector2){ x, y }, DraggedCount(), Fade(WHITE, 0.4f));
}

static void DrawBoardStack(int index)
{
    const Stack *stack = &farm.stacks[index];
    const int shown = (index == draggedStack && !IsDraggedPlot(index)) ? draggedFirst : stack->count;
    if (shown == 0) return;
    const bool parts = StackSplits(stack);
    const int grown = (parts && stackGrownFirst[index] < shown) ? stackGrownFirst[index] : 0;
    if (grown > 0) DrawStackCards(stack, 0, grown - 1, stackShown[index]);
    // These wait for a human.
    if ((StackIsRipe(stack) || StackRecipe(stack) != CARD_NONE) && stackGrown[index] < 0.02f && FarmWorkerOn(&farm, index) < 0)
        DrawStackOutline(stackShown[index], shown, Fade(WHITE, 0.55f + 0.3f*sinf((float)GetTime()*4)));
    const Rectangle card = StackedCardRect(stack, stackShown[index], grown);
    DrawGrownCards(stack, grown, shown - 1, (Vector2){ card.x, card.y }, stackGrown[index]);
}

// Is there a plot of the same field on this side? What you drag has left its field.
static bool HasNeighbor(int index, int right, int down)
{
    const Stack *stack = &farm.stacks[index];
    const int next = FarmPlotAt(&farm, stack->x + right*PLOT_WIDTH, stack->y + down*PLOT_HEIGHT);
    return next >= 0 && IsDraggedPlot(next) == IsDraggedPlot(index);
}

static void DrawPost(float x, float y)
{
    DrawRectangleRec((Rectangle){ x - 4, y - 8, 8, 14 }, FENCE_DARK);
    DrawRectangleRec((Rectangle){ x - 2, y - 6, 4, 10 }, FENCE);
    DrawRectangleRec((Rectangle){ x - 2, y - 6, 4, 2 }, FENCE_LIGHT);
}

// How far the fence on one side of a plot goes past both ends of the card. There it goes around the corner, straight on, or up
// to the fence of the next plot.
static void FenceReach(int index, int right, int down, float reach[2])
{
    for (int end = 0; end < 2; end++) {
        const int way = end*2 - 1;
        const bool next = HasNeighbor(index, down ? way : 0, right ? way : 0);
        const bool turns = next && HasNeighbor(index, down ? way : right, right ? way : down);
        reach[end] = turns ? STACK_GAP - 6 : next ? STACK_GAP/2.0f : 6;
    }
}

// The fence on one side of a plot. It runs from post to post, 6 pixels outside the cards.
static void DrawFence(int index, int right, int down, bool posts)
{
    const Rectangle card = { roundf(stackShown[index].x), roundf(stackShown[index].y), BOARD_CARD_WIDTH, PLOT_HEIGHT - STACK_GAP };
    float reach[2];
    FenceReach(index, right, down, reach);
    if (down != 0) {
        const float y = (down < 0) ? card.y - 6 : card.y + card.height + 6;
        const float from = card.x - reach[0];
        const float to = card.x + card.width + reach[1];
        if (!posts) {
            DrawRectangleRec((Rectangle){ from, y - 5, to - from, 9 }, FENCE_DARK);
            DrawRectangleRec((Rectangle){ from, y - 4, to - from, 2 }, FENCE_LIGHT);
            DrawRectangleRec((Rectangle){ from, y + 1, to - from, 2 }, FENCE);
        } else for (int i = 0; i <= 2; i++) DrawPost(roundf(from + (to - from)*i/2), y);
        return;
    }
    const float x = (right < 0) ? card.x - 6 : card.x + card.width + 6;
    const float from = card.y - reach[0];
    const float to = card.y + card.height + reach[1];
    if (!posts) {
        DrawRectangleRec((Rectangle){ x - 3, from, 6, to - from }, FENCE_DARK);
        DrawRectangleRec((Rectangle){ x - 1, from, 2, to - from }, FENCE_LIGHT);
    } else for (int i = 0; i <= 4; i++) DrawPost(x, roundf(from + (to - from)*i/4));
}

// The ground and the fence of every field: of the ones you drag, or of all others
static void DrawFields(bool moving)
{
    for (int layer = 0; layer < 3; layer++) {
        for (int i = 0; i < MAX_STACKS; i++) {
            if (farm.stacks[i].count == 0 || !StackIsPlot(&farm.stacks[i]) || IsDraggedPlot(i) != moving) continue;
            const bool left = HasNeighbor(i, -1, 0), right = HasNeighbor(i, 1, 0), up = HasNeighbor(i, 0, -1), down = HasNeighbor(i, 0, 1);
            if (!left && !right && !up && !down) continue;      // A plot on its own
            if (layer == 0) {
                DrawRectangleRec((Rectangle){ roundf(stackShown[i].x) - 6, roundf(stackShown[i].y) - 6, BOARD_CARD_WIDTH + 12,
                    PLOT_HEIGHT - STACK_GAP + 12 }, FIELD);
                continue;
            }
            if (!up) DrawFence(i, 0, -1, layer == 2);
            if (!left) DrawFence(i, -1, 0, layer == 2);
            if (!right) DrawFence(i, 1, 0, layer == 2);
            if (!down) DrawFence(i, 0, 1, layer == 2);
        }
    }
}

// The fence post of this field that is closest to a place on the board
static Vector2 NearestPost(const bool field[MAX_STACKS], Vector2 place)
{
    Vector2 nearest = { 0 };
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (!field[i]) continue;
        for (int side = 0; side < 4; side++) {
            const int right = (side == 0) - (side == 1);
            const int down = (side == 2) - (side == 3);
            if (HasNeighbor(i, right, down)) continue;
            float reach[2];
            FenceReach(i, right, down, reach);
            const Vector2 corner = { roundf(stackShown[i].x), roundf(stackShown[i].y) };
            const float length = (down != 0) ? BOARD_CARD_WIDTH : PLOT_HEIGHT - STACK_GAP;
            const int posts = (down != 0) ? 2 : 4;
            for (int j = 0; j <= posts; j++) {
                const float along = roundf(-reach[0] + (length + reach[0] + reach[1])*j/posts);
                const Vector2 post = (down != 0) ? (Vector2){ corner.x + along, corner.y + ((down < 0) ? -6 : PLOT_HEIGHT - STACK_GAP + 6) }
                    : (Vector2){ corner.x + ((right < 0) ? -6 : BOARD_CARD_WIDTH + 6), corner.y + along };
                const float distance = Vector2Distance(post, place);
                if (distance >= best) continue;
                best = distance;
                nearest = post;
            }
        }
    }
    return nearest;
}

// A slack rope from a fence post to the neck or saddle of a mule or horse
static void DrawRope(Vector2 post, Vector2 animal)
{
    const Vector2 low = { (post.x + animal.x)/2, fmaxf(post.y, animal.y) + 26 };
    const int steps = (int)(Vector2Distance(post, animal)/2) + 30;
    for (int layer = 0; layer < 2; layer++) {
        for (int i = 0; i <= steps; i++) {
            const Vector2 place = GetSplinePointBezierQuad(post, low, animal, (float)i/steps);
            const float x = roundf(place.x/2)*2;
            const float y = roundf(place.y/2)*2;
            if (layer == 0) DrawRectangleRec((Rectangle){ x - 3, y - 3, 6, 6 }, FENCE_DARK);
            else DrawRectangleRec((Rectangle){ x - 1, y - 1, 3, 3 }, (i%6 < 2) ? FENCE : ROPE);
        }
    }
    // The knot around the post
    DrawRectangleRec((Rectangle){ post.x - 6, post.y - 4, 12, 7 }, FENCE_DARK);
    DrawRectangleRec((Rectangle){ post.x - 5, post.y - 3, 10, 2 }, ROPE);
    DrawRectangleRec((Rectangle){ post.x - 5, post.y, 10, 2 }, ROPE);
}

// Ropes from every field to the mules and horses that get its harvest: to the one you drag if it would get it where it
// lands, or to all others
static void DrawRopes(bool moving)
{
    if (moving && dragged != CARD_MULE && dragged != CARD_HORSE) return;
    bool done[MAX_STACKS] = { false };
    for (int i = 0; i < MAX_STACKS; i++) {
        if (done[i] || farm.stacks[i].count == 0 || !StackIsPlot(&farm.stacks[i]) || IsDraggedPlot(i)) continue;
        bool field[MAX_STACKS];
        FarmField(&farm, i, field);
        for (int j = 0; j < MAX_STACKS; j++) {
            done[j] |= field[j];
            if (IsDraggedPlot(j)) field[j] = false;
        }
        for (int j = 0; j < (moving ? 1 : farm.animalCount); j++) {
            const Animal *animal = &farm.animals[j];
            Card card = dragged;
            Vector2 shown, place;
            if (moving) {
                shown = place = DraggedCorner();
                if (!FarmFindAnimalRoom(&farm, &place.x, &place.y, dragged, draggedStack)) continue;
            } else {
                if (!IsCarrier(animal) || animal->stack < 0 || animal->held || animal->away || animal->hopLeft > 0 || IsInDraggedStable(j)) continue;
                card = animal->card;
                shown = stackShown[animal->stack];
                place = (Vector2){ farm.stacks[animal->stack].x, farm.stacks[animal->stack].y };
            }
            if (!FarmReachesField(&farm, place.x, place.y, field)) continue;
            // They look to the left. From the right the rope goes to the saddle, so it doesn't cross them.
            const Vector2 neck = { roundf(shown.x) + 25, roundf(shown.y) + ((card == CARD_HORSE) ? 41 : 44) };
            const Vector2 saddle = { roundf(shown.x) + 47, roundf(shown.y) + 47 };
            const Vector2 post = NearestPost(field, neck);
            if (!HasNeighbor(i, -1, 0) && !HasNeighbor(i, 1, 0) && !HasNeighbor(i, 0, -1) && !HasNeighbor(i, 0, 1)) DrawPost(post.x, post.y);  // A plot on its own has no fence
            DrawRope(post, (post.x > saddle.x) ? saddle : neck);
        }
    }
}

// The enclosure of a stable: straw, a fence around it and the card, and the free places for a cow or horse
static void DrawPen(int index)
{
    const Rectangle area = { roundf(stackShown[index].x) - 6, roundf(stackShown[index].y) - 6, StackWidth(&farm.stacks[index]) + 12, BOARD_CARD_HEIGHT + 12 };
    DrawRectangleRec(area, STRAW);
    for (int place = 0; place < STABLE_PLACES; place++) {
        const Rectangle card = { area.x + 6 + (place + 1)*(float)PLOT_WIDTH, area.y + 6, BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT };
        DrawRectangleRoundedLinesEx((Rectangle){ card.x + 6, card.y + 8, card.width - 12, card.height - 16 }, 0.13f, 5, 1.5f, Fade(FENCE_DARK, 0.35f));
        for (int i = 0; i < 9; i++) {
            // Loose stalks, always in the same places
            const float x = card.x + 12 + (float)((i*29 + place*17)%44);
            const float y = card.y + 16 + (float)((i*37 + place*11)%56);
            DrawRectangleRec((Rectangle){ x, y, 6, 2 }, (i%2 == 0) ? (Color){ 236, 212, 142, 255 } : (Color){ 176, 144, 78, 255 });
        }
    }
    const float right = area.x + area.width;
    const float bottom = area.y + area.height;
    for (int side = 0; side < 2; side++) {
        const float y = (side == 0) ? area.y : bottom;
        const float x = (side == 0) ? area.x : right;
        DrawRectangleRec((Rectangle){ area.x, y - 5, area.width, 9 }, FENCE_DARK);
        DrawRectangleRec((Rectangle){ area.x, y - 4, area.width, 2 }, FENCE_LIGHT);
        DrawRectangleRec((Rectangle){ area.x, y + 1, area.width, 2 }, FENCE);
        DrawRectangleRec((Rectangle){ x - 3, area.y, 6, area.height }, FENCE_DARK);
        DrawRectangleRec((Rectangle){ x - 1, area.y, 2, area.height }, FENCE_LIGHT);
    }
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i <= 6; i++) DrawPost(roundf(area.x + area.width*i/6), (side == 0) ? area.y : bottom);
        for (int i = 1; i <= 2; i++) DrawPost((side == 0) ? area.x : right, roundf(area.y + area.height*i/3));
    }
}

// Does this human work on a plot that you drag, or is he with an animal in the stable that you drag?
static bool IsOnDragged(int human)
{
    const int animal = FarmAnimalOf(&farm, farm.humans[human].on);
    if (animal >= 0 && IsInDraggedStable(animal)) return true;
    return farm.humans[human].on >= 0 && farm.humans[human].hopLeft <= 0 && IsDraggedPlot(farm.humans[human].on);
}

static void DrawFlights(void)
{
    for (int i = 0; i < flightCount; i++) {
        const Flight *flight = &flights[i];
        if (flight->age < 0) continue;
        const float done = flight->age/FLIGHT_SECONDS;
        Vector2 middle = Vector2Lerp(flight->from, flight->to, done);
        middle.y -= 46*sinf(PI*done);
        DrawSprite(CardSprite(flight->card, true), (Rectangle){ roundf(middle.x) - 18, roundf(middle.y) - 23, 35, 46 });
        DrawCardPicture(flight->card, middle.x, middle.y + 1, 32);
    }
}

static void DrawBoard(void)
{
    DrawRectangleRounded((Rectangle){ VIEW.x - 6, VIEW.y - 6, VIEW.width + 12, VIEW.height + 12 }, 0.02f, 6, BORDER);
    BeginScissorMode((int)VIEW.x, (int)VIEW.y, (int)VIEW.width, (int)VIEW.height);
    BeginBoard();
    DrawSprite(SPRITE_GRASS, BOARD);
    DrawFields(false);
    for (int i = 0; i < MAX_STACKS; i++)
        if (farm.stacks[i].count > 0 && farm.stacks[i].cards[0] == CARD_STABLE && !IsDraggedStable(i)) DrawPen(i);
    for (int i = 0; i < MAX_STACKS; i++) if (!StackIsHuman(&farm.stacks[i]) && !StackIsAnimal(&farm.stacks[i]) && !IsDraggedPlot(i)) DrawBoardStack(i);
    for (int i = 0; i < farm.animalCount; i++) if (farm.animals[i].stack >= 0 && !IsInDraggedStable(i)) DrawBoardStack(farm.animals[i].stack);
    DrawRopes(false);
    for (int i = 0; i < farm.humanCount; i++) if (farm.humans[i].stack >= 0 && !IsOnDragged(i)) DrawBoardStack(farm.humans[i].stack);
    DrawFlights();
    if (dragged != CARD_NONE) DrawDropPreview();
    EndBoard();
    EndScissorMode();
}

// details is false for a card of which only a sliver shows.
static void DrawHandCard(const HandCard *pose, bool details)
{
    const Card card = pose->card;
    // The next card covers the rest of a sliver, so a huge hand skips drawing it.
    const Rectangle area = { -HAND_CARD_WIDTH/2.0f, -HAND_CARD_HEIGHT/2.0f, details ? HAND_CARD_WIDTH : 40, HAND_CARD_HEIGHT };
    const float roundness = 0.12f*HAND_CARD_WIDTH/area.width;   // The same corners at both widths
    rlPushMatrix();
    rlTranslatef(pose->position.x, pose->position.y, 0);
    rlRotatef(pose->angle, 0, 0, 1);
    rlTranslatef(0, -pose->raised, 0);
    rlScalef(pose->scale, pose->scale, 1);

    if (details) DrawRectangleRounded((Rectangle){ area.x - 2, area.y + 4, area.width + 4, area.height }, roundness, 5, Fade(BLACK, 0.15f));
    if (details) DrawSprite(CardSprite(card, false), area);
    else DrawRectangleRounded(area, roundness, 5, CardPaper(card));
    // The colored edge tells the cards apart when only a sliver shows.
    DrawRectangleRec((Rectangle){ area.x + 2, area.y + 9, 6, area.height - 18 }, CardEdge(card));
    // So does the outline, because in a huge hand there is nothing else to see.
    if (!details) DrawRectangleRoundedLinesEx(area, roundness, 5, 2, ColorBrightness(CardEdge(card), -0.35f));

    if (details) {
        const float cornerX = area.x + 19;
        const float cornerY = area.y + 46;
        DrawTextCentered(CARD_NAMES[card], 4, area.y + 10, 20, INK);
        DrawCardPicture(card, 4, 10, 64);
        DrawTextCentered(CardNote(card), 4, area.y + area.height - 28, 20, INK_SOFT);
        // The corner stays visible when the next card overlaps this one.
        if (IsSeedCard(card)) DrawSeed(CardCrop(card), cornerX, cornerY, 32);
        else if (IsCropCard(card)) DrawProduce(CardCrop(card), cornerX, cornerY + 14, 32);
        else DrawCardPicture(card, cornerX, cornerY, 32);
        if (IsHumanCard(card)) DrawToolSlots(ShownHuman(&(Stack){ .cards = { card } }), 4, area.y + area.height - 32, 24);
    }
    rlPopMatrix();
}

static void DrawHand(void)
{
    DrawRectangle(0, HAND_TOP - 6, SCREEN_WIDTH, SCREEN_HEIGHT - HAND_TOP + 6, (Color){ 84, 112, 58, 255 });
    DrawRectangle(0, HAND_TOP - 6, SCREEN_WIDTH, 3, BORDER);

    SmoothText(true);
    for (int i = 0; i < handCount; i++) {
        // Cards that are still sliding into place are drawn in full.
        const bool covered = i + 1 < handCount && hypotf(hand[i + 1].position.x - hand[i].position.x,
            hand[i + 1].position.y - hand[i].position.y) < 12 && hand[i + 1].scale > 0.95f;
        if (i != hoveredCard) DrawHandCard(&hand[i], !covered);
    }
    if (hoveredCard >= 0 && hoveredCard < handCount) DrawHandCard(&hand[hoveredCard], true);
    SmoothText(false);

    const int cards = HandTotal();
    const bool crowded = handCount > 1 && handOffsets[handCount - 1] - handOffsets[0] >= HAND_MAX_WIDTH - 1;
    const char *count = TextFormat("%d", cards);
    const float width = fmaxf(MeasureText(count, 20) + 20.0f, 48);
    const Rectangle badge = { 12, HAND_TOP + 6, width, 28 };
    DrawRectangleRounded(badge, 0.5f, 6, crowded ? BAD : LEAF_DARK);
    DrawTextCentered(count, badge.x + width/2 + 1, badge.y + 5, 20, WHITE);
    DrawText((cards == 1) ? "card" : "cards", (int)(badge.x + width) + 8, (int)badge.y + 5, 20, PAPER);
}

// The number, with a coin below it
static void DrawPrice(int coins, float centerX, float y, bool affordable)
{
    const char *price = (coins == 0) ? "Free" : TextFormat("%d", coins);
    const int size = (MeasureText(price, 20) > 32) ? 10 : 20;
    DrawTextCentered(price, centerX, y + 10 - size/2.0f, size, affordable ? INK : BAD);
    DrawCoin(centerX, y + 27, 16);
}

// One thing the market sells, or the upgrade
static void DrawMarketItem(int item)
{
    Rectangle area = MarketRect(item);
    const bool upgrade = item == GOODS_COUNT;
    const bool locked = upgrade ? farm.marketLevel >= MARKET_LEVELS : (MarketLevel(GOODS[item]) > farm.marketLevel && !farm.allFree);
    const bool usable = (upgrade ? FarmCheckUpgrade(&farm) : FarmCheckBuy(&farm, GOODS[item])) == NULL;
    const bool lifted = usable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), area);
    if (lifted) area.y -= 4;

    const float centerX = area.x + area.width/2;
    DrawRectangleRounded((Rectangle){ area.x + 2, area.y + 4, area.width, area.height }, 0.1f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(area, 0.1f, 8, upgrade ? (Color){ 222, 236, 186, 255 } : PAPER);
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, lifted ? SUN : upgrade ? LEAF : INK);
    DrawTextCentered(upgrade ? (locked ? "Upgraded" : "Upgrade") : CARD_NAMES[GOODS[item]], centerX, area.y + 6, 10, INK);
    const float pictureX = (locked && upgrade) ? centerX : area.x + 21;
    if (upgrade) DrawIcon(SPRITE_MARKET, pictureX, area.y + 38, 32);
    else DrawCardPicture(GOODS[item], pictureX, area.y + 38, 32);
    const float priceX = area.x + 54;
    const float priceY = area.y + 20;
    if (locked && !upgrade) {
        DrawTextCentered("Level", priceX, priceY + 8, 10, INK);
        DrawTextCentered(TextFormat("%d", MarketLevel(GOODS[item])), priceX, priceY + 20, 10, INK);
    } else if (!locked) {
        const int price = upgrade ? FarmUpgradePrice(&farm) : FarmPrice(&farm, GOODS[item]);
        DrawPrice(price, priceX, priceY, farm.coins >= price);
    }
    if (!usable) DrawRectangleRounded(area, 0.1f, 8, Fade(PANEL, locked ? 0.7f : 0.45f));
}

static void DrawSpeedButton(int button, const char *label, bool active)
{
    const Rectangle area = SpeedButtonRect(button);
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), area);
    const Color fill = active ? ((button == 0) ? BAD : LEAF_DARK) : (hovered ? WHITE : PAPER);
    DrawRectangleRounded(area, 0.25f, 6, fill);
    DrawRectangleRoundedLinesEx(area, 0.25f, 6, 2, INK);
    DrawTextCentered(label, area.x + area.width/2, area.y + 9, 20, active ? WHITE : INK);
}

static void DrawDiscardHalf(bool all)
{
    const Rectangle area = DiscardHalfRect(all);
    const float centerX = area.x + area.width/2;
    const int count = DiscardCount(all);
    if (CheckCollisionPointRec(GetMousePosition(), area))
        DrawRectangleRounded((Rectangle){ area.x + 5, area.y + 5, area.width - 10, area.height - 10 },
                             0.15f, 6, Fade(SUN, 0.55f));
    DrawTextCentered(all ? "All" : (draggedAmount > 1) ? "These" : "One", centerX, area.y + TITLE_Y, 20, INK);
    DrawTextCentered(TextFormat("%d", count), centerX, area.y + 33, 30, INK);
    const char *coins = TextFormat("+%d", count*CardCoins(dragged));
    const float width = MeasureText(coins, 20) + 22.0f;
    DrawCoin(centerX - width/2 + 8, area.y + NOTE_Y + 9, 16);
    DrawText(coins, (int)(centerX - width/2) + 22, (int)area.y + NOTE_Y, 20, INK);
}

// What the dragged cards from the board are worth on the discard pile
static int DraggedCoins(void)
{
    static Farm trial;
    if (draggedStack < 0) return 0;
    trial = farm;
    return FarmDiscardCards(&trial, draggedStack, draggedFirst);
}

static void DrawDiscardPile(void)
{
    const Rectangle area = DiscardRect();
    const float centerX = area.x + area.width/2;
    const int stackCoins = DraggedCoins();
    const bool open = stackCoins > 0 || (dragged != CARD_NONE && draggedStack < 0 && FarmCheckDiscard(&farm, dragged) == NULL);

    DrawRectangleRounded(area, 0.1f, 8, open ? PAPER : ColorBrightness(PANEL, -0.12f));
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, open ? SUN : INK_SOFT);
    if (stackCoins > 0) {
        if (CheckCollisionPointRec(GetMousePosition(), area))
            DrawRectangleRounded((Rectangle){ area.x + 5, area.y + 5, area.width - 10, area.height - 10 }, 0.15f, 6, Fade(SUN, 0.55f));
        const char *coins = TextFormat("+%d", stackCoins);
        const float width = MeasureText(coins, 30) + 34.0f;
        DrawTextCentered("This stack", centerX, area.y + TITLE_Y, 20, INK);
        DrawCoin(centerX - width/2 + 12, area.y + 55, 32);
        DrawText(coins, (int)(centerX - width/2) + 34, (int)area.y + 41, 30, INK);
        return;
    }
    if (open) {
        DrawDiscardHalf(false);
        DrawDiscardHalf(true);
        DrawLineEx((Vector2){ centerX, area.y + 14 }, (Vector2){ centerX, area.y + area.height - 14 }, 2, INK_SOFT);
        return;
    }

    DrawTextCentered("Discard", centerX, area.y + TITLE_Y, 20, INK);
    for (int i = 0; i < 3; i++) {
        const Rectangle card = { centerX - 22 + i*4, area.y + 31 + i*2, 36, 30 };
        DrawRectangleRounded(card, 0.15f, 6, PAPER);
        DrawRectangleRoundedLinesEx(card, 0.15f, 6, 2, INK_SOFT);
        if (i < 2) continue;
        if (lastDiscarded == CARD_NONE) DrawCoin(card.x + 18, card.y + 15, 16);
        else DrawCardPicture(lastDiscarded, card.x + 18, card.y + 15, 32);
    }
    DrawTextCentered("for coins", centerX, area.y + NOTE_Y + 6, 20, INK_SOFT);
}

static void DrawCoinPopup(void)
{
    if (coinPopup.age >= POPUP_SECONDS) return;
    const float alpha = 1 - coinPopup.age/POPUP_SECONDS;
    const Rectangle pile = DiscardRect();
    const char *text = TextFormat("+%d coin%s", coinPopup.coins, (coinPopup.coins == 1) ? "" : "s");
    const float width = MeasureText(text, 20) + 16.0f;
    const float x = pile.x + pile.width/2;
    const float y = pile.y - 8 - coinPopup.age*24;
    DrawRectangleRounded((Rectangle){ x - width/2, y - 4, width, 28 }, 0.4f, 6, Fade(INK, 0.85f*alpha));
    DrawTextCentered(text, x, y, 20, Fade(PAPER, alpha));
}

static void DrawPurse(void)
{
    DrawCoin(SIDE_X + 13, 109, 32);
    DrawText(TextFormat("%d coin%s", farm.coins, (farm.coins == 1) ? "" : "s"), SIDE_X + 34, 100, 20, INK);

    const int seconds = (int)farm.time;
    const char *clock = TextFormat("%d:%02d", seconds/60, seconds%60);
    DrawText(clock, SIDE_X + SIDE_WIDTH - MeasureText(clock, 20), 100, 20, INK);
}

// What is under the pointer is explained in 2 lines below the board.
static void DrawStatusLine(int line, const char *text, Color color)
{
    DrawText(text, STATUS_X, STATUS_Y + line*24, 20, color);
}

// Extra help at the right end of the first line
static void DrawStatusNote(const char *text)
{
    DrawText(text, (int)(VIEW.x + VIEW.width) - 6 - MeasureText(text, 20), STATUS_Y, 20, INK_SOFT);
}

static const char *PlotNote(const Stack *stack)
{
    const Card applying = StackApplying(stack);
    if (StackHasWeeds(stack)) return "Weeds. Put a human here to clear them.";
    if (applying != CARD_NONE && applying != CARD_SOIL && FarmWorkerOn(&farm, (int)(stack - farm.stacks)) < 0) return "Put a human here to do the work.";
    if (applying != CARD_NONE)
        return TextFormat("Applying %s, %.1fs left", TextToLower(CARD_NAMES[applying]), fmaxf(CardApplyTime(applying) - stack->applyElapsed, 0));

    const Card seed = StackSeed(stack);
    if (seed == CARD_NONE) return StackHas(stack, CARD_WATER) ? "Watered soil. Needs a seed." : "Soil. Needs a seed and water.";
    const Crop crop = CardCrop(seed);
    if (StackIsRipe(stack)) return TextFormat("Ripe %s. Put a human here to harvest.", TextToLower(PLANT_NAMES[crop]));
    if (!StackIsGrowing(stack)) return TextFormat("%s. Needs water.", CARD_NAMES[seed]);
    const double boost = (stack->sunCrops > 0) ? SettingGet(SET_SUN_BOOST) : 1;
    const double left = (1 - stack->growth)*SettingGet(CropSetting(crop, SET_WHEAT_GROW_TIME))/boost;
    return TextFormat("%s, ripe in %.1fs%s%s", PLANT_NAMES[crop], left, (stack->sunCrops > 0) ? " with sun" : "",
        stack->fertilized ? TextFormat(", +%g crops", SettingGet(SET_FERTILIZER_CROPS)) : "");
}

static const char *CardUse(Card card)
{
    if (IsSeedCard(card) || card == CARD_WATER) return "Stack it on soil, then put a human there.";
    if (card == CARD_CARROT) return "Feed it to an animal, discard it or make a rabbit.";
    if (card == CARD_CORN) return "Feed it to a cow, discard it or use it for a recipe.";
    if (card == CARD_WOOD) return "Pile it up for a building, or saw it into boards.";
    if (card == CARD_FIBER) return TextFormat("%g make 1 cloth. Or pile it up with flour for a chef's hat.", SettingGet(SET_CLOTH_FIBER));
    if (card == CARD_FLOUR) return "For a chef's hat, or bake it into bread in a bakery.";
    if (card == CARD_CLOTH) return "For the hats of a carpenter, miner, mason and blacksmith.";
    if (card == CARD_BOARD) return "For a quarry, a brickyard, a smithy and a mason's hat.";
    if (card == CARD_STONE) return "For bricks, buildings, a hammer, a pickaxe and a miner's hat.";
    if (card == CARD_IRON) return "For iron tools and a smith's hat. A miner digs it up with a pickaxe.";
    if (card == CARD_COAL) return "A blacksmith needs it for iron tools.";
    if (card == CARD_JEWEL) return "A rare find. Discard it for a very good price.";
    if (card == CARD_BRICK) return "Discard it for a good price.";
    if (card == CARD_BREAD) return "Discard it for a good price.";
    if (card == CARD_DANDELION) return "Pile up a few for a mule, or discard it.";
    if (IsCropCard(card)) return "Discard it, or pile it up for a recipe.";
    switch (card) {
        case CARD_SOIL: return "Drag it onto the board to start a plot.";
        case CARD_SUN: return "Stack it on soil to make crops grow faster.";
        case CARD_FERTILIZER: return "Stack it on soil for a bigger harvest.";
        case CARD_HOE: return "For a farmer, who then clears weeds to plant there.";
        case CARD_AXE: return TextFormat("For a human. +%g wood from every tree.", SettingGet(SET_AXE_WOOD));
        case CARD_HAMMER: return "For a miner, who digs up stone and rarely a jewel.";
        case CARD_PICKAXE: return "For a miner, who then digs up coal and iron.";
        case CARD_BUCKET: return TextFormat("Keeps %g water from a well close to it, for farmers.", SettingGet(SET_BUCKET_STORAGE));
        case CARD_STRAW_HAT: return "Makes a human a farmer, who holds 2 tools.";
        case CARD_IRON_HOE: return "A hoe that lasts longer. For a farmer.";
        case CARD_IRON_AXE: return "An axe that lasts longer. For a human.";
        case CARD_CARPENTER_HAT: return "Makes a human a carpenter, who saws boards in a sawmill.";
        case CARD_MINER_HAT: return "Makes a human a miner, who digs faster and uses a pickaxe.";
        case CARD_MASON_HAT: return "Makes a human a mason, who makes bricks in a brickyard.";
        case CARD_SMITH_HAT: return "Makes a human a blacksmith, who makes iron tools in a smithy.";
        case CARD_CARPENTER: return "Saws boards when there is wood in a sawmill.";
        case CARD_MINER: return "Digs up stone. Finds coal and iron with a pickaxe.";
        case CARD_MASON: return "Makes bricks when there is stone in a brickyard.";
        case CARD_BLACKSMITH: return "Makes iron tools when there is work in a smithy.";
        case CARD_SAWMILL: return TextFormat("A carpenter saws %g wood into 1 board here.", SettingGet(SET_BOARD_WOOD));
        case CARD_QUARRY: return "Humans dig up stone here, and miners with a pickaxe coal and iron.";
        case CARD_BRICKYARD: return TextFormat("A mason makes %g stone into 1 brick here.", SettingGet(SET_BRICK_STONE));
        case CARD_SMITHY: return TextFormat("Makes an iron tool from a tool, %g iron and %g coal.", SettingGet(SET_FORGE_IRON), SettingGet(SET_FORGE_COAL));
        case CARD_CHEF_HAT: return "Makes a human a cook, who bakes bread in a bakery.";
        case CARD_COOK: return "Bakes bread when there is flour in a bakery.";
        case CARD_BAKERY: return TextFormat("A cook bakes %g flour into 1 bread here.", SettingGet(SET_BREAD_FLOUR));
        case CARD_HUMAN: return "Drag it onto the well, a plot or a recipe.";
        case CARD_FARMER: return "Plants and harvests without help. Give it water and seeds.";
        case CARD_MULE: return "Carries the harvest of a field next to it.";
        case CARD_RABBIT: return "Eats weeds. Turns carrots into fertilizer.";
        case CARD_COW: return TextFormat("Turns 1 corn into %g fertilizer. Lives in a stable.", SettingGet(SET_COW_FERTILIZER));
        case CARD_HORSE: return "A fast mule that also carries wood and water.";
        case CARD_WAREHOUSE: return "Stores crops.";
        case CARD_SEED_VAULT: return "Stores seeds.";
        case CARD_WELL: return "A second place to fetch water.";
        case CARD_HOUSE: return "Brings 1 more human.";
        case CARD_MILL: return TextFormat("Grinds %g wheat into 1 flour.", SettingGet(SET_FLOUR_WHEAT));
        case CARD_STABLE: return "Has room for 2 cows or horses.";
        default: return "";
    }
}

static const char *HumanNote(const Human *human)
{
    const char *name = CARD_NAMES[human->job];
    if (human->hopLeft > 0) return TextFormat("%s, on the way.", name);
    if (human->on < 0) return TextFormat("%s. Waiting for work.", name);
    const Stack *stack = &farm.stacks[human->on];
    if (StackIsAnimal(stack)) return TextFormat("%s, riding the %s.", name, TextToLower(CARD_NAMES[stack->cards[0]]));
    if (human->making != CARD_NONE) return TextFormat("%s, making %s%s.", name, (human->making == CARD_CLOTH) ? "" : "a ", TextToLower(CARD_NAMES[human->making]));
    if (stack->cards[0] == CARD_WELL) return TextFormat("%s, fetching water.", name);
    if (stack->cards[0] == CARD_BUCKET) return TextFormat("%s, taking water.", name);
    if (stack->cards[0] == CARD_MILL) return TextFormat("%s, grinding wheat.", name);
    if (stack->cards[0] == CARD_BAKERY) return TextFormat("%s, baking bread.", name);
    if (stack->cards[0] == CARD_SAWMILL) return TextFormat("%s, sawing boards.", name);
    if (stack->cards[0] == CARD_QUARRY) return TextFormat("%s, digging.", name);
    if (stack->cards[0] == CARD_BRICKYARD) return TextFormat("%s, making bricks.", name);
    if (stack->cards[0] == CARD_SMITHY) return TextFormat("%s, making an iron tool.", name);
    if (StackHasWeeds(stack)) return TextFormat("%s, clearing weeds.", name);
    return TextFormat("%s, %s.", name, StackIsRipe(stack) ? "harvesting" : "working on this plot");
}

static const char *AnimalNote(const Animal *animal)
{
    const char *name = CARD_NAMES[animal->card];
    if (animal->card == CARD_RABBIT && animal->target >= 0) return (animal->hopLeft > 0) ? "Rabbit, off to some weeds." : "Rabbit, eating weeds.";
    if (AnimalIsHungry(animal)) return TextFormat("%s. Hungry! Drop %s on it.", name, (animal->card == CARD_COW) ? "corn" : "a carrot");
    if (animal->digesting > 0) return TextFormat("%s. Fertilizer in %.0fs.", name, ceilf(animal->digesting));
    const int left = (int)ceilf(AnimalFood(animal)*(float)SettingGet(SET_HUNGER_TIME));
    return TextFormat("%s. Hungry in %d:%02d.", name, left/60, left%60);
}

// A second line for the card of an animal
static const char *AnimalHint(const Animal *animal)
{
    if (animal->card == CARD_COW) return TextFormat("1 corn becomes %g fertilizer. It also eats from the stable.", SettingGet(SET_COW_FERTILIZER));
    if (animal->card == CARD_RABBIT) return "Eats weeds by itself, and may drop fertilizer. Each carrot becomes 1.";
    return TextFormat("Carries %d of %d cards. Keep it next to a field.", AnimalCarries(animal), AnimalHolds(animal));
}

static const char *SiteNote(int index)
{
    const Stack *stack = &farm.stacks[index];
    const int *stored = stack->buildings[0].stored;
    switch (stack->cards[0]) {
        case CARD_WELL: return TextFormat("A human fetches %g water here, 1 every %gs.", SettingGet(SET_WELL_WATER), SettingGet(SET_WELL_TIME));
        case CARD_BUCKET: return TextFormat("%s with %d of %g water.", (stack->count == 1) ? "Bucket" : TextFormat("%d buckets", stack->count),
            StackWater(stack), stack->count*SettingGet(SET_BUCKET_STORAGE));
        case CARD_MILL: return TextFormat("Mill with %d of %g wheat. %g make 1 flour.", stored[CROP_WHEAT], SettingGet(SET_SITE_STORAGE), SettingGet(SET_FLOUR_WHEAT));
        case CARD_SAWMILL: return TextFormat("Sawmill with %d of %g wood. %g make 1 board.", stored[CROP_WOOD], SettingGet(SET_SITE_STORAGE), SettingGet(SET_BOARD_WOOD));
        case CARD_QUARRY: return TextFormat("A human digs up %g stone here, 1 every %gs.", SettingGet(SET_QUARRY_DIGS), SettingGet(SET_STONE_TIME));
        case CARD_BRICKYARD: return TextFormat("Brickyard with %d of %g stone. %g make 1 brick.", stored[CROP_STONE], SettingGet(SET_SITE_STORAGE), SettingGet(SET_BRICK_STONE));
        case CARD_SMITHY: return TextFormat("Smithy. Iron: %d, coal: %d, hoes: %d, axes: %d. A tool takes %g iron, %g coal.", stored[CROP_IRON], stored[CROP_COAL],
            FarmSiteHolds(stack, CARD_HOE), FarmSiteHolds(stack, CARD_AXE), SettingGet(SET_FORGE_IRON), SettingGet(SET_FORGE_COAL));
        case CARD_BAKERY: return TextFormat("Bakery with %d of %g flour. %g make 1 bread.", stored[CROP_FLOUR], SettingGet(SET_SITE_STORAGE), SettingGet(SET_BREAD_FLOUR));
        case CARD_STABLE: return TextFormat("Stable with %d corn and %d carrots.", stored[CROP_CORN], stored[CROP_CARROT]);
        default: return (stack->count == 1) ? "A human came to live here." : TextFormat("%d houses. A human came to live in each.", stack->count);
    }
}

static const char *SiteHint(int index)
{
    const Stack *stack = &farm.stacks[index];
    if (stack->cards[0] == CARD_STABLE) return "Its animals eat this. Drop corn or carrots on it.";
    if (stack->cards[0] == CARD_HOUSE || FarmWorkerOn(&farm, index) >= 0) return "Drag it to move it.";
    if (stack->cards[0] == CARD_BUCKET) return TextFormat("Fills up within %g cards of a well. Farmers take water out of it.", SettingGet(SET_WELL_REACH));
    if (stack->cards[0] == CARD_MILL) return "Drop wheat on it, then a human.";
    if (stack->cards[0] == CARD_SAWMILL) return "Drop wood on it. Only a carpenter can saw here.";
    if (stack->cards[0] == CARD_QUARRY) return TextFormat("A miner takes %gs, and finds coal and iron with a pickaxe.", SettingGet(SET_MINER_TIME));
    if (stack->cards[0] == CARD_BRICKYARD) return "Drop stone on it. Only a mason can work here.";
    if (stack->cards[0] == CARD_SMITHY) return "Drop iron, coal and a hoe or axe on it, for a blacksmith.";
    if (stack->cards[0] == CARD_BAKERY) return "Drop flour on it. Only a cook can bake here.";
    return "Drag a human onto it.";
}

static void DrawStackStatus(int index)
{
    const Stack *stack = &farm.stacks[index];
    const char *second = "Drag it to move the stack.";
    if (StackIsPlot(stack)) {
        bool field[MAX_STACKS];
        const int plots = FarmField(&farm, index, field);
        if (plots > 1) DrawStatusNote(TextFormat("Shift-drag takes out 1 of %d plots.", plots));
        else DrawStatusNote("Soil next to it makes a field.");
        DrawStatusLine(0, PlotNote(stack), INK);
        const bool empty = StackSeed(stack) == CARD_NONE;
        if (stack->sunCrops > 0) second = TextFormat("Sun for %d %scrop%s%s.", stack->sunCrops, empty ? "more " : "",
            (stack->sunCrops == 1) ? "" : "s", empty ? "" : ", counting this one");
        if (StackHasWeeds(stack)) second = TextFormat("%g%% chance to find a dandelion.", SettingGet(SET_DANDELION_CHANCE));
        else if (empty && stack->fallow > 0) second = TextFormat("Weeds in %.0fs if nothing is planted.", ceil(SettingGet(SET_WEED_TIME) - stack->fallow));
        else if (empty) second = "Drag it to your hand to pick up the soil.";
    } else if (StackIsHuman(stack)) {
        const Human *human = &farm.humans[FarmHumanOf(&farm, index)];
        DrawStatusLine(0, HumanNote(human), INK);
        if (HoldsTool(human)) DrawStatusNote("Drag and shake long to drop the tools.");
        else if (HumanCarries(human) > 0) DrawStatusNote("Drag and shake to drop the cards.");
        second = (stack->cards[0] == CARD_FARMER) ? "Harvests when free. Give it water and seeds to plant." :
            (human->job == CARD_MINER) ? ((human->on < 0) ? "Drag it onto a quarry. Give it a hammer or a pickaxe." : "Finds coal and iron with a pickaxe, and rarely a jewel with a hammer.") : (human->job != CARD_HUMAN) ? "Goes to work when a workshop has what it needs." : "Drag it onto a stack to work there.";
    } else if (StackIsAnimal(stack)) {
        const Animal *animal = &farm.animals[FarmAnimalOf(&farm, index)];
        DrawStatusLine(0, AnimalNote(animal), INK);
        second = AnimalHint(animal);
        if (AnimalCarries(animal) > 0) DrawStatusNote("Drag and shake it to drop its cards.");
    } else if (IsSiteCard(stack->cards[0])) {
        DrawStatusLine(0, SiteNote(index), INK);
        second = SiteHint(index);
        if (StackWater(stack) > 0) DrawStatusNote("Drag and shake it to empty it.");
    } else if (StackIsPile(stack)) {
        const Card makes = StackRecipe(stack);
        DrawStatusLine(0, (makes == CARD_NONE || FarmWorkerOn(&farm, index) >= 0) ? TextFormat("%d loose card%s.", stack->count, (stack->count == 1) ? "" : "s")
            : TextFormat("Put a human here to make a %s.", TextToLower(CARD_NAMES[makes])), INK);
        second = (stack->count == 1) ? CardUse(stack->cards[0]) : "Drag a card to take it and all cards on top of it.";
    } else {
        const int card = StackedCardAt(index, ToBoard(GetMousePosition()));
        const Card building = stack->cards[card];
        const char *things = (building == CARD_SEED_VAULT) ? "seeds" : "crops";
        const int stored = BuildingStored(stack, card);
        const char *note = TextFormat("%s with %d of %d %s.", CARD_NAMES[building], stored, BuildingStorage(building), things);
        second = (stored > 0) ? TextFormat("Drag to move it. Shift-drag to pull out %g.", SettingGet(SET_SHIFT_CARDS))
                              : TextFormat("Drop %s on it to store them.", things);
        DrawStatusLine(0, note, INK);
    }
    DrawStatusLine(1, second, INK_SOFT);
}

static void DrawHandStatus(Card card)
{
    const int coins = CardCoins(card);
    const char *worth = (coins > 0) ? TextFormat(", worth %d coin%s", coins, (coins == 1) ? "" : "s") : "";
    DrawStatusLine(0, TextFormat("%s%s. %d in your hand.", CARD_NAMES[card], worth, HandCount(card)), INK);
    DrawStatusLine(1, CardUse(card), INK_SOFT);
}

// Says what is under the pointer in the market or the recipes. Returns false if there is nothing.
static bool DrawShopStatus(void)
{
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i <= GOODS_COUNT; i++) {
        if (!CheckCollisionPointRec(mouse, MarketRect(i))) continue;
        if (i < GOODS_COUNT) {
            const char *problem = FarmCheckBuy(&farm, GOODS[i]);
            DrawStatusLine(0, (problem == NULL) ? TextFormat("%s. Click to buy 1.", CARD_NAMES[GOODS[i]]) : TextFormat("%s. %s.", CARD_NAMES[GOODS[i]], problem), INK);
            DrawStatusLine(1, CardUse(GOODS[i]), INK_SOFT);
        } else {
            static const char *const NEXT[MARKET_LEVELS + 1] = { "Unlocks carrots, apples and sun.", "Unlocks tools, cherry trees, oak trees and flax.",
                "Unlocks cows and horses. They need a stable.", "The market sells everything it can." };
            DrawStatusLine(0, NEXT[farm.marketLevel], INK);
        }
        return true;
    }
    if (CheckCollisionPointRec(mouse, RecipePageRect())) {
        DrawStatusLine(0, (recipePage == 0) ? "Click for the recipes of the crafts." : "Click for the recipes of the farm.", INK);
        return true;
    }
    const int i = RecipeAt(mouse);
    if (i >= 0) {
        DrawStatusLine(0, TextFormat("%s. %s", CARD_NAMES[RECIPES[i]], CardUse(RECIPES[i])), INK);
        DrawStatusLine(1, farm.allFree ? "Click to get it for free while Admin is open." : "Pile up these cards on the board, then add a human.", INK_SOFT);
        return true;
    }
    return false;
}

static void DrawStatus(void)
{
    Card building;
    int stack;
    if (messageLeft > 0) DrawStatusLine(0, message, messageColor);
    else if (DrawShopStatus()) return;
    else if (CheckCollisionPointRec(GetMousePosition(), DiscardRect()))
        DrawStatusLine(0, "Drop spare seeds or crops here for coins.", INK);
    else if ((building = StorageAt(GetMousePosition())) != CARD_NONE) {
        DrawStatusLine(0, TextFormat("All the %s in your %ss.", (building == CARD_SEED_VAULT) ? "seeds" : "crops", TextToLower(CARD_NAMES[building])), INK);
        DrawStatusLine(1, TextFormat("Drag to pull out 1. Shift-drag to pull out %g.", SettingGet(SET_SHIFT_CARDS)), INK_SOFT);
    }
    else if (hoveredCard >= 0 && hoveredCard < handCount) DrawHandStatus(hand[hoveredCard].card);
    else if (OnBoard(GetMousePosition()) && (stack = StackAt(ToBoard(GetMousePosition()))) >= 0) DrawStackStatus(stack);
    else {
        DrawStatusLine(0, "Humans do the work. Put one on the well, a plot or a pile.", INK_SOFT);
        DrawStatusLine(1, "Scroll to zoom, drag the grass to move around. Space: pause    1, 2, 3: speed", INK_SOFT);
    }
}

// A number at the right of a card on the board
static void DrawCardCount(Vector2 corner, const char *text)
{
    const Vector2 place = ToScreen((Vector2){ corner.x + BOARD_CARD_WIDTH, corner.y });
    const float width = MeasureText(text, 20) + 16.0f;
    const float x = fminf(place.x + 6, VIEW.x + VIEW.width - width);
    const float y = Clamp(place.y - 6, VIEW.y, VIEW.y + VIEW.height - 28);
    DrawRectangleRounded((Rectangle){ x, y, width, 28 }, 0.4f, 6, INK);
    DrawText(text, (int)x + 8, (int)y + 4, 20, PAPER);
}

// How many cards you take from the stack under the pointer, or have just taken from one
static void DrawStackCount(void)
{
    const Vector2 mouse = GetMousePosition();
    if (!OnBoard(mouse) || panning) return;
    const int index = (dragged == CARD_NONE) ? StackAt(ToBoard(mouse)) : draggedStack;
    if (index < 0 || farm.stacks[index].count < 2) return;
    const Stack *stack = &farm.stacks[index];
    if (!StackSplits(stack)) return;
    if (dragged != CARD_NONE) {
        DrawCardCount(DraggedShown(), TextFormat("%d", stack->count - draggedFirst));
        return;
    }
    const int first = StackedCardAt(index, ToBoard(mouse));
    const Rectangle card = StackedCardRect(stack, stackShown[index], first);
    DrawCardCount((Vector2){ card.x, card.y }, TextFormat("%d of %d", stack->count - first, stack->count));
}

static void DrawDraggedCards(void)
{
    if (dragged == CARD_NONE) return;
    const Vector2 mouse = GetMousePosition();
    // The open discard pile shows what will happen, so don't cover it.
    const bool sellable = (draggedStack >= 0) ? DraggedCoins() > 0 : FarmCheckDiscard(&farm, dragged) == NULL;
    if (sellable && CheckCollisionPointRec(mouse, DiscardRect())) return;
    if (draggedStack >= 0 && draggedPlots[draggedStack]) {
        BeginBoard();
        DrawFields(true);
        for (int i = 0; i < MAX_STACKS; i++) if (draggedPlots[i]) DrawBoardStack(i);
        for (int i = 0; i < farm.humanCount; i++) if (IsOnDragged(i)) DrawBoardStack(farm.humans[i].stack);
        EndBoard();
        return;
    }
    if (draggedStack >= 0 && IsDraggedStable(draggedStack)) {
        BeginBoard();
        DrawPen(draggedStack);
        DrawStackCards(&farm.stacks[draggedStack], 0, 0, stackShown[draggedStack]);
        for (int i = 0; i < farm.animalCount; i++) if (IsInDraggedStable(i)) DrawBoardStack(farm.animals[i].stack);
        for (int i = 0; i < farm.humanCount; i++) if (IsOnDragged(i)) DrawBoardStack(farm.humans[i].stack);
        EndBoard();
        return;
    }
    // It looks like a card on the board as soon as it is that small.
    if (draggedPose.scale < BoardScale()*1.1f) {
        Stack loose = { .count = draggedAmount, .applied = 1 };
        for (int i = 0; i < draggedAmount; i++) loose.cards[i] = dragged;
        const Stack *stack = (draggedStack >= 0) ? &farm.stacks[draggedStack] : &loose;
        BeginBoard();
        DrawGrownCards(stack, (draggedStack >= 0) ? draggedFirst : 0, stack->count - 1, DraggedShown(), 1 - snapped);
        if (OnBoard(mouse)) DrawRopes(true);
        EndBoard();
        return;
    }
    SmoothText(true);
    for (int i = draggedAmount - 1; i >= 0; i--) {
        HandCard pose = draggedPose;
        pose.position.x -= i*12*pose.scale;
        DrawHandCard(&pose, true);
    }
    SmoothText(false);
}

static void DrawGame(void)
{
    ClearBackground(PANEL);

    DrawBoard();
    if (paused) {
        DrawRectangleLinesEx((Rectangle){ VIEW.x - 6, VIEW.y - 6, VIEW.width + 12, VIEW.height + 12 }, 6, BAD);
        DrawRectangleRounded((Rectangle){ VIEW.x + VIEW.width/2 - 60, 4, 120, 32 }, 0.4f, 6, BAD);
        DrawTextCentered("Paused", VIEW.x + VIEW.width/2, 11, 20, WHITE);
    }

    DrawText("Farming Cards", SIDE_X, 10, 30, LEAF_DARK);
    DrawSpeedButton(0, paused ? "Paused" : "Pause", paused);
    for (int i = 0; i < SPEED_COUNT; i++)
        DrawSpeedButton(i + 1, TextFormat("%gx", SettingGet(SET_SPEED_NORMAL + i)),
            !paused && speed == (Speed)i);
    DrawPurse();
    for (int i = 0; i <= GOODS_COUNT; i++) DrawMarketItem(i);
    for (int i = 0; i < RECIPE_COUNT; i++) if (i/RECIPES_SHOWN == recipePage) DrawRecipe(i);
    const Rectangle page = RecipePageRect();
    DrawRectangleRounded(page, 0.12f, 6, ColorBrightness(LEAF, 0.5f));
    DrawRectangleRoundedLinesEx(page, 0.12f, 6, 2, CheckCollisionPointRec(GetMousePosition(), page) ? SUN : LEAF_DARK);
    DrawTextCentered((recipePage == 0) ? "Crafts >" : "< Farm", page.x + page.width/2, page.y + 17, 10, INK);
    for (int i = 0; i < BUILDING_COUNT; i++) DrawStorage(BUILDINGS[i]);
    DrawDiscardPile();
    DrawStatus();
    DrawHand();
    DrawPopups();
    DrawCoinPopup();
    DrawDraggedCards();
    DrawStackCount();
}

// ---------------------------------------------------------------- Main loop

static void NewFarm(void)
{
    const bool allFree = farm.allFree;      // The admin panel stays open
    FarmReset(&farm, (unsigned int)time(NULL));
    farm.allFree = allFree;
    HistoryReset(&history, &farm);
    for (int i = 0; i < POPUP_COUNT; i++) popups[i].age = POPUP_SECONDS;
    coinPopup.age = POPUP_SECONDS;
    memset(hopBefore, 0, sizeof hopBefore);
    memset(animalHopBefore, 0, sizeof animalHopBefore);
    flightCount = 0;
    for (int i = 0; i < MAX_STACKS; i++) stackShown[i] = (Vector2){ farm.stacks[i].x, farm.stacks[i].y };
    ResetCamera();
    lastDiscarded = CARD_NONE;
    dragged = CARD_NONE;
    draggedFromStorage = false;
    draggedStack = -1;
    handCount = 0;
    hoveredCard = -1;
    messageLeft = 0;
}

static void UpdateDrawFrame(void)
{
    const float seconds = fminf(GetFrameTime(), MAX_FRAME_SECONDS);

    HandleInput();
    MoveCamera(seconds);
    ShakeDragged(GetMousePosition(), seconds);
    if (!paused) {
        FarmUpdate(&farm, seconds*(float)SettingGet(SET_SPEED_NORMAL + speed));
        HistoryUpdate(&history, &farm);
    }
    ReportEvents();

    UpdateHand(seconds);
    UpdateBoard(seconds);
    UpdateFlights(seconds);

    // Messages keep running while paused, so they use real time.
    for (int i = 0; i < POPUP_COUNT; i++) popups[i].age += seconds;
    coinPopup.age += seconds;
    messageLeft -= seconds;

    BeginDrawing();
    DrawGame();
    EndDrawing();
}

#if defined(PLATFORM_WEB)
// Called by the admin panel in web/shell.html.

EMSCRIPTEN_KEEPALIVE const char *AdminSettingsJson(void)
{
    static char json[32768];
    int length = 0;
    for (int i = 0; i < SET_COUNT; i++) {
        const Setting *s = SettingInfo(i);
        length += snprintf(json + length, sizeof json - length,
            "%s{\"key\":\"%s\",\"group\":\"%s\",\"label\":\"%s\",\"unit\":\"%s\","
            "\"min\":%g,\"max\":%g,\"step\":%g,\"initial\":%g,\"value\":%g}",
            i ? "," : "[", s->key, s->group, s->label, s->unit, s->min, s->max, s->step, s->initial, s->value);
    }
    snprintf(json + length, sizeof json - length, "]");
    return json;
}

// Returns the value in use, which is limited to the allowed range.
EMSCRIPTEN_KEEPALIVE double AdminSet(int id, double value)
{
    SettingSet(id, value);
    return SettingGet(id);
}

EMSCRIPTEN_KEEPALIVE void AdminNewFarm(void)
{
    NewFarm();
}

// Everything is free while the panel is open.
EMSCRIPTEN_KEEPALIVE void AdminOpen(int open)
{
    farm.allFree = open != 0;
}

EMSCRIPTEN_KEEPALIVE void AdminGive(int coins, int cropsOfEach)
{
    FarmGive(&farm, coins, cropsOfEach);
}

// The history as JSON:
// {"times":[...],
//  "views":[{"name","charts":[{"name","series":[{"name","values":[...]}]}]}],
//  "trades":[{"sold","chart","line","name","values":[...],"coins":[...]}]}
// The values are totals. A trade belongs to a line of a chart, or to no chart. Things never traded are left out.
// A new crop or tool shows up in it by itself.

#define HISTORY_SERIES (3*(2*CROP_COUNT + 1) + CARD_COUNT + TOOL_COUNT + 2*2*CARD_COUNT)
#define JSON_NAMES 100      // Room for the text around the numbers of one series

static char historyJson[(HISTORY_SERIES + 1)*((HISTORY_SAMPLES + 1)*12 + JSON_NAMES)];  // A number and its comma take up to 12
static int historyLength;
static Sample historyNow;       // Added to the end, so the graph is always up to date

static void Json(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int room = (int)sizeof historyJson - historyLength;
    const int length = vsnprintf(historyJson + historyLength, room, format, arguments);
    va_end(arguments);
    historyLength += (length < room) ? length : room - 1;
}

// first is this number in the first sample. The other samples have it at the same place.
static int NowValue(const int *first)
{
    return *(const int *)((const char *)&historyNow + ((const char *)first - (const char *)&history.samples[0]));
}

static void JsonValues(const int *first)
{
    const size_t offset = (size_t)((const char *)first - (const char *)&history.samples[0]);
    Json("[");
    for (int i = 0; i < history.count; i++) Json("%d,", *(const int *)((const char *)&history.samples[i] + offset));
    Json("%d]", NowValue(first));
}

static void JsonSeries(const char *name, const int *first)
{
    Json("{\"name\":\"%s\",\"values\":", name);
    JsonValues(first);
    Json("}");
}

static void JsonTrade(const char *name, bool sold, const char *chart, int line, const Trade *first)
{
    if (NowValue(&first->count) == 0) return;
    if (historyJson[historyLength - 1] != '[') Json(",");
    Json("{\"sold\":%s,\"chart\":\"%s\",\"line\":%d,\"name\":\"%s\",\"values\":",
        sold ? "true" : "false", chart, line, name);
    JsonValues(&first->count);
    Json(",\"coins\":");
    JsonValues(&first->coins);
    Json("}");
}

static void JsonCardTrades(bool sold, const Trade first[CARD_COUNT])
{
    for (int card = 0; card < CARD_COUNT; card++) {
        const char *chart = IsCropCard(card) ? "Crops" : IsSeedCard(card) ? "Seeds" : "";
        JsonTrade(CARD_NAMES[card], sold, chart, chart[0] ? (int)CardCrop(card) : 0, &first[card]);
    }
}

static void JsonGoods(const char *view, const Goods *first)
{
    Json("{\"name\":\"%s\",\"charts\":[{\"name\":\"Crops\",\"series\":[", view);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        if (crop > 0) Json(",");
        JsonSeries(CROP_NAMES[crop], &first->crops[crop]);
    }
    Json("]},{\"name\":\"Seeds\",\"series\":[");
    for (int crop = 0; crop < CROP_PLANTED_COUNT; crop++) {
        if (crop > 0) Json(",");
        JsonSeries(SEED_NAMES[crop], &first->seeds[crop]);
    }
    Json("]},{\"name\":\"Coins\",\"series\":[");
    JsonSeries("Coins", &first->coins);
    Json("]}");
}

EMSCRIPTEN_KEEPALIVE const char *AdminHistoryJson(void)
{
    static const Card FIELD_CARDS[] = { CARD_SOIL, CARD_WATER, CARD_SUN, CARD_FERTILIZER };
    const Sample *first = &history.samples[0];
    historyNow = HistorySample(&farm);
    historyLength = 0;

    Json("{\"times\":[");
    for (int i = 0; i < history.count; i++) Json("%.1f,", history.samples[i].time);
    Json("%.1f],\"views\":[", historyNow.time);
    JsonGoods("Owned", &first->owned);
    Json("]},");
    JsonGoods("Gained", &first->gained);
    Json("]},");
    JsonGoods("Used", &first->used);
    Json(",{\"name\":\"Cards\",\"series\":[");
    for (int i = 0; i < (int)(sizeof FIELD_CARDS/sizeof FIELD_CARDS[0]); i++) {
        if (i > 0) Json(",");
        JsonSeries(CARD_NAMES[FIELD_CARDS[i]], &first->cardsUsed[FIELD_CARDS[i]]);
    }
    Json("]},{\"name\":\"Plots worked with tools\",\"series\":[");
    for (int tool = 0; tool < TOOL_COUNT; tool++) {
        if (tool > 0) Json(",");
        JsonSeries(TOOL_NAMES[tool], &first->toolPlotsUsed[tool]);
    }
    Json("]}]}],\"trades\":[");
    JsonCardTrades(true, first->trades.sold);
    JsonCardTrades(false, first->trades.bought);
    Json("]}");
    return historyJson;
}
#endif

int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);  // Smooth edges for the tilted cards
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Farming Cards");
    SetExitKey(KEY_NULL);
    SpritesLoad();
    NewFarm();

#if defined(PLATFORM_WEB)
    // The browser owns the main loop and calls us once per frame.
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) UpdateDrawFrame();
#endif

    SpritesUnload();
    CloseWindow();
    return 0;
}
