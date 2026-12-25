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

#define BOARD_X 9
#define BOARD_Y 8

#define SIDE_X 616
#define SIDE_WIDTH 648
#define STATUS_Y 476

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
#define DRAGGED_SCALE ((float)BOARD_CARD_WIDTH/HAND_CARD_WIDTH)     // Away from the hand, as big as on the board
#define SNAP_DISTANCE 22.0f     // How far a dragged card can be from a stack and still snap to it, in pixels
#define GROWTH 0.06f            // How much bigger the selected cards are

#define MAX_FRAME_SECONDS 0.1f  // So a tab that was in the background doesn't jump ahead
#define POPUP_SECONDS 1.4f
#define MESSAGE_SECONDS 2.5f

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
static const Color WEED = { 152, 178, 48, 255 };
static const Color WATER = { 70, 150, 214, 255 };
static const Color SUN = { 255, 196, 40, 255 };
static const Color BAD = { 206, 66, 48, 255 };

typedef enum { SPEED_NORMAL, SPEED_FAST, SPEED_SUPER, SPEED_COUNT } Speed;

typedef struct {
    Vector2 position;
    float age;
    Harvest harvest;
} Popup;

typedef struct {
    float age;
    int coins;
} CoinPopup;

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
static HandCard draggedPose;
static Vector2 dragOffset;          // From the pointer to the middle of the dragged card
static Vector2 dragStart;
static int snapStack = -1;          // The stack that the dragged card snaps to, or -1
static Vector2 snapPlace;           // On the screen. Stays set while the card leaves.
static float snapped = 0;           // 0 is at the pointer, 1 is in the stack
static Vector2 stackShown[MAX_STACKS];  // Where each stack is drawn. It slides from there to its place.
static HandCard hand[HAND_CARDS_DRAWN];     // Sorted by type, see HAND_ORDER
static float handOffsets[HAND_CARDS_DRAWN]; // Along the arch, from the middle
static float handRadius = HAND_MIN_RADIUS;
static int handCount = 0;
static int hoveredCard = -1;        // Index in hand, or -1
static bool harvesting = false;     // The mouse went down on the board and is still held
static float stackGrown[MAX_STACKS];    // 0 to 1, for the selected cards
static int stackGrownFirst[MAX_STACKS]; // The lowest selected card
static bool hadWeeds[MAX_STACKS];   // In the last frame
static int dandelionsFound;         // Until the last frame
static Popup popups[CROP_COUNT];    // One per crop, so sweeping over a row stays readable
static CoinPopup coinPopup;
static Card lastDiscarded = CARD_NONE;     // On top of the discard pile
static char message[96] = "";
static Color messageColor;
static float messageLeft = 0;

static const char *const CARD_NAMES[CARD_COUNT] = { "Soil", "Wheat seed", "Corn seed", "Apple seed", "Water", "Sun", "Shovel",
    "Wheat", "Corn", "Apple", "Dandelion", "Warehouse", "Seed vault" };
// The hand sorts itself in this order: cards that never run out, seeds, then harvested crops.
static const Card HAND_ORDER[] = { CARD_SOIL, CARD_WATER, CARD_SUN, CARD_SHOVEL, CARD_WHEAT_SEED, CARD_CORN_SEED, CARD_APPLE_SEED,
    CARD_WHEAT, CARD_CORN, CARD_APPLE, CARD_DANDELION };
#define HAND_TYPES ((int)(sizeof HAND_ORDER/sizeof HAND_ORDER[0]))
static const char *const TOOL_NAMES[TOOL_COUNT] = { "Watering can", "Hoe", "Sickle" };
static const char *const CROP_NAMES[CROP_COUNT] = { "Wheat", "Corn", "Apple", "Dandelion" };
static const char *const PLANT_NAMES[CROP_PLANTED_COUNT] = { "Wheat", "Corn", "Apple tree" };
static const char *const SPEED_NAMES[SPEED_COUNT] = { "Normal", "Fast", "Super" };

// ---------------------------------------------------------------- Layout

// From the top of a card
#define TITLE_Y 9
#define NOTE_Y 69

// The shop has rows of 3 slots: the tools, then the market and the buildings, then what they store and the discard pile.
static Rectangle SlotRect(int slot)
{
    return (Rectangle){ SIDE_X + (slot%3)*220.0f, 146 + (slot/3)*108.0f, 208, 96 };
}

static Rectangle ToolRect(int tool)
{
    return SlotRect(tool);
}

static Rectangle MarketRect(void)
{
    return SlotRect(3);
}

static Rectangle BuildingRect(Card building)
{
    return SlotRect((building == CARD_SEED_VAULT) ? 5 : 4);
}

// Buys more of a tool you already own. The rest of its card turns it on and off.
static Rectangle ToolBuyRect(int tool)
{
    const Rectangle card = ToolRect(tool);
    return (Rectangle){ card.x + card.width - 102, card.y + 33, 94, 30 };
}

static Rectangle DiscardRect(void)
{
    return SlotRect(8);
}

// What a building stores, below its card in the shop
static Rectangle StorageRect(Card building)
{
    return SlotRect((building == CARD_SEED_VAULT) ? 7 : 6);
}

// How many kinds a building stores. Every crop goes in a warehouse, but not every crop has seeds.
static int StoredKinds(Card building)
{
    return (building == CARD_SEED_VAULT) ? CROP_PLANTED_COUNT : CROP_COUNT;
}

static Rectangle StoredRect(Card building, Crop crop)
{
    const Rectangle area = StorageRect(building);
    const float width = area.width/StoredKinds(building);
    return (Rectangle){ area.x + (int)crop*width, area.y, width, area.height };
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
    return (Rectangle){ SIDE_X + button*165.0f, 56, 153, 44 };
}

static const Rectangle BOARD = { BOARD_X, BOARD_Y, BOARD_WIDTH, BOARD_HEIGHT };

// The place of one card in a stack that has its top left corner there. Only the last card shows completely.
static Rectangle StackedCardRect(Vector2 corner, int index)
{
    return (Rectangle){ corner.x, corner.y + index*STACK_STEP, BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT };
}

// Where the front card of a building shows how much it has of a crop
static Rectangle StoredColumn(Rectangle card, Card building, Crop crop)
{
    const float width = (card.width - 6)/StoredKinds(building);
    return (Rectangle){ card.x + 3 + (int)crop*width, card.y + STACK_STEP, width, card.height - STACK_STEP };
}

// Around the cards of a stack, on the screen
static Rectangle StackRect(int index)
{
    const Stack *stack = &farm.stacks[index];
    return (Rectangle){ BOARD_X + stack->x, BOARD_Y + stack->y, BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT + (stack->count - 1)*(float)STACK_STEP };
}

// Returns the stack under the point, or -1.
static int StackAt(Vector2 point)
{
    for (int i = 0; i < MAX_STACKS; i++)
        if (farm.stacks[i].count > 0 && CheckCollisionPointRec(point, StackRect(i))) return i;
    return -1;
}

// Returns which card of the stack is under the point.
static int StackedCardAt(int index, Vector2 point)
{
    const int card = (int)((point.y - StackRect(index).y)/STACK_STEP);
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

static bool IsUnlimitedCard(Card card)
{
    return card == CARD_SOIL || card == CARD_WATER || card == CARD_SUN || card == CARD_SHOVEL;
}

// Cards of one type in the hand, without the ones being dragged. A card that never runs out is there once.
static int HandCount(Card card)
{
    const int count = IsUnlimitedCard(card) ? 1 : FarmInHand(&farm, card);
    return count - ((dragged == card && draggedStack < 0) ? draggedAmount : 0);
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
    if (CheckCollisionPointRec(point, BOARD)) return -1;    // A raised card can reach over the board.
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
    dragStart = mouse;
    snapStack = -1;
    snapped = 0;
}

// Takes a card from a pile or from buildings with the ones above it, or a whole plot.
static void DragFromBoard(int index, Vector2 mouse)
{
    const Stack *stack = &farm.stacks[index];
    draggedStack = index;
    draggedFirst = StackIsPlot(stack) ? 0 : StackedCardAt(index, mouse);
    const Rectangle card = StackedCardRect(stackShown[index], draggedFirst);
    StartDrag(stack->cards[draggedFirst], 1, (HandCard){ .position = Middle(card), .scale = DRAGGED_SCALE }, mouse);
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
    StartDrag(pose.card, IsUnlimitedCard(pose.card) ? 1 : DragAmount(FarmInHand(&farm, pose.card)), pose, mouse);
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
        (HandCard){ .position = mouse, .scale = DRAGGED_SCALE }, mouse);
}

// The crop under the pointer on the front card, if there is any in the building. Otherwise the one it has most of.
static Crop StoredCropAt(int stack, int index, Vector2 mouse)
{
    const int *stored = farm.stacks[stack].buildings[index].stored;
    const Rectangle area = StackRect(stack);
    const Vector2 corner = { area.x, area.y };
    if (index == farm.stacks[stack].count - 1 && mouse.y > area.y + index*STACK_STEP + STACK_STEP)
        for (int crop = 0; crop < CROP_COUNT; crop++)
            if (stored[crop] > 0 && CheckCollisionPointRec(mouse, StoredColumn(StackedCardRect(corner, index), farm.stacks[stack].cards[index], crop))) return crop;
    Crop most = 0;
    for (int crop = 1; crop < CROP_COUNT; crop++) if (stored[crop] > stored[most]) most = crop;
    return most;
}

static void DragFromBuilding(int index, Vector2 mouse)
{
    const Stack *stack = &farm.stacks[index];
    const int building = StackedCardAt(index, mouse);
    const char *name = TextToLower(CARD_NAMES[stack->cards[building]]);
    if (StackProgress(stack, building) < 1) ShowMessage(TextFormat("This %s is still being built", name));
    else if (BuildingStored(stack, building) == 0) ShowMessage(TextFormat("This %s is empty", name));
    else {
        const Crop crop = StoredCropAt(index, building, mouse);
        DragFromStorage(index, building, StoredCard(stack->cards[building], crop), stack->buildings[building].stored[crop], mouse);
    }
}

// Starts dragging a card that isn't in the hand: a new building, or a crop or seed from storage.
static void DragFromShop(Vector2 mouse)
{
    const HandCard pose = { .position = mouse, .scale = DRAGGED_SCALE };
    for (int i = 0; i < BUILDING_COUNT; i++) {
        const Card building = BUILDINGS[i];
        if (CheckCollisionPointRec(mouse, BuildingRect(building))) {
            if (FarmCheckHave(&farm, building) == NULL) StartDrag(building, 1, pose, mouse);
            else ShowMessage(TextFormat("A %s costs %g %s and %g coins", TextToLower(CARD_NAMES[building]),
                SettingGet(BuildingSetting(building, SET_WAREHOUSE_CORN)), (building == CARD_SEED_VAULT) ? "wheat" : "corn",
                SettingGet(BuildingSetting(building, SET_WAREHOUSE_COINS))));
        }
        for (int crop = 0; crop < StoredKinds(building); crop++) {
            const Card card = StoredCard(building, crop);
            const int stored = FarmStored(&farm, card);
            if (stored > 0 && CheckCollisionPointRec(mouse, StoredRect(building, crop))) DragFromStorage(-1, 0, card, stored, mouse);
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
    const float scale = (draggedStack >= 0 || !OverHand(mouse)) ? DRAGGED_SCALE : 1;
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

// Where the lowest dragged card would lie if it didn't snap: its top left corner, at the size of the board
static Vector2 DraggedCorner(void)
{
    return (Vector2){ draggedPose.position.x - BOARD_CARD_WIDTH/2.0f, draggedPose.position.y - BOARD_CARD_HEIGHT/2.0f };
}

// Seeds and crops go into a building instead of on top of it.
static bool IsStoring(int target)
{
    return StackIsBuildings(&farm.stacks[target]) && !IsBuildingCard(dragged);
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
    // Soil and whole plots never go on a stack. They move beside it.
    if (dragged == CARD_NONE || dragged == CARD_SOIL || !CheckCollisionPointRec(GetMousePosition(), BOARD)) return -1;

    const Vector2 corner = DraggedCorner();
    int target = -1;
    float best = INFINITY;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm.stacks[i].count == 0 || (i == draggedStack && draggedFirst == 0)) continue;
        // So do buildings, except on each other.
        if (IsBuildingCard(dragged) && !StackIsBuildings(&farm.stacks[i])) continue;
        // Anywhere from the first card of the stack to the place for the next one
        const Rectangle area = StackRect(i);
        const int next = (i == draggedStack) ? draggedFirst : farm.stacks[i].count;
        const float bottom = area.y + next*(float)STACK_STEP;
        const float x = corner.x - area.x;
        const float y = corner.y - fmaxf(area.y, fminf(corner.y, bottom));
        float distance = hypotf(x, y);
        if (IsStoring(i) && CheckCollisionPointRec(GetMousePosition(), area)) distance = 0;
        if (distance > SNAP_DISTANCE) continue;
        if (CheckDrop(i) != NULL) distance += SNAP_DISTANCE;
        if (distance >= best) continue;
        best = distance;
        target = i;
    }
    return target;
}

static void UpdateBoard(float seconds)
{
    for (int i = 0; i < MAX_STACKS; i++) {
        if (farm.stacks[i].count == 0) continue;
        stackShown[i].x = Ease(stackShown[i].x, BOARD_X + farm.stacks[i].x, 18, seconds);
        stackShown[i].y = Ease(stackShown[i].y, BOARD_Y + farm.stacks[i].y, 18, seconds);
    }

    // The cards that a click would take or harvest grow a bit.
    bool selected[MAX_STACKS] = { false };
    const Vector2 mouse = GetMousePosition();
    const int hovered = (dragged == CARD_NONE && CheckCollisionPointRec(mouse, BOARD)) ? StackAt(mouse) : -1;
    if (hovered >= 0) {
        int targets[MAX_STACKS];
        const int count = FarmTargets(&farm, hovered, CARD_NONE, targets);
        for (int i = 0; i < count; i++) selected[targets[i]] = true;
        selected[hovered] = true;
        stackGrownFirst[hovered] = StackIsPlot(&farm.stacks[hovered]) ? 0 : StackedCardAt(hovered, mouse);
    }
    for (int i = 0; i < MAX_STACKS; i++) stackGrown[i] = Ease(stackGrown[i], selected[i] ? 1 : 0, 20, seconds);

    const int target = DropTarget();
    snapStack = (target >= 0 && CheckDrop(target) == NULL) ? target : -1;
    const bool snaps = snapStack >= 0 && !IsStoring(snapStack);
    if (snaps) {
        const int place = (snapStack == draggedStack) ? draggedFirst : farm.stacks[snapStack].count;
        const Rectangle card = StackedCardRect(stackShown[snapStack], place);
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
    int count = draggedAmount;
    if (all) count += draggedFromStorage ? LeftInStorage() : HandCount(dragged);
    const int most = IsSeedCard(dragged) ? farm.seeds[CardCrop(dragged)] - 1 : count;   // The last seed stays
    return (count < most) ? count : most;
}

static void SelectSpeed(Speed selected)
{
    speed = selected;
    paused = false;
}

static void PressTool(Tool tool, bool buyMore)
{
    static const char *const BOUGHT[TOOL_COUNT] = {
        "Bought. Water now covers more plots.",
        "Bought. Seeds now cover more plots.",
        "Bought. Harvests now cover more plots.",
    };
    const bool owned = farm.tools[tool] != TOOL_FOR_SALE;
    if (owned && !buyMore) FarmToggleTool(&farm, tool);
    else if (FarmBuyTool(&farm, tool))
        ShowGoodMessage(owned ? TextFormat("Bought. It now has %d plots left.", farm.toolPlots[tool]) : BOUGHT[tool]);
    else ShowMessage(TextFormat("This costs %d coins. Discard crops to earn some.", ToolCoins(tool)));
}

static void PressMarket(void)
{
    if (FarmBuyAppleSeed(&farm)) {
        ShowGoodMessage("Bought 1 apple seed.");
        DealHand(Middle(MarketRect()), DRAGGED_SCALE);
    } else ShowMessage(TextFormat("This costs %g coins. Discard crops to earn some.", SettingGet(SET_APPLE_SEED_PRICE)));
}

// Says so if the tool wore out in the action that just ended.
static void ReportWornTool(Tool tool, ToolState before)
{
    if (tool == TOOL_NONE || before == TOOL_FOR_SALE || farm.tools[tool] != TOOL_FOR_SALE) return;
    ShowMessage(TextFormat("Your %s wore out. A new one costs %d.", TextToLower(TOOL_NAMES[tool]), ToolCoins(tool)));
}

static void HarvestStack(int index)
{
    const ToolState before = farm.tools[TOOL_SICKLE];
    Harvest harvests[CROP_COUNT];
    if (FarmHarvestAround(&farm, index, harvests) == 0) return;
    ReportWornTool(TOOL_SICKLE, before);

    const Rectangle area = StackRect(index);
    DealHand(Middle(area), 0.25f);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        Harvest harvest = harvests[crop];
        if (harvest.seeds == 0) continue;
        Popup *popup = &popups[crop];
        if (popup->age < POPUP_SECONDS/2) {
            // Quick harvests add up in one popup.
            harvest.seeds += popup->harvest.seeds;
            harvest.yield += popup->harvest.yield;
        }
        *popup = (Popup){ { area.x + area.width/2, area.y - crop*32.0f }, 0, harvest };
    }
}

// Shows what was under weeds that the shovel just cleared.
static void ReportWeeds(void)
{
    const int found = farm.gained.crops[CROP_DANDELION];
    for (int i = 0; i < MAX_STACKS; i++) {
        const bool cleared = hadWeeds[i] && !StackHasWeeds(&farm.stacks[i]);
        hadWeeds[i] = StackHasWeeds(&farm.stacks[i]);
        if (!cleared) continue;
        if (found == dandelionsFound) {
            ShowGoodMessage("Weeds cleared. No dandelion this time.");
            continue;
        }
        const Rectangle area = StackRect(i);
        DealHand(Middle(area), 0.25f);
        popups[CROP_DANDELION] = (Popup){ { area.x + area.width/2, area.y }, 0,
            { .crop = CROP_DANDELION, .yield = found - dandelionsFound } };
    }
    dandelionsFound = found;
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
        if (FarmStackCard(&farm, target, dragged) == 0) break;
}

// Drops cards from the hand, the shop or storage on the board. Returns false if they can't go there.
static bool PlayDragged(void)
{
    const Tool tool = CardTool(dragged);
    const ToolState before = (tool == TOOL_NONE) ? TOOL_FOR_SALE : farm.tools[tool];
    const Vector2 shown = DraggedShown();
    const int target = DropTarget();
    if (target >= 0 && draggedFromStorage && target == storageStack) return false;  // Back where they came from

    const char *problem = (target >= 0) ? CheckDrop(target) : FarmCheckPlace(&farm, dragged);
    if (problem == NULL && target >= 0) {
        FarmStackCard(&farm, target, dragged);
        ReportWornTool(tool, before);
        StackRest(target, 1);
        return true;
    }
    if (problem == NULL) {
        const Vector2 corner = DraggedCorner();
        float x = corner.x - BOARD_X;
        float y = corner.y - BOARD_Y;
        // Room for all of them, so the pile doesn't move while it grows
        FarmFindRoom(&farm, &x, &y, BOARD_CARD_HEIGHT + (draggedAmount - 1)*(float)STACK_STEP, -1);
        const int placed = FarmPlaceCard(&farm, x, y, dragged);
        if (placed >= 0) {
            stackShown[placed] = shown;
            StackRest(placed, 1);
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
    const int moved = FarmMoveCards(&farm, draggedStack, draggedFirst, corner.x - BOARD_X, corner.y - BOARD_Y);
    if (moved >= 0) stackShown[moved] = shown;
    else ShowMessage("There is no room on the board");
}

static void DropFromBoard(Vector2 mouse)
{
    const bool pile = StackIsPile(&farm.stacks[draggedStack]);
    if (CheckCollisionPointRec(mouse, BOARD)) {
        MoveDragged();
        return;
    }
    if (draggedFirst == 0) stackShown[draggedStack] = DraggedShown();
    if (OverHand(mouse)) {
        if (pile) FarmTakeCards(&farm, draggedStack, draggedFirst);
        else ShowMessage("Only loose cards go back into your hand");
    } else if (CheckCollisionPointRec(mouse, DiscardRect())) {
        const int earned = FarmDiscardCards(&farm, draggedStack, draggedFirst);
        if (earned > 0) ShowCoins(earned);
        else if (IsSeedCard(dragged)) ShowMessage("Keep your last seed to plant");
        else if (!pile) ShowMessage(dragged == CARD_SOIL ? "Remove soil with the shovel" : "Buildings can't be removed");
    } else if (StorageAt(mouse) != CARD_NONE) StoreDragged(StorageAt(mouse));
}

static void DropFromHand(Vector2 mouse)
{
    const HandCard pose = draggedPose;
    const Card card = dragged;
    bool played = false;
    bool keep = false;      // In the hand
    const int before = FarmInHand(&farm, card) - draggedAmount;     // Without the dragged ones
    if (CheckCollisionPointRec(mouse, BOARD)) {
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
    // Cards that weren't played slide back from where they were let go. One that never runs out is dealt again.
    if (played && IsUnlimitedCard(card)) DealHandFromBelow();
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
    dragged = CARD_NONE;
    draggedStack = -1;
    DealHand(pose.position, pose.scale);
}

static void HandleInput(void)
{
    const Vector2 mouse = GetMousePosition();
    const bool onBoard = CheckCollisionPointRec(mouse, BOARD);
    const int stack = onBoard ? StackAt(mouse) : -1;
    const bool ripe = stack >= 0 && StackIsRipe(&farm.stacks[stack]);
    // A plot disappears if the shovel finishes while you drag it.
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
        harvesting = onBoard && (stack < 0 || ripe);
        if (stack >= 0 && !ripe) {
            const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (shift && StackIsBuildings(&farm.stacks[stack])) DragFromBuilding(stack, mouse);
            else DragFromBoard(stack, mouse);
        }

        if (CheckCollisionPointRec(mouse, SpeedButtonRect(0))) paused = !paused;
        for (int i = 0; i < SPEED_COUNT; i++)
            if (CheckCollisionPointRec(mouse, SpeedButtonRect(i + 1))) SelectSpeed(i);

        if (hoveredCard >= 0) DragFromHand(hoveredCard, mouse);
        else {
            for (int tool = 0; tool < TOOL_COUNT; tool++)
                if (CheckCollisionPointRec(mouse, ToolRect(tool))) PressTool(tool, CheckCollisionPointRec(mouse, ToolBuyRect(tool)));
            if (CheckCollisionPointRec(mouse, MarketRect())) PressMarket();
            DragFromShop(mouse);
        }
    }

    if (harvesting && ripe) HarvestStack(stack);

    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        harvesting = false;
        if (dragged != CARD_NONE) DropDragged(mouse);
    }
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
    for (int i = 0; i < CROP_COUNT; i++) {
        const Popup *popup = &popups[i];
        if (popup->harvest.seeds + popup->harvest.yield == 0 || popup->age >= POPUP_SECONDS) continue;

        const float alpha = 1 - popup->age/POPUP_SECONDS;
        const bool plural = popup->harvest.yield != 1 && popup->harvest.crop >= CROP_APPLE;
        const char *text = TextFormat("+%d %s%s", popup->harvest.yield, CROP_NAMES[popup->harvest.crop], plural ? "s" : "");
        if (popup->harvest.seeds > 0)
            text = TextFormat("%s  +%d seed%s", text, popup->harvest.seeds, (popup->harvest.seeds == 1) ? "" : "s");
        const float width = MeasureText(text, 20) + 16.0f;
        const float x = fminf(fmaxf(popup->position.x, BOARD_X + width/2), BOARD_X + BOARD_WIDTH - width/2);
        const float y = fmaxf(popup->position.y - 14 - popup->age*24, 6);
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
        case CARD_SHOVEL: DrawIcon(SPRITE_SHOVEL, x, y, size); break;
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_APPLE_SEED:
            DrawCrop(CardCrop(card), x - size/16, y + size*7/16, size, 1);
            DrawSeed(CardCrop(card), x + size*9/32, y + size*11/32, size/4);
            DrawSeed(CardCrop(card), x + size*13/32, y + size*5/32, size/4);
            break;
        case CARD_WHEAT:
        case CARD_CORN:
        case CARD_APPLE:
        case CARD_DANDELION: DrawProduce(CardCrop(card), x, y + size*7/16, size); break;
        case CARD_WAREHOUSE:
        case CARD_SEED_VAULT: DrawBuilding(card, x, y, size, 1); break;
        default: break;
    }
}

static const char *CardNote(Card card)
{
    if (card == CARD_SUN) return TextFormat("%gx, %g crop%s", SettingGet(SET_SUN_BOOST), SettingGet(SET_SUN_CROPS),
        (SettingGet(SET_SUN_CROPS) == 1) ? "" : "s");
    if (card == CARD_SHOVEL) return "Clears land";
    if (IsCropCard(card)) return TextFormat("%d coin%s", CardCoins(card), (CardCoins(card) == 1) ? "" : "s");
    if (IsSeedCard(card))
        return TextFormat("Ripe in %gs", SettingGet(CropSetting(CardCrop(card), SET_WHEAT_GROW_TIME)));
    return TextFormat("Takes %gs", CardApplyTime(card));
}

static void DrawBuildingCard(Card building)
{
    Rectangle area = BuildingRect(building);
    const bool usable = FarmCheckHave(&farm, building) == NULL;
    const bool lifted = usable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), area);
    if (lifted) area.y -= 6;
    DrawRectangleRounded((Rectangle){ area.x + 3, area.y + 5, area.width, area.height }, 0.1f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(area, 0.1f, 8, PAPER);
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, (lifted || (dragged == building && draggedStack < 0)) ? SUN : INK);

    const Crop crop = BuildingCrop(building);
    const int crops = (int)SettingGet(BuildingSetting(building, SET_WAREHOUSE_CORN));
    const int coins = (int)SettingGet(BuildingSetting(building, SET_WAREHOUSE_COINS));
    const float centerX = area.x + area.width/2;
    DrawTextCentered(CARD_NAMES[building], centerX, area.y + TITLE_Y, 20, INK);
    DrawCardPicture(building, area.x + 46, area.y + 48, 48);

    // What you are short of is red.
    const int x = (int)area.x + 94;
    const char *cropText = TextFormat("%d", crops);
    const int coinX = x + 18 + MeasureText(cropText, 20) + 18;
    DrawCrop(crop, x + 1.0f, area.y + 62, 32, 1);
    DrawText(cropText, x + 18, (int)area.y + 39, 20, (farm.crops[crop] < crops) ? BAD : INK);
    DrawCoin(coinX, area.y + 48, 16);
    DrawText(TextFormat("%d", coins), coinX + 13, (int)area.y + 39, 20, (farm.coins < coins) ? BAD : INK);

    DrawTextCentered(TextFormat("Holds %g %s", SettingGet(BuildingSetting(building, SET_WAREHOUSE_STORAGE)),
        (building == CARD_SEED_VAULT) ? "seeds" : "crops"), centerX, area.y + NOTE_Y, 20, INK_SOFT);
    if (!usable) DrawRectangleRounded(area, 0.1f, 8, Fade(PANEL, 0.6f));
}

static void DrawStorage(Card building)
{
    const Rectangle area = StorageRect(building);
    const bool vault = building == CARD_SEED_VAULT;
    const int capacity = FarmCapacity(&farm, building);
    if (capacity == 0) {
        DrawRectangleRoundedLinesEx(area, 0.1f, 8, 2, Fade(INK_SOFT, 0.5f));
        DrawTextCentered(vault ? "No seed vault" : "No warehouse", area.x + area.width/2, area.y + area.height/2 - 9, 20, INK_SOFT);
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
        const float bottom = area.y + area.height - (lifted ? 32 : 28);
        total += count;
        if (vault) DrawSeed(crop, centerX, bottom - 14, 32);
        else DrawProduce(crop, centerX, bottom, 32);
        DrawTextCentered(TextFormat("%d", count), centerX, area.y + area.height - 24, 20, (count > 0) ? INK : INK_SOFT);
    }
    if (dragged != CARD_NONE && StorageBuilding(dragged) == building && CheckCollisionPointRec(GetMousePosition(), area))
        DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, SUN);
    DrawTextCentered(TextFormat("%s %d/%d", vault ? "Seeds" : "Crops", total, capacity), area.x + area.width/2, area.y + 8, 20, INK);
}

static Color CardEdge(Card card)
{
    static const Color CROP_EDGES[CROP_COUNT] = { WHEAT, LEAF, APPLE, WEED };
    if (IsSeedCard(card) || IsCropCard(card)) return CROP_EDGES[CardCrop(card)];
    switch (card) {
        case CARD_SOIL: return SOIL;
        case CARD_WATER: return WATER;
        case CARD_SUN: return SUN;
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
    return IsUnlimitedCard(card) ? CardEdge(card) : ColorLerp(CardEdge(card), CardPaper(card), 0.45f);
}

// The part of a card that peeks out of a stack. done is 0 to 1 while the card is being applied.
static void DrawRibbon(Rectangle card, Card type, float done, const char *label)
{
    const Color color = RibbonColor(type);
    const Rectangle ribbon = { card.x + 2, card.y + 2, card.width - 4, STACK_STEP - 2 };
    DrawRectangleRounded(ribbon, 0.4f, 4, (done < 1) ? ColorLerp(color, PAPER, 0.65f) : color);
    if (done > 0 && done < 1) DrawRectangleRec((Rectangle){ ribbon.x + 2, ribbon.y, (ribbon.width - 4)*done, ribbon.height }, color);
    const bool dark = done >= 1 && (type == CARD_SOIL || type == CARD_WATER || type == CARD_SHOVEL || IsBuildingCard(type));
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
    const float done = StackProgress(stack, index);
    const float centerX = card.x + card.width/2;
    if (done < 1 || BuildingStored(stack, index) == 0) {
        DrawBuilding(building, centerX, card.y + 50, 64, done);
        return;
    }
    DrawBuilding(building, centerX, card.y + 35, 32, 1);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        const int count = stack->buildings[index].stored[crop];
        if (count == 0) continue;
        const Rectangle column = StoredColumn(card, building, crop);
        const float x = column.x + column.width/2;
        if (building == CARD_SEED_VAULT) DrawSeed(crop, x, card.y + 68, 16);
        else DrawProduce(crop, x, card.y + 76, 16);
        DrawTextCentered(TextFormat("%d", count), x, card.y + 78, 10, INK);
    }
}

// Draws cards first to last of a stack, with the first one at the corner.
static void DrawStackCards(const Stack *stack, int first, int last, Vector2 corner)
{
    corner = (Vector2){ roundf(corner.x), roundf(corner.y) };
    const float height = BOARD_CARD_HEIGHT + (last - first)*(float)STACK_STEP;
    DrawRectangleRounded((Rectangle){ corner.x + 2, corner.y + 3, BOARD_CARD_WIDTH, height }, 0.1f, 4, Fade(BLACK, 0.2f));

    for (int i = first; i <= last; i++) {
        const Card card = stack->cards[i];
        const Rectangle area = StackedCardRect(corner, i - first);
        const float done = StackProgress(stack, i);

        DrawSprite(CardSprite(card, true), area);
        const char *label = CARD_NAMES[card];
        if (card == CARD_SUN && StackIsPlot(stack) && done >= 1) label = TextFormat("Sun x%d", stack->sunCrops);
        if (IsBuildingCard(card) && BuildingStored(stack, i) > 0)
            label = TextFormat("%s %d/%g", (card == CARD_SEED_VAULT) ? "Seeds" : "Crops", BuildingStored(stack, i),
                SettingGet(BuildingSetting(card, SET_WAREHOUSE_STORAGE)));
        DrawRibbon(area, card, done, label);
        if (i == last) {
            const Rectangle picture = { area.x + 4, area.y + STACK_STEP + 2, area.width - 8, area.height - STACK_STEP - 6 };
            if (StackIsPlot(stack)) DrawPlotPicture(stack, picture);
            else if (IsBuildingCard(card)) DrawBuildingPicture(stack, i, area);
            else DrawCardPicture(card, area.x + area.width/2, picture.y + picture.height/2, 64);
        }
    }
}

// The text on tilted or grown cards needs smoothing, which would only blur the rest.
static void SmoothText(bool smooth)
{
    rlDrawRenderBatchActive();
    SetTextureFilter(GetFontDefault().texture, smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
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

// Shows where the dragged card goes.
static void DrawDropPreview(void)
{
    if (!CheckCollisionPointRec(GetMousePosition(), BOARD)) return;
    const int target = DropTarget();
    if (target >= 0) {
        if (snapStack < 0) DrawStackOutline(stackShown[target], farm.stacks[target].count, BAD);
        else if (IsStoring(target)) DrawStackOutline(stackShown[target], farm.stacks[target].count, SUN);
        else if (draggedStack < 0) {
            // The other plots that a tool covers. The card itself shows where it goes.
            int targets[MAX_STACKS];
            const int count = FarmTargets(&farm, target, dragged, targets);
            for (int i = 1; i < count; i++) DrawStackOutline(stackShown[targets[i]], farm.stacks[targets[i]].count, WHITE);
        }
        return;
    }
    if (draggedStack < 0 && FarmCheckPlace(&farm, dragged) != NULL) return;

    const Vector2 corner = DraggedCorner();
    float x = corner.x - BOARD_X;
    float y = corner.y - BOARD_Y;
    const bool whole = draggedStack >= 0 && draggedFirst == 0;
    const bool plot = dragged == CARD_SOIL;
    const float height = BOARD_CARD_HEIGHT + ((plot ? PLOT_CARDS : DraggedCount()) - 1)*(float)STACK_STEP;
    if (FarmFindRoom(&farm, &x, &y, height, whole ? draggedStack : -1))
        DrawStackOutline((Vector2){ BOARD_X + x, BOARD_Y + y }, DraggedCount(), Fade(WHITE, 0.4f));
}

static void DrawBoard(void)
{
    DrawRectangleRounded((Rectangle){ BOARD_X - 6, BOARD_Y - 6, BOARD_WIDTH + 12, BOARD_HEIGHT + 12 }, 0.02f, 6, BORDER);
    DrawSprite(SPRITE_GRASS, BOARD);

    bool empty = true;
    for (int i = 0; i < MAX_STACKS; i++) {
        const Stack *stack = &farm.stacks[i];
        empty &= stack->count == 0;
        const int shown = (i == draggedStack) ? draggedFirst : stack->count;
        if (shown == 0) continue;
        const int grown = (!StackIsPlot(stack) && stackGrownFirst[i] < shown) ? stackGrownFirst[i] : 0;
        if (grown > 0) DrawStackCards(stack, 0, grown - 1, stackShown[i]);
        if (StackIsRipe(stack) && stackGrown[i] < 0.02f)
            DrawStackOutline(stackShown[i], shown, Fade(WHITE, 0.55f + 0.3f*sinf((float)GetTime()*4)));
        const Rectangle card = StackedCardRect(stackShown[i], grown);
        DrawGrownCards(stack, grown, shown - 1, (Vector2){ card.x, card.y }, stackGrown[i]);
    }
    if (empty && dragged == CARD_NONE)
        DrawTextCentered("Drag soil here to start a plot", BOARD_X + BOARD_WIDTH/2.0f, BOARD_Y + BOARD_HEIGHT/2.0f - 10, 20, LEAF_DARK);

    if (dragged != CARD_NONE) DrawDropPreview();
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
        if (IsUnlimitedCard(card)) {
            DrawCardPicture(card, cornerX, cornerY, 32);
            // An infinity sign
            DrawRing((Vector2){ -cornerX - 6, cornerY - 4 }, 3.5f, 6, 0, 360, 16, INK);
            DrawRing((Vector2){ -cornerX + 4, cornerY - 4 }, 3.5f, 6, 0, 360, 16, INK);
        }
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

static void DrawPrice(int coins, float centerX, float y, bool affordable)
{
    const char *price = TextFormat("Buy %d", coins);
    const float width = MeasureText(price, 20) + 24.0f;
    DrawText(price, (int)(centerX - width/2), (int)y, 20, affordable ? INK : BAD);
    DrawCoin(centerX + width/2 - 8, y + 9, 16);
}

static void DrawToolCard(Tool tool)
{
    Rectangle area = ToolRect(tool);
    const ToolState state = farm.tools[tool];
    const bool owned = state != TOOL_FOR_SALE;
    const bool affordable = FarmCheckBuyTool(&farm, tool) == NULL;
    const bool usable = owned || affordable;
    const bool lifted = usable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), area);
    if (lifted) area.y -= 6;

    const float centerX = area.x + area.width/2;
    const float pictureX = owned ? area.x + 36 : centerX;
    const Color border = (state == TOOL_ON) ? LEAF : INK;
    DrawRectangleRounded((Rectangle){ area.x + 3, area.y + 5, area.width, area.height }, 0.1f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(area, 0.1f, 8, (state == TOOL_ON) ? (Color){ 222, 236, 186, 255 } : PAPER);
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, lifted ? SUN : border);
    DrawTextCentered(TOOL_NAMES[tool], centerX, area.y + TITLE_Y, 20, INK);

    DrawIcon((Sprite)(SPRITE_WATERING_CAN + (int)tool), pictureX, area.y + 49, 64);

    if (state == TOOL_FOR_SALE) {
        DrawPrice(ToolCoins(tool), centerX, area.y + NOTE_Y, affordable);
    } else {
        DrawTextCentered(TextFormat("%s, %d left", (state == TOOL_ON) ? "On" : "Off", farm.toolPlots[tool]), centerX, area.y + NOTE_Y, 20,
                         (state == TOOL_ON) ? LEAF_DARK : INK_SOFT);
        Rectangle buy = ToolBuyRect(tool);
        const bool hovered = affordable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), buy);
        if (lifted) buy.y -= 6;
        DrawRectangleRounded(buy, 0.25f, 6, hovered ? WHITE : PANEL);
        DrawRectangleRoundedLinesEx(buy, 0.25f, 6, 2, hovered ? SUN : INK_SOFT);
        DrawPrice(ToolCoins(tool), buy.x + buy.width/2, buy.y + 6, affordable);
    }
    if (!usable) DrawRectangleRounded(area, 0.1f, 8, Fade(PANEL, 0.6f));
}

static void DrawMarket(void)
{
    Rectangle area = MarketRect();
    const bool affordable = FarmCheckBuyAppleSeed(&farm) == NULL;
    const bool lifted = affordable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), area);
    if (lifted) area.y -= 6;

    const float centerX = area.x + area.width/2;
    DrawRectangleRounded((Rectangle){ area.x + 3, area.y + 5, area.width, area.height }, 0.1f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(area, 0.1f, 8, PAPER);
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, lifted ? SUN : INK);
    DrawTextCentered("Market", centerX, area.y + TITLE_Y, 20, INK);

    DrawIcon(SPRITE_MARKET, centerX, area.y + 48, 64);

    DrawPrice((int)SettingGet(SET_APPLE_SEED_PRICE), centerX, area.y + NOTE_Y, affordable);
    if (!affordable) DrawRectangleRounded(area, 0.1f, 8, Fade(PANEL, 0.6f));
}

static void DrawSpeedButton(int button, const char *label, bool active)
{
    const Rectangle area = SpeedButtonRect(button);
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), area);
    const Color fill = active ? ((button == 0) ? BAD : LEAF_DARK) : (hovered ? WHITE : PAPER);
    DrawRectangleRounded(area, 0.25f, 6, fill);
    DrawRectangleRoundedLinesEx(area, 0.25f, 6, 2, INK);
    DrawTextCentered(label, area.x + area.width/2, area.y + 13, 20, active ? WHITE : INK);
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

    DrawTextCentered("Discard pile", centerX, area.y + TITLE_Y, 20, INK);
    for (int i = 0; i < 3; i++) {
        const Rectangle card = { centerX - 22 + i*4, area.y + 31 + i*2, 36, 30 };
        DrawRectangleRounded(card, 0.15f, 6, PAPER);
        DrawRectangleRoundedLinesEx(card, 0.15f, 6, 2, INK_SOFT);
        if (i < 2) continue;
        if (lastDiscarded == CARD_NONE) DrawCoin(card.x + 18, card.y + 15, 16);
        else DrawCardPicture(lastDiscarded, card.x + 18, card.y + 15, 32);
    }
    DrawTextCentered("Gives coins", centerX, area.y + NOTE_Y, 20, INK_SOFT);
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
    DrawCoin(SIDE_X + 13, 123, 32);
    DrawText(TextFormat("%d coin%s", farm.coins, (farm.coins == 1) ? "" : "s"), SIDE_X + 34, 114, 20, INK);

    const int seconds = (int)farm.time;
    const char *clock = TextFormat("Time %d:%02d", seconds/60, seconds%60);
    DrawText(clock, SIDE_X + SIDE_WIDTH - MeasureText(clock, 20), 114, 20, INK);
}

static const char *PlotNote(const Stack *stack)
{
    const Card applying = StackApplying(stack);
    if (applying == CARD_SHOVEL) return TextFormat("Removing %s, %.1fs left", StackHasWeeds(stack) ? "weeds" : "soil",
        fmaxf(CardApplyTime(applying) - stack->applyElapsed, 0));
    if (applying != CARD_NONE)
        return TextFormat("Applying %s, %.1fs left", TextToLower(CARD_NAMES[applying]), fmaxf(CardApplyTime(applying) - stack->applyElapsed, 0));

    if (StackHasWeeds(stack)) return "Weeds. Clear them with the shovel.";
    const Card seed = StackSeed(stack);
    if (seed == CARD_NONE) return StackHas(stack, CARD_WATER) ? "Watered soil. Needs a seed." : "Soil. Needs a seed and water.";
    const Crop crop = CardCrop(seed);
    if (StackIsRipe(stack)) return TextFormat("Ripe %s. Click to harvest.", TextToLower(PLANT_NAMES[crop]));
    if (!StackIsGrowing(stack)) return TextFormat("%s. Needs water.", CARD_NAMES[seed]);
    const double boost = (stack->sunCrops > 0) ? SettingGet(SET_SUN_BOOST) : 1;
    const double left = (1 - stack->growth)*SettingGet(CropSetting(crop, SET_WHEAT_GROW_TIME))/boost;
    return TextFormat("%s, ripe in %.1fs%s", PLANT_NAMES[crop], left, (stack->sunCrops > 0) ? " with sun" : "");
}

static void DrawStackStatus(int index)
{
    const Stack *stack = &farm.stacks[index];
    const char *second = "Drag it to move the stack.";
    if (StackIsPlot(stack)) {
        DrawText(PlotNote(stack), SIDE_X, STATUS_Y, 20, INK);
        const bool empty = StackSeed(stack) == CARD_NONE;
        if (StackIsRipe(stack)) second = "Hold and sweep to harvest more.";
        if (stack->sunCrops > 0) second = TextFormat("Sun for %d %scrop%s%s.", stack->sunCrops, empty ? "more " : "",
            (stack->sunCrops == 1) ? "" : "s", empty ? "" : ", counting this one");
        if (StackHasWeeds(stack)) second = TextFormat("%g%% chance to find a dandelion.", SettingGet(SET_DANDELION_CHANCE));
        else if (empty && stack->fallow > 0) second = TextFormat("Weeds in %.0fs if nothing is planted.", ceil(SettingGet(SET_WEED_TIME) - stack->fallow));
    } else if (StackIsPile(stack)) {
        DrawText(TextFormat("%d loose card%s.", stack->count, (stack->count == 1) ? "" : "s"), SIDE_X, STATUS_Y, 20, INK);
        second = "Drag a card to take it and all cards on top of it.";
    } else {
        const int card = StackedCardAt(index, GetMousePosition());
        const Card building = stack->cards[card];
        const char *things = (building == CARD_SEED_VAULT) ? "seeds" : "crops";
        const int stored = BuildingStored(stack, card);
        const char *note = TextFormat("%s with %d of %g %s.", CARD_NAMES[building], stored,
            SettingGet(BuildingSetting(building, SET_WAREHOUSE_STORAGE)), things);
        second = (stored > 0) ? TextFormat("Drag to move it. Shift-drag to pull out %g.", SettingGet(SET_SHIFT_CARDS))
                              : TextFormat("Drop %s on it to store them.", things);
        if (StackProgress(stack, card) < 1) {
            second = "Drag it to move it, or stack it on a building.";
            note = TextFormat("Building a %s, %.1fs left", TextToLower(CARD_NAMES[building]), fmaxf(CardApplyTime(building) - stack->buildings[card].built, 0));
        }
        DrawText(note, SIDE_X, STATUS_Y, 20, INK);
    }
    DrawText(second, SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
}

static Tool ToolAt(Vector2 point)
{
    for (int tool = 0; tool < TOOL_COUNT; tool++)
        if (CheckCollisionPointRec(point, ToolRect(tool))) return tool;
    return TOOL_NONE;
}

static const char *ToolNote(Tool tool)
{
    static const char *const ACTIONS[TOOL_COUNT] = { "Waters", "Plants", "Harvests" };
    const int reach = (int)SettingGet(SET_TOOL_REACH);
    if (farm.tools[tool] == TOOL_FOR_SALE)
        return TextFormat("%s the %d nearest plots, %g in total.", ACTIONS[tool], reach, SettingGet(SET_TOOL_PLOTS));
    return TextFormat("%s the %d nearest plots. %d left.", ACTIONS[tool], reach, farm.toolPlots[tool]);
}

static void DrawHandStatus(Card card)
{
    static const char *const USES[CARD_COUNT] = {
        [CARD_SOIL] = "Drag it onto the board to start a plot.",
        [CARD_WATER] = "Stack it on soil, before or after the seed.",
        [CARD_SUN] = "Stack it on soil to make crops grow faster.",
        [CARD_SHOVEL] = "Drag it onto weeds or empty soil to remove them.",
    };
    if (IsUnlimitedCard(card)) {
        DrawText(TextFormat("%s. Never runs out.", CARD_NAMES[card]), SIDE_X, STATUS_Y, 20, INK);
        DrawText(USES[card], SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
        return;
    }
    const int coins = CardCoins(card);
    DrawText(TextFormat("%s, worth %d coin%s. %d in your hand.", CARD_NAMES[card], coins, (coins == 1) ? "" : "s", HandCount(card)),
             SIDE_X, STATUS_Y, 20, INK);
    DrawText(IsSeedCard(card) ? "Stack it on soil." : "Discard it, or pile it up on the board.", SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
}

static Card BuildingAt(Vector2 point)
{
    for (int i = 0; i < BUILDING_COUNT; i++)
        if (CheckCollisionPointRec(point, BuildingRect(BUILDINGS[i]))) return BUILDINGS[i];
    return CARD_NONE;
}

static void DrawStatus(void)
{
    Tool tool;
    Card building;
    int stack;
    if (messageLeft > 0) DrawText(message, SIDE_X, STATUS_Y, 20, messageColor);
    else if ((tool = ToolAt(GetMousePosition())) != TOOL_NONE) {
        static const char *const HINTS[] = { "Click to buy.", "Click to turn on.", "Click to turn off." };
        DrawText(ToolNote(tool), SIDE_X, STATUS_Y, 20, INK);
        const bool buyMore = farm.tools[tool] != TOOL_FOR_SALE && CheckCollisionPointRec(GetMousePosition(), ToolBuyRect(tool));
        DrawText(buyMore ? TextFormat("Click to add %g plots.", SettingGet(SET_TOOL_PLOTS)) : HINTS[farm.tools[tool]],
                 SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
    }
    else if (CheckCollisionPointRec(GetMousePosition(), DiscardRect()))
        DrawText("Drop spare seeds or crops here for coins.", SIDE_X, STATUS_Y, 20, INK);
    else if (CheckCollisionPointRec(GetMousePosition(), MarketRect())) {
        DrawText(TextFormat("Sells apple seeds for %g coins each.", SettingGet(SET_APPLE_SEED_PRICE)), SIDE_X, STATUS_Y, 20, INK);
        DrawText("Click to buy 1.", SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
    }
    else if ((building = BuildingAt(GetMousePosition())) != CARD_NONE) {
        DrawText(TextFormat("Holds %g %s. Takes %gs to build.", SettingGet(BuildingSetting(building, SET_WAREHOUSE_STORAGE)),
            (building == CARD_SEED_VAULT) ? "seeds" : "crops", CardApplyTime(building)), SIDE_X, STATUS_Y, 20, INK);
        DrawText((building == CARD_SEED_VAULT) ? "Drag it onto the board, then drop seeds on it." : "Drag it onto the board, then drop crops on it.",
                 SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
    }
    else if ((building = StorageAt(GetMousePosition())) != CARD_NONE) {
        DrawText(TextFormat("All the %s in your %ss.", (building == CARD_SEED_VAULT) ? "seeds" : "crops", TextToLower(CARD_NAMES[building])),
                 SIDE_X, STATUS_Y, 20, INK);
        DrawText(TextFormat("Drag to pull out 1. Shift-drag to pull out %g.", SettingGet(SET_SHIFT_CARDS)), SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
    }
    else if (hoveredCard >= 0 && hoveredCard < handCount) DrawHandStatus(hand[hoveredCard].card);
    else if (CheckCollisionPointRec(GetMousePosition(), BOARD) && (stack = StackAt(GetMousePosition())) >= 0) DrawStackStatus(stack);
    else {
        DrawText("Stack seed and water on soil. Click ripe crops.", SIDE_X, STATUS_Y, 20, INK_SOFT);
        DrawText("Space: pause    1, 2, 3: speed", SIDE_X, STATUS_Y + 24, 20, INK_SOFT);
    }
}

static void DrawDraggedCard(void)
{
    if (dragged == CARD_NONE) return;
    const Vector2 mouse = GetMousePosition();
    // The open discard pile shows what will happen, so don't cover it.
    const bool sellable = (draggedStack >= 0) ? DraggedCoins() > 0 : FarmCheckDiscard(&farm, dragged) == NULL;
    if (sellable && CheckCollisionPointRec(mouse, DiscardRect())) return;
    // It looks like a card on the board as soon as it is that small.
    if (draggedPose.scale < DRAGGED_SCALE*1.1f) {
        Stack loose = { .count = draggedAmount, .applied = 1, .buildings = { { .built = INFINITY } } };
        for (int i = 0; i < draggedAmount; i++) loose.cards[i] = dragged;
        const Stack *stack = (draggedStack >= 0) ? &farm.stacks[draggedStack] : &loose;
        DrawGrownCards(stack, (draggedStack >= 0) ? draggedFirst : 0, stack->count - 1, DraggedShown(), 1 - snapped);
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
    DrawRectangle(0, 0, BOARD_X*2 + BOARD_WIDTH, SCREEN_HEIGHT, (Color){ 104, 142, 70, 255 });

    DrawBoard();
    if (paused) {
        DrawRectangleLinesEx((Rectangle){ BOARD_X - 6, BOARD_Y - 6, BOARD_WIDTH + 12, BOARD_HEIGHT + 12 }, 6, BAD);
        DrawRectangleRounded((Rectangle){ BOARD_X + BOARD_WIDTH/2.0f - 60, 4, 120, 32 }, 0.4f, 6, BAD);
        DrawTextCentered("Paused", BOARD_X + BOARD_WIDTH/2.0f, 11, 20, WHITE);
    }

    DrawText("Farming Cards", SIDE_X, 14, 30, LEAF_DARK);
    DrawSpeedButton(0, paused ? "Paused" : "Pause", paused);
    for (int i = 0; i < SPEED_COUNT; i++)
        DrawSpeedButton(i + 1, TextFormat("%s %gx", SPEED_NAMES[i], SettingGet(SET_SPEED_NORMAL + i)),
            !paused && speed == (Speed)i);
    DrawPurse();
    for (int i = 0; i < BUILDING_COUNT; i++) {
        DrawBuildingCard(BUILDINGS[i]);
        DrawStorage(BUILDINGS[i]);
    }
    DrawMarket();
    for (int tool = 0; tool < TOOL_COUNT; tool++) DrawToolCard(tool);
    DrawDiscardPile();
    DrawStatus();
    DrawHand();
    DrawPopups();
    DrawCoinPopup();
    DrawDraggedCard();
}

// ---------------------------------------------------------------- Main loop

static void NewFarm(void)
{
    FarmReset(&farm, (unsigned int)time(NULL));
    HistoryReset(&history, &farm);
    for (int i = 0; i < CROP_COUNT; i++) popups[i].age = POPUP_SECONDS;
    coinPopup.age = POPUP_SECONDS;
    memset(hadWeeds, 0, sizeof hadWeeds);
    dandelionsFound = 0;
    lastDiscarded = CARD_NONE;
    dragged = CARD_NONE;
    draggedFromStorage = false;
    draggedStack = -1;
    harvesting = false;
    handCount = 0;
    hoveredCard = -1;
    messageLeft = 0;
}

static void UpdateDrawFrame(void)
{
    const float seconds = fminf(GetFrameTime(), MAX_FRAME_SECONDS);

    HandleInput();
    if (!paused) {
        FarmUpdate(&farm, seconds*(float)SettingGet(SET_SPEED_NORMAL + speed));
        HistoryUpdate(&history, &farm);
    }
    ReportWeeds();

    UpdateHand(seconds);
    UpdateBoard(seconds);

    // Messages keep running while paused, so they use real time.
    for (int i = 0; i < CROP_COUNT; i++) popups[i].age += seconds;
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
    static char json[16384];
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

#define HISTORY_SERIES (3*(2*CROP_COUNT + 1) + CARD_COUNT + TOOL_COUNT + 2*(2*CARD_COUNT + TOOL_COUNT))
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
        JsonSeries(CROP_NAMES[crop], &first->seeds[crop]);
    }
    Json("]},{\"name\":\"Coins\",\"series\":[");
    JsonSeries("Coins", &first->coins);
    Json("]}");
}

EMSCRIPTEN_KEEPALIVE const char *AdminHistoryJson(void)
{
    static const Card FIELD_CARDS[] = { CARD_SOIL, CARD_WATER, CARD_SUN };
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
    JsonCardTrades(false, first->trades.boughtCards);
    for (int tool = 0; tool < TOOL_COUNT; tool++)
        JsonTrade(TOOL_NAMES[tool], false, "", 0, &first->trades.boughtTools[tool]);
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
