#ifndef S4_ASSETS_H
#define S4_ASSETS_H
#include <gb/gb.h>

#define S4_SPR_TILES_COUNT 54U
#define S4_HZ10_COUNT      104U
#define S4_TILE_ARROW      0x00U  /* 1 8x16 sprite(s) */
#define S4_TILE_FOLDER     0x02U  /* 2 8x16 sprite(s) */
#define S4_TILE_CLOCK      0x06U  /* 2 8x16 sprite(s) */
#define S4_TILE_GEAR6      0x0AU  /* 2 8x16 sprite(s) */
#define S4_TILE_BADGE_A    0x0EU  /* 2 8x16 sprite(s) */
#define S4_TILE_BADGE_B    0x12U  /* 2 8x16 sprite(s) */
#define S4_TILE_SD_CARD    0x16U  /* 2 8x16 sprite(s) */
#define S4_TILE_MINI_DIR   0x1AU  /* 2 8x16 sprite(s) */
#define S4_TILE_MINI_CLK   0x1EU  /* 2 8x16 sprite(s) */
#define S4_TILE_MINI_GEAR  0x22U  /* 2 8x16 sprite(s) */
#define S4_TILE_MINI_CART  0x26U  /* 2 8x16 sprite(s) */
#define S4_TILE_HINT_TAB   0x2AU  /* 3 8x16 sprite(s) */
#define S4_TILE_HINT_MENU  0x30U  /* 3 8x16 sprite(s) */

typedef struct {
    UINT8 c1;
    UINT8 c2;
    UINT8 rows[20];
} s4_hz10_t;

extern const UINT8 S4_BGP_DATA[64];
extern const UINT8 S4_OBP_DATA[64];
extern const UINT8 S4_SPR_DATA[864];
extern const UINT8 S4_ASC10[950];
extern const s4_hz10_t S4_HZ10[104];
extern const UINT8 S4_BG_FOLDER[60];
extern const UINT8 S4_BG_CART[66];
extern const UINT8 S4_BG_STAR[60];
extern const UINT8 S4_ROW_SLICE_EMPTY[48];
extern const UINT8 S4_ROW_SLICE_FOLDER[48];
extern const UINT8 S4_ROW_SLICE_CART[48];
extern const UINT8 S4_ROW_SLICE_STAR[48];
extern const UINT8 S4_BG_PILL_SEL[72];
extern const UINT8 S4_BG_PILL_ST[72];
extern const UINT8 S4_TAB_SLICES[1392];
extern const UINT8 S4_TAB_COL15[348];
extern const UINT8 S4_DMG_TAB_FOLDER[72];
extern const UINT8 S4_DMG_TAB_CLOCK[72];
extern const UINT8 S4_DMG_TAB_GEAR[72];
extern const UINT8 S4_DMG_BADGE_A[54];
extern const UINT8 S4_DMG_BADGE_B[54];
extern const UINT8 S4_DMG_SD_CARD[48];
extern const UINT8 S4_DMG_MINI_DIR[48];
extern const UINT8 S4_DMG_MINI_CLK[54];
extern const UINT8 S4_DMG_MINI_GEAR[54];
extern const UINT8 S4_DMG_MINI_CART[54];

#endif
