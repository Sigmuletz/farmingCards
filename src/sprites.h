// The pictures in SPRITE_SET, see CMakeLists.txt. Replace a file and build again to change how the game looks.
#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"

// Each crop has its pictures in the same order as Crop in farm.h.
typedef enum {
    SPRITE_WHEAT_STAGES,                                // The first of CROP_STAGES
    SPRITE_CORN_STAGES = SPRITE_WHEAT_STAGES + 5,
    SPRITE_CARROT_STAGES = SPRITE_CORN_STAGES + 5,
    SPRITE_APPLE_STAGES = SPRITE_CARROT_STAGES + 5,
    SPRITE_CHERRY_STAGES = SPRITE_APPLE_STAGES + 5,
    SPRITE_OAK_STAGES = SPRITE_CHERRY_STAGES + 5,
    SPRITE_FLAX_STAGES = SPRITE_OAK_STAGES + 5,
    SPRITE_WEEDS = SPRITE_FLAX_STAGES + 5,
    SPRITE_WHEAT,
    SPRITE_CORN,
    SPRITE_CARROT,
    SPRITE_APPLE,
    SPRITE_CHERRY,
    SPRITE_WOOD,
    SPRITE_FIBER,
    SPRITE_DANDELION,
    SPRITE_FLOUR,
    SPRITE_BREAD,
    SPRITE_CLOTH,
    SPRITE_BOARD,
    SPRITE_STONE,
    SPRITE_BRICK,
    SPRITE_COAL,
    SPRITE_JEWEL,
    SPRITE_IRON,
    SPRITE_WHEAT_SEED,
    SPRITE_CORN_SEED,
    SPRITE_CARROT_SEED,
    SPRITE_APPLE_SEED,
    SPRITE_CHERRY_SEED,
    SPRITE_ACORN,
    SPRITE_FLAX_SEED,
    SPRITE_SOIL,
    SPRITE_WATER,
    SPRITE_SUN,
    SPRITE_FERTILIZER,
    SPRITE_COIN,
    SPRITE_HOE,                                         // In the same order as Tool in farm.h
    SPRITE_AXE,
    SPRITE_HAMMER,
    SPRITE_PICKAXE,
    SPRITE_IRON_HOE,
    SPRITE_IRON_AXE,
    SPRITE_BUCKET,
    SPRITE_STRAW_HAT,
    SPRITE_CHEF_HAT,
    SPRITE_CARPENTER_HAT,
    SPRITE_MINER_HAT,
    SPRITE_MASON_HAT,
    SPRITE_SMITH_HAT,
    SPRITE_HUMAN,
    SPRITE_FARMER,
    SPRITE_COOK,
    SPRITE_CARPENTER,
    SPRITE_MINER,
    SPRITE_MASON,
    SPRITE_BLACKSMITH,
    SPRITE_MULE,
    SPRITE_RABBIT,
    SPRITE_COW,
    SPRITE_HORSE,
    SPRITE_MARKET,
    SPRITE_WAREHOUSE,
    SPRITE_WAREHOUSE_BUILDING,                          // Half built
    SPRITE_SEED_VAULT,
    SPRITE_SEED_VAULT_BUILDING,
    SPRITE_WELL,
    SPRITE_HOUSE,
    SPRITE_MILL,
    SPRITE_BAKERY,
    SPRITE_SAWMILL,
    SPRITE_QUARRY,
    SPRITE_BRICKYARD,
    SPRITE_SMITHY,
    SPRITE_STABLE,
    SPRITE_CARD_BASIC,                                  // Empty cards, for the hand
    SPRITE_CARD_SEED,
    SPRITE_CARD_CROP,
    SPRITE_SMALL_CARD_BASIC,                            // The same files, for the board
    SPRITE_SMALL_CARD_SEED,
    SPRITE_SMALL_CARD_CROP,
    SPRITE_SKY,                                         // Behind the plant on a plot
    SPRITE_SKY_SUNNY,
    SPRITE_GROUND_DRY,
    SPRITE_GROUND_WET,
    SPRITE_GRASS,                                       // The whole board
    SPRITE_COUNT
} Sprite;

#define CROP_STAGES 5       // The last one is ripe

void SpritesLoad(void);     // After InitWindow
void SpritesUnload(void);
void DrawSprite(Sprite sprite, Rectangle area);         // Stretched over the area

#endif
