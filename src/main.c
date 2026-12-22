// Farming Cards: drawing and input. The rules are in farm.c, the numbers in settings.c.

#include "farm.h"
#include "history.h"
#include "raylib.h"
#include "settings.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define TILE 40
#define FIELD_X 40
#define FIELD_Y 40
#define FIELD_SIZE (TILE*FARM_SIZE)

#define SIDE_X 712
#define SIDE_WIDTH 528

#define HAND_CARD_WIDTH 64
#define HAND_CARDS_DRAWN 250    // More would overlap completely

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
static const Color SOIL_WET = { 92, 62, 42, 255 };
static const Color WHEAT = { 232, 184, 64, 255 };
static const Color CORN = { 250, 212, 52, 255 };
static const Color APPLE = { 204, 52, 44, 255 };
static const Color WOOD = { 122, 82, 50, 255 };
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

static Farm farm;
static History history;
static Speed speed = SPEED_NORMAL;
static bool paused = false;
static Card dragged = CARD_NONE;
static bool draggedFromHand = false;
static bool harvesting = false;     // The mouse went down on the field and is still held
static int sweepX, sweepY;          // The tile where it went down
static Popup popups[CROP_COUNT];    // One per crop, so sweeping over a row stays readable
static CoinPopup coinPopup;
static Card lastDiscarded = CARD_NONE;     // On top of the discard pile
static char message[96] = "";
static Color messageColor;
static float messageLeft = 0;

static const char *const CARD_NAMES[CARD_COUNT] = { "Soil", "Wheat seed", "Corn seed", "Apple seed", "Water", "Sun", "Shovel",
    "Wheat", "Corn", "Apple", "Warehouse" };
static const char *const TOOL_NAMES[TOOL_COUNT] = { "Watering can", "Hoe", "Sickle" };
static const char *const CROP_NAMES[CROP_COUNT] = { "Wheat", "Corn", "Apple" };
static const char *const PLANT_NAMES[CROP_COUNT] = { "Wheat", "Corn", "Apple tree" };
static const char *const SPEED_NAMES[SPEED_COUNT] = { "Normal", "Fast", "Super" };

// ---------------------------------------------------------------- Layout

// From the top of a card
#define TITLE_Y 7
#define NOTE_Y 62

// Two rows of 4 small cards: the cards that go on a plot, and the market in the last slot.
static Rectangle SmallSlotRect(int slot)
{
    return (Rectangle){ SIDE_X + (slot%4)*134.0f, 180 + (slot/4)*98.0f, 126, 87 };
}

static Rectangle MarketRect(void)
{
    return SmallSlotRect(7);
}

// Below them are rows of 3 slots, starting with the tools. The warehouse is wider, to fit its price.
static Rectangle SlotRect(int slot, int width)
{
    return (Rectangle){ SIDE_X + (slot%3)*180.0f, 180 + (slot/3)*98.0f, width*180.0f - 12, 87 };
}

static Rectangle CardRect(int card)
{
    return (card == CARD_WAREHOUSE) ? SlotRect(9, 2) : SmallSlotRect(card);
}

static Rectangle ToolRect(int tool)
{
    return SlotRect(6 + tool, 1);
}

// Buys more of a tool you already own. The rest of its card turns it on and off.
static Rectangle ToolBuyRect(int tool)
{
    const Rectangle card = ToolRect(tool);
    return (Rectangle){ card.x + card.width - 102, card.y + 28, 94, 30 };
}

static Rectangle DiscardRect(void)
{
    return SlotRect(11, 1);
}

static Rectangle StorageRect(void)
{
    return SlotRect(12, 1);
}

static Rectangle StoredCropRect(Crop crop)
{
    const Rectangle area = StorageRect();
    return (Rectangle){ area.x + (int)crop*area.width/CROP_COUNT, area.y, area.width/CROP_COUNT, area.height };
}

// The hand gives up its first slot once there is a warehouse to show.
static Rectangle HandRect(void)
{
    return (FarmCapacity(&farm) > 0) ? SlotRect(13, 2) : SlotRect(12, 3);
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
    return (Rectangle){ SIDE_X + button*135.0f, 84, 123, 44 };
}

static Rectangle TileRect(int x, int y)
{
    return (Rectangle){ FIELD_X + x*TILE, FIELD_Y + y*TILE, TILE, TILE };
}

static bool TileAt(Vector2 point, int *x, int *y)
{
    *x = (int)floorf((point.x - FIELD_X)/TILE);
    *y = (int)floorf((point.y - FIELD_Y)/TILE);
    return *x >= 0 && *y >= 0 && *x < FARM_SIZE && *y < FARM_SIZE;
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

// Crops in the hand without the one being dragged
static int HandCount(Crop crop)
{
    return farm.hand[crop] - ((draggedFromHand && IsCropCard(dragged) && CardCrop(dragged) == crop) ? 1 : 0);
}

static int HandTotal(void)
{
    int total = 0;
    for (int crop = 0; crop < CROP_COUNT; crop++) total += HandCount(crop);
    return total;
}

// The more cards, the closer together they are.
static float HandSpacing(int cards)
{
    if (cards < 2) return HAND_CARD_WIDTH + 6;
    return fminf(HAND_CARD_WIDTH + 6, (HandRect().width - HAND_CARD_WIDTH)/(cards - 1));
}

static Crop HandCrop(int index)
{
    int crop = 0;
    while (crop < CROP_COUNT - 1 && index >= HandCount(crop)) index -= HandCount(crop++);
    return crop;
}

// Returns the card in the hand under the point, or -1.
static int HandCardAt(Vector2 point)
{
    const Rectangle area = HandRect();
    const int cards = HandTotal();
    if (cards == 0 || !CheckCollisionPointRec(point, area)) return -1;
    const float spacing = HandSpacing(cards);
    const int index = (int)fminf((point.x - area.x)/spacing, cards - 1.0f);
    return (point.x < area.x + index*spacing + HAND_CARD_WIDTH) ? index : -1;
}

// Starts dragging a harvested crop, from the hand or from a warehouse.
static void DragCropAt(Vector2 point)
{
    const int index = HandCardAt(point);
    if (index >= 0) {
        dragged = CropCard(HandCrop(index));
        draggedFromHand = true;
        return;
    }
    if (FarmCapacity(&farm) == 0) return;
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        if (!CheckCollisionPointRec(point, StoredCropRect(crop))) continue;
        if (farm.crops[crop] > farm.hand[crop]) dragged = CropCard(crop);
    }
}

// "All" means all of that crop in the place it was dragged from.
static int DiscardCount(bool all)
{
    if (!all) return 1;
    if (!IsCropCard(dragged)) return FarmDiscardable(&farm, dragged);
    const Crop crop = CardCrop(dragged);
    return draggedFromHand ? farm.hand[crop] : farm.crops[crop] - farm.hand[crop];
}

static bool CanDrag(Card card)
{
    if (IsSeedCard(card)) return farm.seeds[CardCrop(card)] > 0;
    if (card == CARD_WAREHOUSE)
        return farm.crops[CROP_CORN] >= (int)SettingGet(SET_WAREHOUSE_CORN) && farm.coins >= (int)SettingGet(SET_WAREHOUSE_COINS);
    return true;
}

static const char *CantDragReason(Card card)
{
    if (card == CARD_WAREHOUSE)
        return TextFormat("A warehouse costs %g corn and %g coins", SettingGet(SET_WAREHOUSE_CORN), SettingGet(SET_WAREHOUSE_COINS));
    if (card == CARD_APPLE_SEED) return "No apple seeds. Buy one at the market.";
    return "No seeds left. Harvest to get more.";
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
    if (FarmBuyAppleSeed(&farm)) ShowGoodMessage("Bought 1 apple seed.");
    else ShowMessage(TextFormat("This costs %g coins. Discard crops to earn some.", SettingGet(SET_APPLE_SEED_PRICE)));
}

// Says so if the tool wore out in the action that just ended.
static void ReportWornTool(Tool tool, ToolState before)
{
    if (tool == TOOL_NONE || before == TOOL_FOR_SALE || farm.tools[tool] != TOOL_FOR_SALE) return;
    ShowMessage(TextFormat("Your %s wore out. A new one costs %d.", TextToLower(TOOL_NAMES[tool]), ToolCoins(tool)));
}

// The tiles a harvest on tile x, y covers. In a sweep the blocks line up with the first one,
// so the sickle isn't used again until the pointer leaves the block it just cut.
static Block HarvestBlock(int x, int y)
{
    if (harvesting && farm.tools[TOOL_SICKLE] == TOOL_ON) {
        const int size = (int)SettingGet(SET_TOOL_SIZE);
        x -= ((x - sweepX)%size + size)%size;
        y -= ((y - sweepY)%size + size)%size;
        if (x < 0) x = 0;
        if (y < 0) y = 0;
    }
    return FarmBlock(&farm, x, y, TOOL_SICKLE);
}

static void HarvestAt(int x, int y)
{
    const Block block = HarvestBlock(x, y);
    const ToolState before = farm.tools[TOOL_SICKLE];
    Harvest harvests[CROP_COUNT];
    if (FarmHarvestBlock(&farm, block, x, y, harvests) == 0) return;
    ReportWornTool(TOOL_SICKLE, before);

    const Rectangle tile = TileRect(x, y);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        Harvest harvest = harvests[crop];
        if (harvest.seeds == 0) continue;
        Popup *popup = &popups[crop];
        if (popup->age < POPUP_SECONDS/2) {
            // Quick harvests add up in one popup.
            harvest.seeds += popup->harvest.seeds;
            harvest.yield += popup->harvest.yield;
        }
        *popup = (Popup){ { tile.x + TILE/2.0f, tile.y - crop*32.0f }, 0, harvest };
    }
}

static void DiscardDragged(bool all)
{
    const char *problem = FarmCheckDiscard(&farm, dragged);
    if (problem != NULL) {
        ShowMessage(problem);
        return;
    }
    const int earned = FarmDiscard(&farm, dragged, DiscardCount(all));
    // Quick discards add up in one popup.
    coinPopup.coins = earned + ((coinPopup.age < POPUP_SECONDS/2) ? coinPopup.coins : 0);
    coinPopup.age = 0;
    lastDiscarded = dragged;
    messageLeft = 0;
}

static void DropDragged(Vector2 mouse)
{
    int x, y;
    TileAt(mouse, &x, &y);
    if (CheckCollisionPointRec(mouse, DiscardRect())) {
        DiscardDragged(CheckCollisionPointRec(mouse, DiscardHalfRect(true)));
    } else if (IsCropCard(dragged)) {
        ShowMessage("Crops go on the discard pile");
    } else if (CheckCollisionPointRec(mouse, CardRect(dragged))) {
        ShowMessage("Hold the card and drag it onto the field");
    } else {
        const char *problem = FarmCheckBlock(&farm, x, y, dragged);
        if (problem == NULL) {
            const Tool tool = CardTool(dragged);
            const ToolState before = (tool == TOOL_NONE) ? TOOL_FOR_SALE : farm.tools[tool];
            FarmPlaceBlock(&farm, x, y, dragged);
            ReportWornTool(tool, before);
        } else {
            ShowMessage(problem);
        }
    }
    dragged = CARD_NONE;
    draggedFromHand = false;
}

static void HandleInput(void)
{
    const Vector2 mouse = GetMousePosition();
    int x, y;
    const bool onField = TileAt(mouse, &x, &y);

    if (IsKeyPressed(KEY_SPACE)) paused = !paused;
    if (IsKeyPressed(KEY_ONE)) SelectSpeed(SPEED_NORMAL);
    if (IsKeyPressed(KEY_TWO)) SelectSpeed(SPEED_FAST);
    if (IsKeyPressed(KEY_THREE)) SelectSpeed(SPEED_SUPER);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        harvesting = onField;
        sweepX = x;
        sweepY = y;

        if (CheckCollisionPointRec(mouse, SpeedButtonRect(0))) paused = !paused;
        for (int i = 0; i < SPEED_COUNT; i++)
            if (CheckCollisionPointRec(mouse, SpeedButtonRect(i + 1))) SelectSpeed(i);

        for (int card = 0; card < CARD_COUNT; card++) {
            if (IsCropCard(card) || !CheckCollisionPointRec(mouse, CardRect(card))) continue;
            if (CanDrag(card)) dragged = card;
            else ShowMessage(CantDragReason(card));
        }
        for (int tool = 0; tool < TOOL_COUNT; tool++)
            if (CheckCollisionPointRec(mouse, ToolRect(tool))) PressTool(tool, CheckCollisionPointRec(mouse, ToolBuyRect(tool)));
        if (CheckCollisionPointRec(mouse, MarketRect())) PressMarket();
        if (dragged == CARD_NONE) DragCropAt(mouse);
    }

    if (harvesting && onField) HarvestAt(x, y);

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

static void DrawLeaf(float x, float y, float width, float height, Color color)
{
    DrawEllipse((int)x, (int)y, width, height, color);
}

static void DrawApple(float x, float y, float radius)
{
    DrawLineEx((Vector2){ x, y - radius*0.6f }, (Vector2){ x + radius*0.2f, y - radius*1.5f }, radius*0.25f, WOOD);
    DrawLeaf(x + radius*0.65f, y - radius*1.25f, radius*0.5f, radius*0.25f, LEAF);
    DrawCircleV((Vector2){ x - radius*0.35f, y }, radius*0.8f, APPLE);
    DrawCircleV((Vector2){ x + radius*0.35f, y }, radius*0.8f, APPLE);
    DrawCircleV((Vector2){ x - radius*0.5f, y - radius*0.25f }, radius*0.2f, Fade(WHITE, 0.7f));
}

// Draws a tree standing on (x, bottom). growth is 0.25 to 1, and the apples show up near the end.
static void DrawAppleTree(float x, float bottom, float height, float unit, float growth)
{
    static const Vector2 APPLES[] = { { -7, -3 }, { 5, -7 }, { 8, 3 }, { -1, 4 } };
    const float crown = 11*unit*growth;
    const float y = bottom - height + crown;
    DrawLineEx((Vector2){ x, bottom }, (Vector2){ x, y }, 5*unit*growth, WOOD);
    DrawCircleV((Vector2){ x - crown*0.6f, y + crown*0.35f }, crown*0.75f, LEAF_DARK);
    DrawCircleV((Vector2){ x + crown*0.6f, y + crown*0.35f }, crown*0.75f, LEAF_DARK);
    DrawCircleV((Vector2){ x, y }, crown, LEAF_DARK);
    DrawCircleV((Vector2){ x - crown*0.15f, y - crown*0.15f }, crown*0.75f, LEAF);
    if (growth < 0.6f) return;
    for (int i = 0; i < 4; i++)
        DrawCircleV((Vector2){ x + APPLES[i].x*unit*growth, y + APPLES[i].y*unit*growth }, 2.8f*unit*(growth - 0.3f)/0.7f, APPLE);
}

// Draws a crop standing on (x, bottom). size is its full-grown height, growth is 0 to 1.
static void DrawCrop(Crop crop, float x, float bottom, float size, float growth)
{
    const float height = size*(0.2f + 0.8f*growth);
    const float unit = size/36;

    if (growth < 0.25f) {
        DrawLineEx((Vector2){ x, bottom }, (Vector2){ x, bottom - height }, 2*unit, LEAF);
        DrawLeaf(x - 4*unit, bottom - height, 4*unit, 2*unit, LEAF);
        DrawLeaf(x + 4*unit, bottom - height, 4*unit, 2*unit, LEAF);
        return;
    }

    if (crop == CROP_APPLE) {
        DrawAppleTree(x, bottom, height, unit, growth);
    } else if (crop == CROP_WHEAT) {
        const Color stem = ColorLerp(LEAF, WHEAT, (growth - 0.25f)/0.75f);
        for (int i = -1; i <= 1; i++) {
            const Vector2 foot = { x + i*4*unit, bottom };
            const Vector2 tip = { x + i*10*unit, bottom - height + (i ? 4 : 0)*unit };
            DrawLineEx(foot, tip, 1.8f*unit, stem);
            if (growth < 0.6f) continue;
            for (int grain = 0; grain < 4; grain++) {
                const float y = tip.y + grain*3.4f*unit;
                DrawLeaf(tip.x - 1.9f*unit, y, 2.2f*unit, 2.4f*unit, stem);
                DrawLeaf(tip.x + 1.9f*unit, y, 2.2f*unit, 2.4f*unit, stem);
            }
        }
    } else {
        DrawLineEx((Vector2){ x, bottom }, (Vector2){ x, bottom - height }, 3*unit, LEAF_DARK);
        for (int i = 0; i < 3; i++) {
            const float y = bottom - height*(0.3f + 0.28f*i);
            const float reach = (13 - 2*i)*unit*growth;
            DrawLineEx((Vector2){ x, y + 4*unit }, (Vector2){ x - reach, y - 2*unit }, 2.6f*unit, LEAF);
            DrawLineEx((Vector2){ x, y + 4*unit }, (Vector2){ x + reach, y - 2*unit }, 2.6f*unit, LEAF);
        }
        if (growth >= 0.6f) {
            const float cob = (growth - 0.3f)/0.7f;
            DrawLeaf(x, bottom - height*0.58f, 5*unit*cob, 10*unit*cob, CORN);
            DrawLeaf(x - 4*unit*cob, bottom - height*0.48f, 2.6f*unit*cob, 7*unit*cob, LEAF_DARK);
            DrawLeaf(x + 4*unit*cob, bottom - height*0.48f, 2.6f*unit*cob, 7*unit*cob, LEAF_DARK);
        }
    }
}

// Draws a harvested crop in the same place as DrawCrop.
static void DrawProduce(Crop crop, float x, float bottom, float size)
{
    if (crop == CROP_APPLE) DrawApple(x, bottom - size*0.4f, size*0.3f);
    else DrawCrop(crop, x, bottom, size, 1);
}

static void DrawSun(float x, float y, float radius)
{
    for (int i = 0; i < 8; i++) {
        const float angle = i*PI/4;
        const Vector2 direction = { cosf(angle), sinf(angle) };
        DrawLineEx((Vector2){ x + direction.x*radius*1.25f, y + direction.y*radius*1.25f },
                   (Vector2){ x + direction.x*radius*1.75f, y + direction.y*radius*1.75f }, radius*0.3f, SUN);
    }
    DrawCircleV((Vector2){ x, y }, radius, SUN);
}

static void DrawDrop(float x, float y, float radius)
{
    DrawTriangle((Vector2){ x, y - radius*2 }, (Vector2){ x - radius*0.88f, y - radius*0.45f },
                 (Vector2){ x + radius*0.88f, y - radius*0.45f }, WATER);
    DrawCircleV((Vector2){ x, y }, radius, WATER);
    DrawCircleV((Vector2){ x - radius*0.35f, y + radius*0.1f }, radius*0.25f, Fade(WHITE, 0.7f));
}

static void DrawSeed(Crop crop, float x, float y, float radius)
{
    const Color COLORS[CROP_COUNT] = { WHEAT, CORN, { 112, 62, 34, 255 } };
    const Color color = COLORS[crop];
    if (crop == CROP_CORN) DrawCircleV((Vector2){ x, y }, radius, color);
    else DrawLeaf(x, y, radius*0.7f, radius*1.3f, color);
    DrawCircleV((Vector2){ x - radius*0.2f, y - radius*0.3f }, radius*0.25f, Fade(WHITE, 0.6f));
}

static void DrawShovel(float x, float y, float height)
{
    const float unit = height/60;
    const Color wood = { 168, 112, 60, 255 };
    const Color steel = { 128, 140, 150, 255 };
    DrawRectangleRounded((Rectangle){ x - 9*unit, y - 30*unit, 18*unit, 5*unit }, 0.8f, 4, wood);
    DrawRectangleRec((Rectangle){ x - 2*unit, y - 28*unit, 4*unit, 36*unit }, wood);
    DrawRectangleRounded((Rectangle){ x - 10*unit, y + 6*unit, 20*unit, 16*unit }, 0.3f, 4, steel);
    DrawTriangle((Vector2){ x - 10*unit, y + 19*unit }, (Vector2){ x, y + 32*unit },
                 (Vector2){ x + 10*unit, y + 19*unit }, steel);
}

static void DrawWateringCan(float x, float y, float height)
{
    const float unit = height/60;
    const Color metal = { 70, 132, 168, 255 };
    const Color dark = ColorBrightness(metal, -0.3f);
    DrawRing((Vector2){ x + 20*unit, y + 4*unit }, 12*unit, 17*unit, -100, 100, 24, dark);
    DrawLineEx((Vector2){ x - 14*unit, y + 20*unit }, (Vector2){ x - 38*unit, y - 14*unit }, 7*unit, metal);
    DrawLineEx((Vector2){ x - 46*unit, y - 9*unit }, (Vector2){ x - 31*unit, y - 20*unit }, 6*unit, dark);
    DrawRectangleRounded((Rectangle){ x - 20*unit, y - 14*unit, 42*unit, 42*unit }, 0.2f, 6, metal);
    DrawRectangleRec((Rectangle){ x - 20*unit, y - 6*unit, 42*unit, 5*unit }, dark);
    for (int i = 0; i < 3; i++) DrawCircleV((Vector2){ x - (50 - i*7)*unit, y + (4 + (i%2)*9)*unit }, 3*unit, WATER);
}

static void DrawHoe(float x, float y, float height)
{
    const float unit = height/60;
    const Color wood = { 168, 112, 60, 255 };
    const Color steel = { 128, 140, 150, 255 };
    DrawLineEx((Vector2){ x - 22*unit, y + 28*unit }, (Vector2){ x + 14*unit, y - 24*unit }, 5*unit, wood);
    DrawLineEx((Vector2){ x + 10*unit, y - 27*unit }, (Vector2){ x + 27*unit, y - 15*unit }, 6*unit, steel);
    DrawLineEx((Vector2){ x + 27*unit, y - 19*unit }, (Vector2){ x + 17*unit, y + 5*unit }, 11*unit, steel);
}

static void DrawSickle(float x, float y, float height)
{
    const float unit = height/60;
    const Color wood = { 168, 112, 60, 255 };
    const Color steel = { 128, 140, 150, 255 };
    // The blade is a crescent: thick in the middle, with a sharp tip.
    const Vector2 center = { x + 2*unit, y - 6*unit };
    for (int i = 0; i < 24; i++) {
        const float from = (100 - i*10)*DEG2RAD;
        const float to = (100 - (i + 1.3f)*10)*DEG2RAD;
        const float width = (1.5f + 7*sinf((i + 1)*PI/26))*unit;
        DrawLineEx((Vector2){ center.x + cosf(from)*21*unit, center.y + sinf(from)*21*unit },
                   (Vector2){ center.x + cosf(to)*21*unit, center.y + sinf(to)*21*unit }, width, steel);
    }
    DrawLineEx((Vector2){ center.x + 1*unit, center.y + 19*unit }, (Vector2){ x - 14*unit, y + 32*unit }, 7*unit, wood);
}

static void DrawCoin(float x, float y, float radius)
{
    DrawCircleV((Vector2){ x, y }, radius, (Color){ 176, 122, 24, 255 });
    DrawCircleV((Vector2){ x, y }, radius*0.82f, SUN);
    DrawRing((Vector2){ x, y }, radius*0.5f, radius*0.62f, 0, 360, 24, (Color){ 214, 152, 32, 255 });
}

static void DrawSoil(Rectangle area, bool wet)
{
    const Color base = wet ? SOIL_WET : SOIL;
    DrawRectangleRec(area, base);
    const float row = area.height/4;
    for (int i = 0; i < 4; i++)
        DrawRectangleRec((Rectangle){ area.x, area.y + (i + 0.6f)*row, area.width, row*0.3f },
                         ColorBrightness(base, -0.22f));
}

// built is 0 to 1. The walls rise first, then the roof goes on.
static void DrawWarehouse(Rectangle area, float built)
{
    const Color wall = { 178, 74, 52, 255 };
    const Color roof = { 92, 78, 70, 255 };
    const Color trim = { 246, 232, 204, 255 };
    const float unit = area.height/40;
    const float bottom = area.y + area.height - 3*unit;
    const float left = area.x + 6*unit;
    const float width = area.width - 12*unit;
    const float height = 20*unit*fminf(built/0.7f, 1);

    DrawRectangleRec((Rectangle){ left - 2*unit, bottom - unit, width + 4*unit, 3*unit }, (Color){ 150, 142, 130, 255 });
    DrawRectangleRec((Rectangle){ left, bottom - height, width, height }, wall);
    for (float x = left + 6*unit; x < left + width; x += 6*unit)
        DrawLineEx((Vector2){ x, bottom - height }, (Vector2){ x, bottom }, unit, ColorBrightness(wall, -0.2f));

    if (built < 1) {
        // Scaffolding
        const Color wood = { 214, 168, 104, 255 };
        for (int i = 0; i <= 3; i++) {
            const float x = left + i*width/3;
            DrawLineEx((Vector2){ x, bottom }, (Vector2){ x, bottom - 25*unit }, 1.6f*unit, wood);
        }
        for (int i = 1; i <= 2; i++)
            DrawLineEx((Vector2){ left - 2*unit, bottom - i*11*unit }, (Vector2){ left + width + 2*unit, bottom - i*11*unit }, 1.6f*unit, wood);
    }
    if (built < 0.7f) return;

    const float centerX = left + width/2;
    const float eaves = bottom - 19*unit;
    DrawTriangle((Vector2){ centerX, eaves - 15*unit }, (Vector2){ left - 4*unit, eaves },
                 (Vector2){ left + width + 4*unit, eaves }, roof);
    if (built < 1) return;

    const Rectangle door = { centerX - 9*unit, bottom - 15*unit, 18*unit, 15*unit };
    DrawRectangleRec(door, ColorBrightness(wall, -0.35f));
    DrawLineEx((Vector2){ door.x, door.y }, (Vector2){ door.x + door.width, bottom }, 1.5f*unit, trim);
    DrawLineEx((Vector2){ door.x + door.width, door.y }, (Vector2){ door.x, bottom }, 1.5f*unit, trim);
    DrawRectangleLinesEx(door, 1.5f*unit, trim);
}

// ---------------------------------------------------------------- Field

static void DrawBar(Rectangle tile, float progress, Color color)
{
    const Rectangle bar = { tile.x + 4, tile.y + TILE - 7, tile.width - 8, 4 };
    DrawRectangleRec(bar, Fade(BLACK, 0.45f));
    DrawRectangleRec((Rectangle){ bar.x, bar.y, bar.width*progress, bar.height }, color);
}

static Color CardColor(Card card)
{
    switch (card) {
        case CARD_SOIL: return (Color){ 206, 152, 100, 255 };
        case CARD_WATER: return (Color){ 110, 190, 250, 255 };
        case CARD_SUN: return SUN;
        case CARD_SHOVEL:
        case CARD_WAREHOUSE: return PAPER;
        default: return WHEAT;
    }
}

static void DrawTile(int x, int y)
{
    const Tile *tile = &farm.tiles[y][x];
    const Rectangle area = TileRect(x, y);
    const float centerX = area.x + TILE/2.0f;
    const float bottom = area.y + TILE - 8;

    if (tile->stage == STAGE_GRASS || tile->stage == STAGE_WAREHOUSE) {
        const bool light = (x + y)%2 == 0;
        DrawRectangleRec(area, light ? (Color){ 132, 184, 84, 255 } : (Color){ 124, 176, 78, 255 });
        if ((x*7 + y*13)%5 == 0) {
            const int bladeX = (int)area.x + 8 + (x*11 + y*5)%20;
            const int bladeY = (int)area.y + 12 + (x*3 + y*17)%16;
            DrawRectangle(bladeX, bladeY, 2, 6, LEAF);
            DrawRectangle(bladeX + 4, bladeY + 2, 2, 4, LEAF);
        }
    } else {
        const bool wet = tile->watered || tile->stage == STAGE_GROWING || tile->stage == STAGE_RIPE;
        DrawSoil((Rectangle){ area.x + 1, area.y + 1, TILE - 2, TILE - 2 }, wet);
    }

    if (tile->sunCrops > 0) DrawRectangleRec(area, Fade(SUN, 0.18f));

    if (tile->stage == STAGE_SEEDED) {
        for (int i = -1; i <= 1; i++) DrawSeed(tile->crop, centerX + i*10, area.y + 20, 4);
    } else if (tile->stage == STAGE_GROWING) {
        DrawCrop(tile->crop, centerX, bottom, 30, tile->growth);
        if (tile->applying == CARD_NONE) DrawBar(area, tile->growth, (Color){ 150, 220, 90, 255 });
    } else if (tile->stage == STAGE_RIPE) {
        const float pulse = 0.6f + 0.4f*sinf((float)GetTime()*5);
        DrawCrop(tile->crop, centerX, bottom + 4, 33, 1);
        DrawRectangleLinesEx(area, 3, Fade(WHITE, pulse));
    }

    // On top of the crop, with the number of crops the sun has left
    if (tile->sunCrops > 0) {
        const char *crops = TextFormat("%d", tile->sunCrops);
        const float width = MeasureText(crops, 10) + 19.0f;
        const Rectangle badge = { area.x + TILE - width - 1, area.y + 1, width, 14 };
        DrawRectangleRounded(badge, 0.4f, 4, Fade(INK, 0.85f));
        DrawText(crops, (int)badge.x + 3, (int)badge.y + 2, 10, PAPER);
        DrawSun(badge.x + width - 8, badge.y + 7, 3);
    }

    // Warehouses cover several squares, so DrawWarehouses draws them.
    if (tile->applying != CARD_NONE && tile->applying != CARD_WAREHOUSE) {
        const float duration = CardApplyTime(tile->applying);
        const float progress = (duration > 0) ? fminf(tile->applyElapsed/duration, 1) : 1;
        if (tile->applying == CARD_SOIL)
            DrawSoil((Rectangle){ area.x + 1, area.y + 1, (TILE - 2)*progress, TILE - 2 }, false);
        else if (tile->applying == CARD_WATER)
            DrawDrop(centerX, area.y + 12 + 12*progress, 5);
        else if (tile->applying == CARD_SUN)
            DrawSun(centerX, area.y + 16, 6);
        else if (tile->applying == CARD_SHOVEL)
            DrawShovel(centerX, area.y + 12 + 4*progress, 24);
        else
            DrawSeed(CardCrop(tile->applying), centerX, area.y + 8 + 12*progress, 4);
        DrawBar(area, progress, CardColor(tile->applying));
    }
}

static void DrawWarehouses(void)
{
    for (int y = 0; y < FARM_SIZE; y++) {
        for (int x = 0; x < FARM_SIZE; x++) {
            const Tile *tile = &farm.tiles[y][x];
            const bool building = tile->applying == CARD_WAREHOUSE;
            if (tile->part != 0 || (!building && tile->stage != STAGE_WAREHOUSE)) continue;

            const float duration = CardApplyTime(CARD_WAREHOUSE);
            const float progress = (building && duration > 0) ? fminf(tile->applyElapsed/duration, 1) : 1;
            Rectangle area = TileRect(x, y);
            area.width *= WAREHOUSE_TILES;
            DrawWarehouse(area, building ? fminf(progress, 0.99f) : 1);
            if (building) DrawBar(area, progress, CardColor(CARD_WAREHOUSE));
        }
    }
}

static Rectangle BlockRect(Block block)
{
    const Rectangle corner = TileRect(block.x, block.y);
    return (Rectangle){ corner.x, corner.y, (float)TILE*block.size, (float)TILE*block.size };
}

static bool BlockHasRipe(Block block)
{
    for (int row = block.y; row < block.y + block.size; row++)
        for (int column = block.x; column < block.x + block.size; column++)
            if (farm.tiles[row][column].stage == STAGE_RIPE) return true;
    return false;
}

static void DrawField(void)
{
    DrawRectangleRounded((Rectangle){ FIELD_X - 8, FIELD_Y - 8, FIELD_SIZE + 16, FIELD_SIZE + 16 }, 0.02f, 6, BORDER);
    for (int y = 0; y < FARM_SIZE; y++)
        for (int x = 0; x < FARM_SIZE; x++) DrawTile(x, y);
    DrawWarehouses();

    int x, y;
    if (!TileAt(GetMousePosition(), &x, &y)) return;
    if (dragged != CARD_NONE) {
        const bool fits = FarmCheckBlock(&farm, x, y, dragged) == NULL;
        const Block block = FarmBlock(&farm, x, y, CardTool(dragged));
        Rectangle target = BlockRect(block);
        if (dragged == CARD_WAREHOUSE) {
            target.x = TileRect(WarehouseLeft(x), y).x;
            target.width *= WAREHOUSE_TILES;
        }
        if (block.size == 1 || !fits) DrawRectangleRec(target, Fade(fits ? WHITE : BAD, 0.35f));
        else {
            // Only the squares that will take the card light up.
            int left = FarmToolReach(&farm, CardTool(dragged));
            for (int i = 0; i < block.size*block.size && left > 0; i++) {
                int column, row;
                FarmBlockTile(block, x, y, i, &column, &row);
                if (FarmCheckCard(&farm, column, row, dragged) != NULL) continue;
                DrawRectangleRec(TileRect(column, row), Fade(WHITE, 0.35f));
                left--;
            }
        }
        DrawRectangleLinesEx(target, 3, fits ? WHITE : BAD);
    } else {
        const Block block = HarvestBlock(x, y);
        const bool harvest = BlockHasRipe(block);
        DrawRectangleLinesEx(harvest ? BlockRect(block) : TileRect(x, y), harvest ? 3 : 2, Fade(WHITE, 0.8f));
    }
}

static void DrawPopups(void)
{
    for (int i = 0; i < CROP_COUNT; i++) {
        const Popup *popup = &popups[i];
        if (popup->harvest.seeds + popup->harvest.yield == 0 || popup->age >= POPUP_SECONDS) continue;

        const float alpha = 1 - popup->age/POPUP_SECONDS;
        const char *text = TextFormat("+%d %s  +%d seed%s", popup->harvest.yield,
            (popup->harvest.crop == CROP_APPLE && popup->harvest.yield != 1) ? "Apples" : CROP_NAMES[popup->harvest.crop], popup->harvest.seeds, (popup->harvest.seeds == 1) ? "" : "s");
        const float width = MeasureText(text, 20) + 16.0f;
        const float x = fminf(fmaxf(popup->position.x, FIELD_X + width/2), FIELD_X + FIELD_SIZE - width/2);
        const float y = fmaxf(popup->position.y - 14 - popup->age*24, 6);
        DrawRectangleRounded((Rectangle){ x - width/2, y - 4, width, 28 }, 0.4f, 6, Fade(INK, 0.85f*alpha));
        DrawTextCentered(text, x, y, 20, Fade(PAPER, alpha));
    }
}

// ---------------------------------------------------------------- Cards and controls

static void DrawCardPicture(Card card, float x, float y, float scale)
{
    switch (card) {
        case CARD_SOIL:
            DrawSoil((Rectangle){ x - 34*scale, y - 26*scale, 68*scale, 52*scale }, false);
            break;
        case CARD_WHEAT_SEED:
        case CARD_CORN_SEED:
        case CARD_APPLE_SEED:
            DrawCrop(CardCrop(card), x - 16*scale, y + 34*scale, 68*scale, 1);
            DrawSeed(CardCrop(card), x + 20*scale, y + 24*scale, 8*scale);
            DrawSeed(CardCrop(card), x + 36*scale, y + 10*scale, 8*scale);
            break;
        case CARD_WATER: DrawDrop(x, y + 12*scale, 22*scale); break;
        case CARD_SUN: DrawSun(x, y, 20*scale); break;
        case CARD_SHOVEL: DrawShovel(x, y, 84*scale); break;
        case CARD_WHEAT:
        case CARD_CORN:
        case CARD_APPLE: DrawProduce(CardCrop(card), x, y + 38*scale, 78*scale); break;
        case CARD_WAREHOUSE: DrawWarehouse((Rectangle){ x - 48*scale, y - 24*scale, 96*scale, 48*scale }, 1); break;
        default: break;
    }
}

static const char *CardNote(Card card)
{
    if (card == CARD_SUN) return TextFormat("%gx, %g crop%s", SettingGet(SET_SUN_BOOST), SettingGet(SET_SUN_CROPS),
        (SettingGet(SET_SUN_CROPS) == 1) ? "" : "s");
    if (card == CARD_SHOVEL) return "Clears soil";
    if (IsSeedCard(card))
        return TextFormat("Ripe in %gs", SettingGet(CropSetting(CardCrop(card), SET_WHEAT_GROW_TIME)));
    return TextFormat("Takes %gs", CardApplyTime(card));
}

static void DrawWarehouseCard(Rectangle area)
{
    const int corn = (int)SettingGet(SET_WAREHOUSE_CORN);
    const int coins = (int)SettingGet(SET_WAREHOUSE_COINS);
    const int x = (int)area.x + 142;
    DrawCardPicture(CARD_WAREHOUSE, area.x + 72, area.y + 43, 1.1f);
    DrawText(CARD_NAMES[CARD_WAREHOUSE], x, (int)area.y + TITLE_Y, 20, INK);

    // What you are short of is red.
    const char *cornText = TextFormat("%d", corn);
    const int coinX = x + 22 + MeasureText(cornText, 20) + 28;
    DrawCrop(CROP_CORN, x + 8.0f, area.y + 56, 26, 1);
    DrawText(cornText, x + 22, (int)area.y + 35, 20, (farm.crops[CROP_CORN] < corn) ? BAD : INK);
    DrawCoin(coinX, area.y + 44, 9);
    DrawText(TextFormat("%d", coins), coinX + 15, (int)area.y + 35, 20, (farm.coins < coins) ? BAD : INK);

    DrawText(TextFormat("Holds %g, takes %gs", SettingGet(SET_WAREHOUSE_STORAGE), CardApplyTime(CARD_WAREHOUSE)),
             x, (int)area.y + NOTE_Y, 20, INK_SOFT);
}

static void DrawStorage(void)
{
    const Rectangle area = StorageRect();
    DrawRectangleRounded(area, 0.1f, 8, ColorBrightness(PANEL, -0.12f));
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, INK_SOFT);
    DrawTextCentered(TextFormat("Stored %d/%d", FarmStored(&farm), FarmCapacity(&farm)),
                     area.x + area.width/2, area.y + 8, 20, INK);
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        const Rectangle half = StoredCropRect(crop);
        const int count = farm.crops[crop] - farm.hand[crop];
        const bool lifted = count > 0 && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), half);
        const float centerX = half.x + half.width/2;
        DrawProduce(crop, centerX, area.y + area.height - (lifted ? 32 : 28), area.height*0.36f);
        DrawTextCentered(TextFormat("%d", count), centerX, area.y + area.height - 24, 20, (count > 0) ? INK : INK_SOFT);
    }
}

static void DrawHandCard(Crop crop, float x, float y, float height)
{
    const Color EDGES[CROP_COUNT] = { WHEAT, LEAF, APPLE };
    const Rectangle area = { x, y, HAND_CARD_WIDTH, height };
    DrawRectangleRounded(area, 0.15f, 5, PAPER);
    // The colored edge tells the crops apart when only a sliver shows.
    DrawRectangleRec((Rectangle){ x + 2, y + 6, 5, area.height - 12 }, EDGES[crop]);
    DrawRectangleRoundedLinesEx(area, 0.15f, 5, 2, INK);
    DrawProduce(crop, x + HAND_CARD_WIDTH/2.0f + 3, y + height*0.82f, height*0.62f);
}

static void DrawHand(void)
{
    const Rectangle area = HandRect();
    const int cards = HandTotal();
    if (cards == 0) {
        DrawRectangleRoundedLinesEx(area, 0.1f, 8, 2, Fade(INK_SOFT, 0.5f));
        DrawTextCentered((FarmCapacity(&farm) > 0) ? "Your hand is empty" : "Your hand. Harvested crops go here.", area.x + area.width/2, area.y + area.height/2 - 9, 20, INK_SOFT);
        return;
    }

    const float spacing = HandSpacing(cards);
    const int hovered = (dragged == CARD_NONE) ? HandCardAt(GetMousePosition()) : -1;
    const int step = (cards + HAND_CARDS_DRAWN - 1)/HAND_CARDS_DRAWN;
    for (int i = 0; i < cards; i += step) DrawHandCard(HandCrop(i), area.x + i*spacing, area.y + 9, area.height - 9);
    if (hovered >= 0) DrawHandCard(HandCrop(hovered), area.x + hovered*spacing, area.y + 1, area.height - 9);

    const char *count = TextFormat("%d", cards);
    const float width = fmaxf(MeasureText(count, 20) + 18.0f, 34);
    const Rectangle badge = { area.x + area.width - width + 8, area.y - 8, width, 28 };
    DrawRectangleRounded(badge, 0.5f, 6, (spacing < HAND_CARD_WIDTH/4.0f) ? BAD : LEAF_DARK);
    DrawTextCentered(count, badge.x + width/2 + 1, badge.y + 5, 20, WHITE);
}

static void DrawCard(Card card)
{
    Rectangle area = CardRect(card);
    const bool usable = CanDrag(card);
    const bool lifted = usable && dragged == CARD_NONE && CheckCollisionPointRec(GetMousePosition(), area);
    if (lifted) area.y -= 6;

    const float centerX = area.x + area.width/2;
    DrawRectangleRounded((Rectangle){ area.x + 3, area.y + 5, area.width, area.height }, 0.1f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(area, 0.1f, 8, PAPER);
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, (lifted || dragged == card) ? SUN : INK);
    if (card == CARD_WAREHOUSE) {
        DrawWarehouseCard(area);
    } else {
        DrawTextCentered(CARD_NAMES[card], centerX, area.y + TITLE_Y, 20, INK);
        DrawCardPicture(card, centerX - (IsSeedCard(card) ? 12 : 0), area.y + 45, 0.42f);
        DrawTextCentered(CardNote(card), centerX, area.y + NOTE_Y, 20, INK_SOFT);
    }

    if (IsSeedCard(card)) {
        const char *count = TextFormat("%d", farm.seeds[CardCrop(card)]);
        const float width = fmaxf(MeasureText(count, 20) + 18.0f, 34);
        // Between the name and the note, which both need the full width
        const Rectangle badge = { area.x + area.width - width + 5, area.y + 30, width, 28 };
        DrawRectangleRounded(badge, 0.5f, 6, usable ? LEAF_DARK : BAD);
        DrawTextCentered(count, badge.x + width/2 + 1, badge.y + 5, 20, WHITE);
    }
    if (!usable) DrawRectangleRounded(area, 0.1f, 8, Fade(PANEL, 0.6f));
}

static void DrawPrice(int coins, float centerX, float y, bool affordable)
{
    const char *price = TextFormat("Buy %d", coins);
    const float width = MeasureText(price, 20) + 24.0f;
    DrawText(price, (int)(centerX - width/2), (int)y, 20, affordable ? INK : BAD);
    DrawCoin(centerX + width/2 - 8, y + 9, 8);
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

    if (tool == TOOL_WATERING_CAN) DrawWateringCan(pictureX + 4, area.y + 42, 36);
    else if (tool == TOOL_HOE) DrawHoe(pictureX, area.y + 44, 34);
    else DrawSickle(pictureX, area.y + 44, 34);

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

    // A stall with a striped awning
    for (int i = 0; i < 6; i++)
        DrawRectangleRec((Rectangle){ centerX - 30 + i*10, area.y + 28, 10, 9 }, (i%2 == 0) ? APPLE : WHITE);
    DrawRectangleRec((Rectangle){ centerX - 28, area.y + 37, 3, 21 }, WOOD);
    DrawRectangleRec((Rectangle){ centerX + 25, area.y + 37, 3, 21 }, WOOD);
    DrawRectangleRec((Rectangle){ centerX - 28, area.y + 52, 56, 6 }, WOOD);
    for (int i = -1; i <= 1; i++) DrawSeed(CROP_APPLE, centerX + i*13, area.y + 46, 5);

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
    DrawTextCentered(all ? "All" : "One", centerX, area.y + TITLE_Y, 20, INK);
    DrawTextCentered(TextFormat("%d", count), centerX, area.y + 29, 30, INK);
    const char *coins = TextFormat("+%d", count*CardCoins(dragged));
    const float width = MeasureText(coins, 20) + 22.0f;
    DrawCoin(centerX - width/2 + 8, area.y + NOTE_Y + 9, 8);
    DrawText(coins, (int)(centerX - width/2) + 22, (int)area.y + NOTE_Y, 20, INK);
}

static void DrawDiscardPile(void)
{
    const Rectangle area = DiscardRect();
    const float centerX = area.x + area.width/2;
    const bool open = dragged != CARD_NONE && FarmCheckDiscard(&farm, dragged) == NULL;

    DrawRectangleRounded(area, 0.1f, 8, open ? PAPER : ColorBrightness(PANEL, -0.12f));
    DrawRectangleRoundedLinesEx(area, 0.1f, 8, 3, open ? SUN : INK_SOFT);
    if (open) {
        DrawDiscardHalf(false);
        DrawDiscardHalf(true);
        DrawLineEx((Vector2){ centerX, area.y + 14 }, (Vector2){ centerX, area.y + area.height - 14 }, 2, INK_SOFT);
        return;
    }

    DrawTextCentered("Discard pile", centerX, area.y + TITLE_Y, 20, INK);
    for (int i = 0; i < 3; i++) {
        const Rectangle card = { centerX - 22 + i*4, area.y + 27 + i*2, 36, 30 };
        DrawRectangleRounded(card, 0.15f, 6, PAPER);
        DrawRectangleRoundedLinesEx(card, 0.15f, 6, 2, INK_SOFT);
        if (i < 2) continue;
        if (lastDiscarded == CARD_NONE) DrawCoin(card.x + 18, card.y + 15, 9);
        else DrawCardPicture(lastDiscarded, card.x + 18, card.y + 15, 0.3f);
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
    DrawCoin(SIDE_X + 13, 149, 13);
    DrawText(TextFormat("%d coin%s", farm.coins, (farm.coins == 1) ? "" : "s"), SIDE_X + 34, 140, 20, INK);

    const int seconds = (int)farm.time;
    const char *clock = TextFormat("Time %d:%02d", seconds/60, seconds%60);
    DrawText(clock, SIDE_X + SIDE_WIDTH - MeasureText(clock, 20), 140, 20, INK);
}

static const char *TileNote(int x, int y)
{
    const Tile *tile = &farm.tiles[y][x];
    const char *crop = CROP_NAMES[tile->crop];
    if (tile->applying == CARD_SHOVEL)
        return TextFormat("Removing soil, %.1fs left", fmaxf(CardApplyTime(CARD_SHOVEL) - tile->applyElapsed, 0));
    if (tile->applying == CARD_WAREHOUSE)
        return TextFormat("Building a warehouse, %.1fs left", fmaxf(CardApplyTime(CARD_WAREHOUSE) - tile->applyElapsed, 0));
    if (tile->applying != CARD_NONE)
        return TextFormat("Applying %s, %.1fs left", TextToLower(CARD_NAMES[tile->applying]),
            fmaxf(CardApplyTime(tile->applying) - tile->applyElapsed, 0));

    switch (tile->stage) {
        case STAGE_GRASS: return "Grass. Drop a soil card here.";
        case STAGE_SOIL: return tile->watered ? "Watered soil. Ready for a seed." : "Soil. Ready for a seed or water.";
        case STAGE_SEEDED: return TextFormat("%s seed. Needs water.", crop);
        case STAGE_GROWING: {
            const double boost = (tile->sunCrops > 0) ? SettingGet(SET_SUN_BOOST) : 1;
            const double left = (1 - tile->growth)*SettingGet(CropSetting(tile->crop, SET_WHEAT_GROW_TIME))/boost;
            return TextFormat("%s, ripe in %.1fs%s", PLANT_NAMES[tile->crop], left, (tile->sunCrops > 0) ? " with sun" : "");
        }
        case STAGE_WAREHOUSE: return TextFormat("Warehouse. Holds %g crops.", SettingGet(SET_WAREHOUSE_STORAGE));
        default: return TextFormat("Ripe %s. Click to harvest.", TextToLower(PLANT_NAMES[tile->crop]));
    }
}

// NULL if there is no sun on the tile
static const char *SunNote(int x, int y)
{
    const Tile *tile = &farm.tiles[y][x];
    if (tile->sunCrops <= 0) return NULL;
    return TextFormat("Sun for %d %scrop%s%s.", tile->sunCrops, (tile->stage == STAGE_SOIL) ? "more " : "",
        (tile->sunCrops == 1) ? "" : "s", (tile->stage == STAGE_SOIL) ? "" : ", counting this one");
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
    const int size = (int)SettingGet(SET_TOOL_SIZE);
    if (farm.tools[tool] == TOOL_FOR_SALE)
        return TextFormat("%s %d plots at once, %g in total.", ACTIONS[tool], size*size, SettingGet(SET_TOOL_PLOTS));
    return TextFormat("%s %d plots at once. %d left.", ACTIONS[tool], size*size, farm.toolPlots[tool]);
}

static void DrawStatus(void)
{
    int x, y;
    Tool tool;
    if (messageLeft > 0) DrawText(message, SIDE_X, 668, 20, messageColor);
    else if ((tool = ToolAt(GetMousePosition())) != TOOL_NONE) {
        static const char *const HINTS[] = { "Click to buy.", "Click to turn on.", "Click to turn off." };
        DrawText(ToolNote(tool), SIDE_X, 668, 20, INK);
        const bool buyMore = farm.tools[tool] != TOOL_FOR_SALE && CheckCollisionPointRec(GetMousePosition(), ToolBuyRect(tool));
        DrawText(buyMore ? TextFormat("Click to add %g plots.", SettingGet(SET_TOOL_PLOTS)) : HINTS[farm.tools[tool]],
                 SIDE_X, 692, 20, INK_SOFT);
    }
    else if (CheckCollisionPointRec(GetMousePosition(), DiscardRect()))
        DrawText("Drop spare seeds or crops here for coins.", SIDE_X, 668, 20, INK);
    else if (CheckCollisionPointRec(GetMousePosition(), MarketRect())) {
        DrawText(TextFormat("Sells apple seeds for %g coins each.", SettingGet(SET_APPLE_SEED_PRICE)), SIDE_X, 668, 20, INK);
        DrawText("Click to buy 1.", SIDE_X, 692, 20, INK_SOFT);
    }
    else if (HandCardAt(GetMousePosition()) >= 0) {
        const Crop crop = HandCrop(HandCardAt(GetMousePosition()));
        const int coins = CardCoins(CropCard(crop));
        DrawText(TextFormat("%s, worth %d coin%s. %d crop%s in your hand.", CROP_NAMES[crop], coins,
            (coins == 1) ? "" : "s", HandTotal(), (HandTotal() == 1) ? "" : "s"), SIDE_X, 668, 20, INK);
    }
    else if (TileAt(GetMousePosition(), &x, &y)) {
        DrawText(TileNote(x, y), SIDE_X, 668, 20, INK);
        const char *sun = SunNote(x, y);
        if (sun != NULL) DrawText(sun, SIDE_X, 692, 20, INK_SOFT);
    }
    else {
        DrawText("Drag soil, seed, then water. Click ripe crops.", SIDE_X, 668, 20, INK_SOFT);
        DrawText("Space: pause    1, 2, 3: speed", SIDE_X, 692, 20, INK_SOFT);
    }
}

static void DrawDraggedCard(void)
{
    if (dragged == CARD_NONE) return;
    const Vector2 mouse = GetMousePosition();
    // The open discard pile shows what will happen, so don't cover it.
    if (CheckCollisionPointRec(mouse, DiscardRect()) && FarmCheckDiscard(&farm, dragged) == NULL) return;
    // Below and right of the pointer, so the target tile stays visible.
    const Rectangle area = { mouse.x + 14, mouse.y + 14, 64, 76 };
    DrawRectangleRounded(area, 0.15f, 6, Fade(PAPER, 0.95f));
    DrawRectangleRoundedLinesEx(area, 0.15f, 6, 2, INK);
    DrawCardPicture(dragged, area.x + area.width/2, area.y + area.height/2, 0.6f);
}

static void DrawGame(void)
{
    ClearBackground(PANEL);
    DrawRectangle(0, 0, FIELD_X + FIELD_SIZE + 16, SCREEN_HEIGHT, (Color){ 104, 142, 70, 255 });

    DrawField();
    if (paused) {
        DrawRectangleLinesEx((Rectangle){ FIELD_X - 8, FIELD_Y - 8, FIELD_SIZE + 16, FIELD_SIZE + 16 }, 6, BAD);
        DrawRectangleRounded((Rectangle){ FIELD_X + FIELD_SIZE/2.0f - 60, 4, 120, 32 }, 0.4f, 6, BAD);
        DrawTextCentered("Paused", FIELD_X + FIELD_SIZE/2.0f, 11, 20, WHITE);
    }

    DrawText("Farming Cards", SIDE_X, 36, 30, LEAF_DARK);
    DrawSpeedButton(0, paused ? "Paused" : "Pause", paused);
    for (int i = 0; i < SPEED_COUNT; i++)
        DrawSpeedButton(i + 1, TextFormat("%s %gx", SPEED_NAMES[i], SettingGet(SET_SPEED_NORMAL + i)),
            !paused && speed == (Speed)i);
    DrawPurse();
    for (int card = 0; card < CARD_COUNT; card++)
        if (!IsCropCard(card)) DrawCard(card);
    DrawMarket();
    for (int tool = 0; tool < TOOL_COUNT; tool++) DrawToolCard(tool);
    DrawDiscardPile();
    if (FarmCapacity(&farm) > 0) DrawStorage();
    DrawHand();
    DrawStatus();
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
    lastDiscarded = CARD_NONE;
    dragged = CARD_NONE;
    draggedFromHand = false;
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
    for (int crop = 0; crop < CROP_COUNT; crop++) {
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
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Farming Cards");
    SetExitKey(KEY_NULL);
    NewFarm();

#if defined(PLATFORM_WEB)
    // The browser owns the main loop and calls us once per frame.
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) UpdateDrawFrame();
#endif

    CloseWindow();
    return 0;
}
