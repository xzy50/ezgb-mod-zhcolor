/* ============================================================================
   ui_zh.h  -  Fusion Pixel (12px & 10px) + Finalized Scheme 4 v5 CGB UI Engine
   ========================================================================== */
#ifndef UI_ZH_H
#define UI_ZH_H

#include <gb/gb.h>

#define ZH_TOP        4U
#define ZH_PITCH      15U
#define ZH_ROWS       8U
#define ZH_COLS       20U
#define ZH_X_END      160U
#define ZH_MARK_W     6U
#define ZH_TEXT_X     24U
#define ZH_MAP_COLS   20U

#define ZH_ASC_W      6U          /* Fusion Pixel 12px ASCII advance (6x12) */
#define ZH_HZ_W       12U         /* Fusion Pixel 12px CJK advance   (12x12) */

#define ZH_RECENT_ROWS 8U

/* Bar / context modes for s4_draw_shell & s4_update_bottom_bar */
#define S4_BAR_SD     0U
#define S4_BAR_RECENT 1U
#define S4_BAR_SET    2U
#define S4_BAR_PICK   3U
#define S4_BAR_DOC    4U
#define S4_BAR_MENU   5U
#define S4_BAR_SAVE   6U
#define S4_BAR_CLOCK  7U

/* Bank 0 helper: switch to font bank (10..21) and copy 24 bytes to RAM */
void zh_fetch(UINT8 page, UINT16 off, UINT8 *dst);

/* Core CGB / APA initialization, palette control & VBlank-safe launch handoff */
void s4_init_hw(void) __banked;
void s4_apply_palettes(void) __banked;
void s4_prepare_launch(void) __banked;
void s4_attr_rect(UINT8 tx0, UINT8 ty0, UINT8 tx1, UINT8 ty1, UINT8 pal_id) __banked;
void s4_shell_invalidate(void) __banked;

/* Arbitrary 2-bit color (0..3) pixel/rectangle primitives */
void s4_fill_rect(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 col) __banked;
void s4_hline(UINT8 x0, UINT8 x1, UINT8 y, UINT8 col) __banked;
void s4_vline(UINT8 x, UINT8 y0, UINT8 y1, UINT8 col) __banked;
void s4_put_px(UINT8 x, UINT8 y, UINT8 col) __banked;
void s4_rounded_box(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 border_col, UINT8 fill_col, UINT8 shadow_col) __banked;
void s4_rmw_tile_xy(UINT8 tile_col, UINT8 y, UINT8 keep_mask, UINT8 p0, UINT8 p1) __banked;

/* Finalized Scheme 4 v5 Shell, Dynamic Folder/Mode Bar, Capsule Header & Unified A/B Pills */
UINT8 s4_row_y(UINT8 row) __banked;
void s4_draw_shell(UINT8 active_tab, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked;
void s4_prepare_list_shell(UINT8 active_tab, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked;
void s4_clear_left_panel(void) __banked;
void s4_clear_left_row(UINT8 row) __banked;
void s4_update_bottom_bar(UINT8 bar_mode, UINT16 idx, UINT16 total) __banked;
void s4_update_bottom_count(UINT16 idx, UINT16 total) __banked;
void s4_draw_ab_pills_at(UINT8 ax, UINT8 bx, UINT8 y) __banked;
void s4_hide_ab_footer(void) __banked;
void s4_set_cursor(UINT8 row) __banked;
void s4_defer_cursor(UINT8 row) __banked;
void s4_set_cursor_xy(UINT8 x, UINT8 y) __banked;
void s4_hide_cursor(void) __banked;
void s4_show_loading_toast(void) __banked;

/* Bank 1 zero-flicker bottom-bar 10px WRAM compositors (lbl MUST be in WRAM!) */
UINT8 s4_stage_bar_cnt_b(UINT16 idx, UINT16 total, UINT8 prev_cnt_x, UINT8 *buf70, UINT8 *out_col0, UINT8 *out_keep0) __banked;
UINT8 s4_stage_bar_full_b(const UINT8 *lbl, UINT8 lbl_x, UINT16 idx, UINT16 total, UINT8 *buf140) __banked;

/* Off-screen WRAM 8-Row Instant File/Recent Compositor & Pixel-Smooth Marquee */
void s4_page_begin(void) __banked;
void s4_page_set_row(UINT8 row, UINT8 kind, const UINT8 *s) __banked;
void s4_page_commit(void) __banked;
void s4_scroll_row12(UINT8 row, const UINT8 *s, UINT16 px_off) __banked;

/* Off-screen WRAM 15-Tile Wide Multi-Row Instant Compositor (Settings, Menus, Subpages) */
void s4_wide_begin(UINT8 count) __banked;
void s4_wide_colors(UINT8 slot, UINT8 lcol, UINT8 rcol) __banked;
UINT8 s4_wide_text12(UINT8 slot, UINT8 x, const UINT8 *s, UINT8 x_limit) __banked;
UINT8 s4_wide_text10(UINT8 slot, UINT8 x, const UINT8 *s, UINT8 x_limit) __banked;
void s4_wide_blast_single(UINT8 slot, UINT8 y) __banked;
void s4_wide_commit_8rows(UINT8 active_tab, UINT8 bar_mode, UINT8 cursor_row, UINT16 idx, UINT16 total) __banked;
void s4_sub_commit(UINT8 mode_rows, UINT8 cur_x, UINT8 cur_y, UINT8 ax, UINT8 bx, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked;

/* Fusion Pixel 10px & 12px Multi-Color Text Renderers (str must be in WRAM or Bank 2!) */
UINT8 s4_text10(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit) __banked;
UINT8 s4_text12_col(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit) __banked;
UINT16 s4_text12_width(const UINT8 *s) __banked;

/* Minimal legacy compatibility entry points */
void zh_box_forget(void) __banked;
void zh_text_row(UINT8 y, UINT8 x, const UINT8 *str, UINT8 len) __banked;

/* File & Recent List Renderers (list_zh.c, Bank 5) */
UINT8 list_zh_show_interruptible(UINT16 show_offset, UINT16 file_select, UINT8 allow_abort) __banked;
void list_zh_show(UINT16 show_offset, UINT16 file_select) __banked;
void list_zh_refresh(UINT16 show_offset, UINT16 file_select, UINT8 updown) __banked;
void list_zh_loop(UINT32 shift, UINT16 show_offset, UINT16 file_select) __banked;

void list_zh_recent(UINT8 count, UINT8 sel) __banked;
void list_zh_recent_window(UINT8 count, UINT8 top, UINT8 sel) __banked;
void list_zh_recent_refresh(UINT8 top, UINT8 old_sel, UINT8 new_sel, UINT8 total) __banked;
void list_zh_recent_loop(UINT16 shift, UINT8 top, UINT8 sel, UINT8 count) __banked;

#endif /* UI_ZH_H */
