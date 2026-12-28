#include "sprites.h"

#include "farm.h"

#include <string.h>

#define ICON 128            // Pixels per side of every picture without a size below

typedef struct {
    const char *file;       // In SPRITE_FOLDER, without .png
    int width, height;      // As big as it is drawn, so it stays sharp. 0 for an icon.
} SpriteFile;

static const SpriteFile FILES[SPRITE_COUNT] = {
    [SPRITE_WHEAT_STAGES] = { "crops/wheat-1", 0, 0 }, { "crops/wheat-2", 0, 0 }, { "crops/wheat-3", 0, 0 },
    { "crops/wheat-4", 0, 0 }, { "crops/wheat-5", 0, 0 },
    [SPRITE_CORN_STAGES] = { "crops/corn-1", 0, 0 }, { "crops/corn-2", 0, 0 }, { "crops/corn-3", 0, 0 },
    { "crops/corn-4", 0, 0 }, { "crops/corn-5", 0, 0 },
    [SPRITE_CARROT_STAGES] = { "crops/carrot-1", 0, 0 }, { "crops/carrot-2", 0, 0 }, { "crops/carrot-3", 0, 0 },
    { "crops/carrot-4", 0, 0 }, { "crops/carrot-5", 0, 0 },
    [SPRITE_APPLE_STAGES] = { "crops/apple-1", 0, 0 }, { "crops/apple-2", 0, 0 }, { "crops/apple-3", 0, 0 },
    { "crops/apple-4", 0, 0 }, { "crops/apple-5", 0, 0 },
    [SPRITE_CHERRY_STAGES] = { "crops/cherry-1", 0, 0 }, { "crops/cherry-2", 0, 0 }, { "crops/cherry-3", 0, 0 },
    { "crops/cherry-4", 0, 0 }, { "crops/cherry-5", 0, 0 },
    [SPRITE_OAK_STAGES] = { "crops/oak-1", 0, 0 }, { "crops/oak-2", 0, 0 }, { "crops/oak-3", 0, 0 },
    { "crops/oak-4", 0, 0 }, { "crops/oak-5", 0, 0 },
    [SPRITE_FLAX_STAGES] = { "crops/flax-1", 0, 0 }, { "crops/flax-2", 0, 0 }, { "crops/flax-3", 0, 0 },
    { "crops/flax-4", 0, 0 }, { "crops/flax-5", 0, 0 },
    [SPRITE_WEEDS] = { "crops/weeds", 0, 0 },
    [SPRITE_WHEAT] = { "items/wheat", 0, 0 },
    [SPRITE_CORN] = { "items/corn", 0, 0 },
    [SPRITE_CARROT] = { "items/carrot", 0, 0 },
    [SPRITE_APPLE] = { "items/apple", 0, 0 },
    [SPRITE_CHERRY] = { "items/cherry", 0, 0 },
    [SPRITE_WOOD] = { "items/wood", 0, 0 },
    [SPRITE_FIBER] = { "items/fiber", 0, 0 },
    [SPRITE_DANDELION] = { "items/dandelion", 0, 0 },
    [SPRITE_FLOUR] = { "items/flour", 0, 0 },
    [SPRITE_BREAD] = { "items/bread", 0, 0 },
    [SPRITE_CLOTH] = { "items/cloth", 0, 0 },
    [SPRITE_BOARD] = { "items/board", 0, 0 },
    [SPRITE_STONE] = { "items/stone", 0, 0 },
    [SPRITE_BRICK] = { "items/brick", 0, 0 },
    [SPRITE_COAL] = { "items/coal", 0, 0 },
    [SPRITE_JEWEL] = { "items/jewel", 0, 0 },
    [SPRITE_IRON] = { "items/iron", 0, 0 },
    [SPRITE_WHEAT_SEED] = { "items/wheat-seed", 0, 0 },
    [SPRITE_CORN_SEED] = { "items/corn-seed", 0, 0 },
    [SPRITE_CARROT_SEED] = { "items/carrot-seed", 0, 0 },
    [SPRITE_APPLE_SEED] = { "items/apple-seed", 0, 0 },
    [SPRITE_CHERRY_SEED] = { "items/cherry-seed", 0, 0 },
    [SPRITE_ACORN] = { "items/acorn", 0, 0 },
    [SPRITE_FLAX_SEED] = { "items/flax-seed", 0, 0 },
    [SPRITE_SOIL] = { "items/soil", 0, 0 },
    [SPRITE_WATER] = { "items/water", 0, 0 },
    [SPRITE_SUN] = { "items/sun", 0, 0 },
    [SPRITE_FERTILIZER] = { "items/fertilizer", 0, 0 },
    [SPRITE_COIN] = { "items/coin", 0, 0 },
    [SPRITE_HOE] = { "tools/hoe", 0, 0 },
    [SPRITE_AXE] = { "tools/axe", 0, 0 },
    [SPRITE_HAMMER] = { "tools/hammer", 0, 0 },
    [SPRITE_PICKAXE] = { "tools/pickaxe", 0, 0 },
    [SPRITE_IRON_HOE] = { "tools/iron-hoe", 0, 0 },
    [SPRITE_IRON_AXE] = { "tools/iron-axe", 0, 0 },
    [SPRITE_BUCKET] = { "tools/bucket", 0, 0 },
    [SPRITE_STRAW_HAT] = { "items/straw-hat", 0, 0 },
    [SPRITE_CHEF_HAT] = { "items/chef-hat", 0, 0 },
    [SPRITE_CARPENTER_HAT] = { "items/carpenter-hat", 0, 0 },
    [SPRITE_MINER_HAT] = { "items/miner-hat", 0, 0 },
    [SPRITE_MASON_HAT] = { "items/mason-hat", 0, 0 },
    [SPRITE_SMITH_HAT] = { "items/smith-hat", 0, 0 },
    [SPRITE_HUMAN] = { "people/human", 0, 0 },
    [SPRITE_FARMER] = { "people/farmer", 0, 0 },
    [SPRITE_COOK] = { "people/cook", 0, 0 },
    [SPRITE_CARPENTER] = { "people/carpenter", 0, 0 },
    [SPRITE_MINER] = { "people/miner", 0, 0 },
    [SPRITE_MASON] = { "people/mason", 0, 0 },
    [SPRITE_BLACKSMITH] = { "people/blacksmith", 0, 0 },
    [SPRITE_MULE] = { "animals/mule", 0, 0 },
    [SPRITE_RABBIT] = { "animals/rabbit", 0, 0 },
    [SPRITE_COW] = { "animals/cow", 0, 0 },
    [SPRITE_HORSE] = { "animals/horse", 0, 0 },
    [SPRITE_MARKET] = { "buildings/market", 0, 0 },
    [SPRITE_WAREHOUSE] = { "buildings/warehouse", 0, 0 },
    [SPRITE_WAREHOUSE_BUILDING] = { "buildings/warehouse-building", 0, 0 },
    [SPRITE_SEED_VAULT] = { "buildings/seed-vault", 0, 0 },
    [SPRITE_SEED_VAULT_BUILDING] = { "buildings/seed-vault-building", 0, 0 },
    [SPRITE_WELL] = { "buildings/well", 0, 0 },
    [SPRITE_HOUSE] = { "buildings/house", 0, 0 },
    [SPRITE_MILL] = { "buildings/mill", 0, 0 },
    [SPRITE_BAKERY] = { "buildings/bakery", 0, 0 },
    [SPRITE_SAWMILL] = { "buildings/sawmill", 0, 0 },
    [SPRITE_QUARRY] = { "buildings/quarry", 0, 0 },
    [SPRITE_BRICKYARD] = { "buildings/brickyard", 0, 0 },
    [SPRITE_SMITHY] = { "buildings/smithy", 0, 0 },
    [SPRITE_STABLE] = { "buildings/stable", 0, 0 },
    [SPRITE_CARD_BASIC] = { "cards/basic", 240, 312 },
    [SPRITE_CARD_SEED] = { "cards/seed", 240, 312 },
    [SPRITE_CARD_CROP] = { "cards/crop", 240, 312 },
    [SPRITE_SMALL_CARD_BASIC] = { "cards/small-basic", BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT },
    [SPRITE_SMALL_CARD_SEED] = { "cards/small-seed", BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT },
    [SPRITE_SMALL_CARD_CROP] = { "cards/small-crop", BOARD_CARD_WIDTH, BOARD_CARD_HEIGHT },
    [SPRITE_SKY] = { "plot/sky", 62, 72 },
    [SPRITE_SKY_SUNNY] = { "plot/sky-sunny", 62, 72 },
    [SPRITE_GROUND_DRY] = { "plot/ground-dry", 62, 22 },
    [SPRITE_GROUND_WET] = { "plot/ground-wet", 62, 22 },
    [SPRITE_GRASS] = { "board/grass", BOARD_WIDTH, BOARD_HEIGHT },
};

static Texture2D textures[SPRITE_COUNT];

// Gives transparent pixels the color of their neighbors. Otherwise shrinking a picture
// mixes in their hidden color, which is often black or white, and leaves a rim.
static void BleedColors(Image *image)
{
    ImageFormat(image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *pixels = image->data;
    const int width = image->width;
    const int count = width*image->height;
    bool *known = MemAlloc(count*sizeof *known);
    bool *next = MemAlloc(count*sizeof *next);
    for (int i = 0; i < count; i++) known[i] = pixels[i].a > 0;

    for (int pass = 0; pass < 16; pass++) {
        memcpy(next, known, count*sizeof *known);
        for (int i = 0; i < count; i++) {
            if (known[i]) continue;
            const int neighbors[4] = { (i%width > 0) ? i - 1 : -1, (i%width < width - 1) ? i + 1 : -1, i - width, i + width };
            int red = 0, green = 0, blue = 0, found = 0;
            for (int j = 0; j < 4; j++) {
                const int from = neighbors[j];
                if (from < 0 || from >= count || !known[from]) continue;
                red += pixels[from].r;
                green += pixels[from].g;
                blue += pixels[from].b;
                found++;
            }
            if (found == 0) continue;
            pixels[i] = (Color){ (unsigned char)(red/found), (unsigned char)(green/found), (unsigned char)(blue/found), 0 };
            next[i] = true;
        }
        bool *swap = known;
        known = next;
        next = swap;
    }
    MemFree(known);
    MemFree(next);
}

void SpritesLoad(void)
{
    for (int i = 0; i < SPRITE_COUNT; i++) {
        const SpriteFile *file = &FILES[i];
        const int width = file->width ? file->width : ICON;
        const int height = file->height ? file->height : ICON;
        Image image = LoadImage(TextFormat("%s/%s.png", SPRITE_FOLDER, file->file));
        // A missing or broken file shows as a pink block, so it is easy to spot.
        if (!IsImageValid(image)) image = GenImageColor(width, height, MAGENTA);
        BleedColors(&image);
        // Pixel art that is a whole number of times too big stays sharp without blending.
        if (image.width%width == 0 && image.height%height == 0) ImageResizeNN(&image, width, height);
        else ImageResize(&image, width, height);
        textures[i] = LoadTextureFromImage(image);
        UnloadImage(image);

        // Icons are drawn in many sizes. The browser can only make mipmaps for them, as their sides are a power of 2.
        if (file->width == 0) {
            GenTextureMipmaps(&textures[i]);
            SetTextureFilter(textures[i], TEXTURE_FILTER_TRILINEAR);
        } else SetTextureFilter(textures[i], TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(textures[i], TEXTURE_WRAP_CLAMP);
    }
}

void SpritesUnload(void)
{
    for (int i = 0; i < SPRITE_COUNT; i++) UnloadTexture(textures[i]);
}

void DrawSprite(Sprite sprite, Rectangle area)
{
    const Texture2D texture = textures[sprite];
    DrawTexturePro(texture, (Rectangle){ 0, 0, (float)texture.width, (float)texture.height }, area, (Vector2){ 0, 0 }, 0, WHITE);
}
