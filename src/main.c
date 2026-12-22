// Farming Cards: starter screen.
// It only proves that drawing and mouse input work. There are no game rules yet.

#include "raylib.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

static const Rectangle CARD = { 540, 250, 200, 280 };

static void DrawTextCentered(const char *text, int centerX, int y, int size, Color color)
{
    DrawText(text, centerX - MeasureText(text, size)/2, y, size, color);
}

static void DrawField(void)
{
    ClearBackground((Color){ 158, 211, 232, 255 });
    DrawRectangle(0, 420, SCREEN_WIDTH, 300, (Color){ 110, 78, 48, 255 });
    DrawRectangle(0, 400, SCREEN_WIDTH, 24, (Color){ 96, 150, 72, 255 });

    for (int y = 460; y < SCREEN_HEIGHT; y += 50)
        DrawRectangle(0, y, SCREEN_WIDTH, 12, (Color){ 88, 60, 36, 255 });
}

static void DrawSampleCard(bool hovered)
{
    Rectangle card = CARD;
    if (hovered) card.y -= 24;

    const int centerX = (int)(card.x + card.width/2);
    const int top = (int)card.y;
    const Color ink = { 62, 48, 34, 255 };
    const Color leaf = { 74, 140, 62, 255 };

    DrawRectangleRounded(card, 0.1f, 8, (Color){ 250, 241, 214, 255 });
    DrawRectangleRoundedLinesEx(card, 0.1f, 8, 4, hovered ? GOLD : ink);

    // Seedling
    DrawEllipse(centerX, top + 190, 60, 14, (Color){ 110, 78, 48, 255 });
    DrawRectangle(centerX - 3, top + 120, 6, 70, leaf);
    DrawEllipse(centerX - 22, top + 122, 22, 11, leaf);
    DrawEllipse(centerX + 22, top + 108, 22, 11, leaf);

    DrawTextCentered("Sample card", centerX, top + 24, 24, ink);
}

static void UpdateDrawFrame(void)
{
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), CARD);

    BeginDrawing();
    DrawField();
    DrawTextCentered("Farming Cards", SCREEN_WIDTH/2, 90, 64, (Color){ 48, 66, 38, 255 });
    DrawSampleCard(hovered);
    EndDrawing();
}

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Farming Cards");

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
