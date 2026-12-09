/* ============================================================================
   ui_zh.c  -  Fusion Pixel (12px & 10px) + Finalized Scheme 4 v5 CGB UI Engine
   - Variant 2 (改款二) 27px right tabs (+1px wider, +1px 3px gap, fixed x=126 seam)
   - Square 12x12 icons (Folder, True-Circle Clock, 8-Tooth Equal-Spacing Gear B)
   - Horizontal SD card (12x8 at y=131..138) + 9x9 linked bottom-bar icons
   - 5-row System Version Info support & Real-GBC Mode-0/1 hardware-safe VRAM writes
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>
#include <string.h>

#include "main.h"
#include "ui_zh.h"
#include "ui_text.h"
#include "ezcfg.h"
#include "s4_assets.h"
#include "zh_str.h"

#pragma bank 2

extern const UINT8 ASC_DATA[1536];
extern const UINT16 zh_ytab2[144];
extern TCHAR currentpath[MAX_path_len];
extern char *my_strrchr(const char *s, char c) __banked;
extern UINT8 zh_punct_in(UINT8 c1, UINT8 c2);
extern UINT16 zh_glyph_in(UINT8 c1, UINT8 c2, UINT8 *page);
extern UINT8 s4_fetch_hz10_b(UINT8 c1, UINT8 c2, UINT8 *dst20) __banked;

UINT8 zh_gbuf[24];
UINT8 zh_last_bg;
UINT8 zh_last_fg;

/* Parameters shared with ui_zh_fast.s (same bank 2) */
UINT8  zh_fa_x, zh_fa_y;
UINT8  zh_fa_sh, zh_fa_row, zh_fa_hz, zh_fa_lc;
UINT16 zh_fa_off;
UINT8  zh_ff_y0, zh_ff_y1, zh_ff_p0, zh_ff_p1;

UINT16 s4_dst;
UINT16 s4_src;
UINT16 s4_icon_src;
UINT16 s4_sp_save;
UINT8  s4_keep, s4_p0, s4_p1, s4_cnt;

extern void zh_fast_ascii(void);
extern void zh_fast_hz(void);
extern void zh_fast_fill(void);
extern void s4_vram_rmw(void);
extern void s4_vram_set2(void);
extern void s4_set_attr_span(void);
extern void s4_copy_vram_bank1(void);
extern void s4_commit_icon_attrs(void);
extern void s4_blast_icon12(void);
extern void s4_blast_text12_cgb(void);
extern void s4_sub_hline15(void);
extern void s4_blast_row12(void);
extern void s4_blast_wide15(void);
extern void s4_blast_tab26(void);
extern void s4_clear_col0_rows(void);
extern void s4_clear_8row_gaps(void);
extern void s4_clear_span_lines(void);
extern void s4_fast_clear_panel(void);
extern void s4_blast_pill9(void);
extern void s4_stage_glyph6(void);
extern void s4_stage_glyph12(void);

UINT8 s4_page_buf[1440];
UINT8 s4_wide_lcol[8];
UINT8 s4_wide_rcol[8];
static UINT8 s4_page_kinds[8];
static UINT8 s4_icon_pals[8];

/* Deterministic Left-Panel Layout State Machine */
#define S4_PM_DIRTY  0U
#define S4_PM_BLANK  1U
#define S4_PM_LIST8  2U
#define S4_PM_WIDE8  3U
#define S4_PM_SUB    4U

static const UINT8 S4_ROW_YS[8] = { 4U, 19U, 34U, 50U, 65U, 80U, 96U, 112U };
static UINT8  s4_ready = 0U;
static UINT8  s4_shell_tab = 0xFFU;
static UINT8  s4_panel_mode = S4_PM_DIRTY;
static UINT8  s4_sub_kind = 0xFFU;
static UINT8  s4_bar_frame_drawn = 0U;
static UINT8  s4_cur_bar_mode = 0xFFU;
static UINT8  s4_cur_bar_sub = 0xFFU;
static char   s4_cur_bar_txt[36];
static UINT16 s4_cur_idx = 0xFFFFU;
static UINT16 s4_cur_tot = 0xFFFFU;
static UINT8  s4_cur_cnt_x = 98U;

static UINT8  s4_defer_tab = 0xFFU;
static UINT8  s4_defer_cur = 0xFEU;
static UINT8  s4_defer_bar = 0xFFU;
static UINT16 s4_defer_idx = 0U;
static UINT16 s4_defer_tot = 0U;

static void s4_switch_sidebar_tab(UINT8 new_tab);
static void s4_place_bar_oam(UINT8 bar_mode, UINT8 is_sub);
static void s4_ab_pills_in(UINT8 ax, UINT8 bx, UINT8 y);

/* ============================================================================
   1. Hardware Initialization, CGB Attributes & Sprites
   ========================================================================== */

static void s4_reset_bar_cache(void)
{
	s4_cur_bar_mode = 0xFFU;
	s4_cur_bar_sub  = 0xFFU;
	s4_cur_bar_txt[0] = 0;
	s4_cur_idx = 0xFFFFU;
	s4_cur_tot = 0xFFFFU;
	s4_cur_cnt_x = 98U;
}

void s4_shell_invalidate(void) __banked
{
	s4_shell_tab = 0xFFU;
	s4_panel_mode = S4_PM_DIRTY;
	s4_sub_kind = 0xFFU;
	s4_bar_frame_drawn = 0U;
	s4_reset_bar_cache();
}

static void s4_ensure_gfx(void)
{
	UINT8 i;

	if (s4_ready) return;

	plot_point(0U, 0U);
	s4_apply_palettes();

	for (i = 0U; i < 40U; i++)
	{
		shadow_OAM[i].y = 0U;
		shadow_OAM[i].x = 0U;
		shadow_OAM[i].tile = 0U;
		shadow_OAM[i].prop = 0U;
	}

	if (cgb_mode)
	{
		s4_src = (UINT16)S4_SPR_DATA;
		s4_dst = 0x8000U;
		s4_cnt = S4_SPR_TILES_COUNT;
		s4_copy_vram_bank1();
	}
	else
	{
		set_sprite_data(0U, 2U, S4_SPR_DATA);
	}

	SPRITES_8x16;
	SHOW_SPRITES;
	s4_ready = 1U;
}

static void s4_attr_rect_in(UINT8 tx0, UINT8 ty0, UINT8 tx1, UINT8 ty1, UINT8 pal_id)
{
	UINT8 ty, cnt;

	if (!cgb_mode) return;
	if (tx0 > tx1 || ty0 > ty1) return;
	if (tx1 > 19U) tx1 = 19U;
	if (ty1 > 17U) ty1 = 17U;

	cnt = (UINT8)(tx1 - tx0 + 1U);
	s4_p0 = (UINT8)(pal_id & 0x07U);
	for (ty = ty0; ty <= ty1; ty++)
	{
		s4_cnt = cnt;
		s4_dst = (UINT16)(0x9800U + ((UINT16)ty << 5) + tx0);
		s4_set_attr_span();
	}
}

void s4_attr_rect(UINT8 tx0, UINT8 ty0, UINT8 tx1, UINT8 ty1, UINT8 pal_id) __banked
{
	s4_ensure_gfx();
	if (ty0 < 16U && tx0 < 16U) s4_panel_mode = S4_PM_DIRTY;
	s4_attr_rect_in(tx0, ty0, tx1, ty1, pal_id);
}

/* ============================================================================
   2. Fast Arbitrary-Color (0..3) Pixel, Rectangle & Icon Primitives
   ========================================================================== */

void s4_rmw_tile_xy(UINT8 tile_col, UINT8 y, UINT8 keep_mask, UINT8 p0, UINT8 p1) __banked
{
	s4_dst  = (UINT16)(zh_ytab2[y] + ((UINT16)tile_col << 4));
	s4_keep = keep_mask;
	s4_p0   = p0;
	s4_p1   = p1;
	s4_vram_rmw();
}

static void s4_rmw_byte(UINT16 dst, UINT8 mask, UINT8 col)
{
	if (mask == 0U) return;
	s4_dst = dst;
	s4_keep = (UINT8)(~mask);
	s4_p0 = (col & 1U) ? mask : 0U;
	s4_p1 = (col & 2U) ? mask : 0U;
	s4_vram_rmw();
}

static void s4_rect_in(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 col)
{
	UINT8 tx0, tx1, lmask, rmask, m, y;
	UINT8 full_p0, full_p1, mid_cnt;
	UINT16 row_base;

	if (x0 > x1 || y0 > y1) return;
	if (x1 > 159U) x1 = 159U;
	if (y1 > 143U) y1 = 143U;

	tx0 = (UINT8)(x0 >> 3);
	tx1 = (UINT8)(x1 >> 3);
	lmask = (UINT8)(0xFFU >> (x0 & 7U));
	rmask = (UINT8)(0xFFU << (7U - (x1 & 7U)));

	if (tx0 == tx1)
	{
		m = (UINT8)(lmask & rmask);
		for (y = y0; y <= y1; y++)
			s4_rmw_byte((UINT16)(zh_ytab2[y] + ((UINT16)tx0 << 4)), m, col);
		return;
	}

	full_p0 = (col & 1U) ? 0xFFU : 0x00U;
	full_p1 = (col & 2U) ? 0xFFU : 0x00U;
	mid_cnt = (UINT8)((tx1 - tx0) - 1U);

	for (y = y0; y <= y1; y++)
	{
		row_base = zh_ytab2[y];
		if (lmask == 0xFFU)
		{
			s4_dst = (UINT16)(row_base + ((UINT16)tx0 << 4));
			s4_p0 = full_p0;
			s4_p1 = full_p1;
			s4_cnt = (UINT8)(mid_cnt + 1U);
			s4_vram_set2();
		}
		else
		{
			s4_rmw_byte((UINT16)(row_base + ((UINT16)tx0 << 4)), lmask, col);
			if (mid_cnt != 0U)
			{
				s4_dst = (UINT16)(row_base + ((UINT16)(tx0 + 1U) << 4));
				s4_p0 = full_p0;
				s4_p1 = full_p1;
				s4_cnt = mid_cnt;
				s4_vram_set2();
			}
		}

		if (rmask == 0xFFU)
		{
			s4_dst = (UINT16)(row_base + ((UINT16)tx1 << 4));
			s4_p0 = full_p0;
			s4_p1 = full_p1;
			s4_cnt = 1U;
			s4_vram_set2();
		}
		else
		{
			s4_rmw_byte((UINT16)(row_base + ((UINT16)tx1 << 4)), rmask, col);
		}
	}
}

void s4_fill_rect(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 col) __banked
{
	s4_ensure_gfx();
	if (x0 < 126U && y0 < 128U) s4_panel_mode = S4_PM_DIRTY;
	s4_rect_in(x0, y0, x1, y1, col);
}

void s4_hline(UINT8 x0, UINT8 x1, UINT8 y, UINT8 col) __banked
{
	s4_ensure_gfx();
	if (x0 < 126U && y < 128U) s4_panel_mode = S4_PM_DIRTY;
	s4_rect_in(x0, y, x1, y, col);
}

void s4_vline(UINT8 x, UINT8 y0, UINT8 y1, UINT8 col) __banked
{
	s4_ensure_gfx();
	if (x < 126U && y0 < 128U) s4_panel_mode = S4_PM_DIRTY;
	s4_rect_in(x, y0, x, y1, col);
}

static void s4_px_in(UINT8 x, UINT8 y, UINT8 col)
{
	if (x >= 160U || y >= 144U) return;
	s4_rmw_byte((UINT16)(zh_ytab2[y] + ((UINT16)(x & 0xF8U) << 1)), (UINT8)(0x80U >> (x & 7U)), col);
}

void s4_put_px(UINT8 x, UINT8 y, UINT8 col) __banked
{
	s4_ensure_gfx();
	if (x < 126U && y < 128U) s4_panel_mode = S4_PM_DIRTY;
	s4_px_in(x, y, col);
}

void s4_rounded_box(UINT8 x0, UINT8 y0, UINT8 x1, UINT8 y1, UINT8 border_col, UINT8 fill_col, UINT8 shadow_col) __banked
{
	s4_ensure_gfx();
	if (x0 < 126U && y0 < 128U) s4_panel_mode = S4_PM_DIRTY;

	s4_rect_in((UINT8)(x0 + 1U), (UINT8)(y0 + 1U), (UINT8)(x1 - 1U), (UINT8)(y1 - 1U), fill_col);

	s4_rect_in((UINT8)(x0 + 2U), y0, (UINT8)(x1 - 2U), y0, border_col);
	s4_rect_in((UINT8)(x0 + 2U), y1, (UINT8)(x1 - 2U), y1, border_col);
	s4_rect_in(x0, (UINT8)(y0 + 2U), x0, (UINT8)(y1 - 2U), border_col);
	s4_rect_in(x1, (UINT8)(y0 + 2U), x1, (UINT8)(y1 - 2U), border_col);

	s4_px_in((UINT8)(x0 + 1U), (UINT8)(y0 + 1U), border_col);
	s4_px_in((UINT8)(x1 - 1U), (UINT8)(y0 + 1U), border_col);
	s4_px_in((UINT8)(x0 + 1U), (UINT8)(y1 - 1U), border_col);
	s4_px_in((UINT8)(x1 - 1U), (UINT8)(y1 - 1U), border_col);

	if (shadow_col != 0xFFU)
	{
		s4_rect_in((UINT8)(x0 + 2U), (UINT8)(y1 + 1U), (UINT8)(x1 - 1U), (UINT8)(y1 + 2U), shadow_col);
		s4_rect_in((UINT8)(x1 + 1U), (UINT8)(y0 + 3U), (UINT8)(x1 + 2U), (UINT8)(y1 - 1U), shadow_col);
		s4_px_in(x1, (UINT8)(y1 + 1U), shadow_col);
		s4_px_in((UINT8)(x1 + 1U), y1, shadow_col);
	}
}

static void s4_blit_icon2bpp(UINT8 x, UINT8 y, UINT8 rows, const UINT8 *data)
{
	UINT8 r, sh, p;
	UINT16 m, p0, p1, base;
	UINT32 wm, wp0, wp1;
	UINT8 bm0, bm1, bm2, b0_0, b0_1, b0_2, b1_0, b1_1, b1_2;

	sh = (UINT8)(x & 7U);
	for (r = 0U; r < rows; r++)
	{
		p = (UINT8)(r * 6U);
		m  = ((UINT16)data[p] << 8)     | data[p + 1U];
		p0 = ((UINT16)data[p + 2U] << 8)| data[p + 3U];
		p1 = ((UINT16)data[p + 4U] << 8)| data[p + 5U];
		if (m == 0U) continue;

		wm  = ((UINT32)m  << 8) >> sh;
		wp0 = ((UINT32)p0 << 8) >> sh;
		wp1 = ((UINT32)p1 << 8) >> sh;

		bm0 = (UINT8)(wm >> 16); bm1 = (UINT8)(wm >> 8); bm2 = (UINT8)wm;
		b0_0 = (UINT8)(wp0 >> 16); b0_1 = (UINT8)(wp0 >> 8); b0_2 = (UINT8)wp0;
		b1_0 = (UINT8)(wp1 >> 16); b1_1 = (UINT8)(wp1 >> 8); b1_2 = (UINT8)wp1;

		base = (UINT16)(zh_ytab2[(UINT8)(y + r)] + ((UINT16)(x & 0xF8U) << 1));
		if (bm0) { s4_dst = base; s4_keep = (UINT8)(~bm0); s4_p0 = b0_0; s4_p1 = b1_0; s4_vram_rmw(); }
		if (bm1) { s4_dst = (UINT16)(base + 16U); s4_keep = (UINT8)(~bm1); s4_p0 = b0_1; s4_p1 = b1_1; s4_vram_rmw(); }
		if (bm2) { s4_dst = (UINT16)(base + 32U); s4_keep = (UINT8)(~bm2); s4_p0 = b0_2; s4_p1 = b1_2; s4_vram_rmw(); }
	}
}

/* ============================================================================
   3. Fusion Pixel 10px & 12px Multi-Color Text Renderers + Offscreen Blasters
   ========================================================================== */

static void s4_blit_1bpp_glyph(UINT8 x, UINT8 y, UINT8 h, UINT8 bytes_per_row, const UINT8 *g, UINT8 col)
{
	UINT8 r, sh, m0, m1, m2;
	UINT16 base, row_bits;
	UINT32 w;

	sh = (UINT8)(x & 7U);
	for (r = 0U; r < h; r++)
	{
		if ((UINT8)(y + r) >= 144U) break;
		if (bytes_per_row == 1U)
			row_bits = (UINT16)g[r] << 8;
		else
			row_bits = ((UINT16)g[(UINT8)(r << 1)] << 8) | g[(UINT8)((r << 1) + 1U)];

		if (row_bits != 0U)
		{
			w = ((UINT32)row_bits << 8) >> sh;
			m0 = (UINT8)(w >> 16);
			m1 = (UINT8)(w >> 8);
			m2 = (UINT8)w;
			base = (UINT16)(zh_ytab2[(UINT8)(y + r)] + ((UINT16)(x & 0xF8U) << 1));
			if (m0) s4_rmw_byte(base, m0, col);
			if (m1 && ((UINT8)((x >> 3) + 1U) < 20U)) s4_rmw_byte((UINT16)(base + 16U), m1, col);
			if (m2 && ((UINT8)((x >> 3) + 2U) < 20U)) s4_rmw_byte((UINT16)(base + 32U), m2, col);
		}
	}
}

static UINT8 s4_text10_in(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit)
{
	UINT8 c1, c2, pa, page;
	UINT8 h10_buf[20];
	UINT16 off;

	while (*s)
	{
		c1 = *s++;
		if (c1 < 0x80U)
		{
			if ((UINT8)(x + 5U) > x_limit) break;
			if (c1 >= 0x20U && c1 <= 0x7EU)
				s4_blit_1bpp_glyph(x, y, 10U, 1U, &S4_ASC10[(UINT16)(c1 - 0x20U) * 10U], col);
			x = (UINT8)(x + 5U);
			continue;
		}
		if (*s == 0U) break;
		c2 = *s++;

		pa = zh_punct_in(c1, c2);
		if (pa != 0U)
		{
			if ((UINT8)(x + 5U) > x_limit) break;
			if (pa >= 0x20U && pa <= 0x7EU)
				s4_blit_1bpp_glyph(x, y, 10U, 1U, &S4_ASC10[(UINT16)(pa - 0x20U) * 10U], col);
			x = (UINT8)(x + 5U);
			continue;
		}

		if (s4_fetch_hz10_b(c1, c2, h10_buf))
		{
			if ((UINT8)(x + 10U) > x_limit) break;
			s4_blit_1bpp_glyph(x, y, 10U, 2U, h10_buf, col);
			x = (UINT8)(x + 10U);
		}
		else
		{
			if ((UINT8)(x + 12U) > x_limit) break;
			off = zh_glyph_in(c1, c2, &page);
			if (off != 0xFFFFU)
			{
				zh_fetch(page, off, zh_gbuf);
				s4_blit_1bpp_glyph(x, (y > 0U) ? (UINT8)(y - 1U) : y, 12U, 2U, zh_gbuf, col);
			}
			x = (UINT8)(x + 12U);
		}
	}
	return x;
}

UINT8 s4_text10(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit) __banked
{
	s4_ensure_gfx();
	if (x < 126U && y < 128U) s4_panel_mode = S4_PM_DIRTY;
	return s4_text10_in(x, y, s, col, x_limit);
}

static UINT8 s4_text12_in(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit)
{
	UINT8 c1, c2, pa, page;
	UINT16 off;

	while (*s)
	{
		c1 = *s++;
		if (c1 < 0x80U)
		{
			if ((UINT8)(x + ZH_ASC_W) > x_limit) break;
			if (col == 3U)
			{
				zh_fa_x = x;
				zh_fa_y = y;
				zh_fa_off = (UINT16)((UINT16)c1 * 12U);
				zh_fast_ascii();
			}
			else
			{
				s4_blit_1bpp_glyph(x, y, 12U, 1U, &ASC_DATA[(UINT16)c1 * 12U], col);
			}
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}

		if (*s == 0U) break;
		c2 = *s++;

		pa = zh_punct_in(c1, c2);
		if (pa != 0U)
		{
			if ((UINT8)(x + ZH_ASC_W) > x_limit) break;
			if (col == 3U)
			{
				zh_fa_x = x;
				zh_fa_y = y;
				zh_fa_off = (UINT16)((UINT16)pa * 12U);
				zh_fast_ascii();
			}
			else
			{
				s4_blit_1bpp_glyph(x, y, 12U, 1U, &ASC_DATA[(UINT16)pa * 12U], col);
			}
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}

		if ((UINT8)(x + ZH_HZ_W) > x_limit) break;
		off = zh_glyph_in(c1, c2, &page);
		if (off == 0xFFFFU) continue;

		zh_fetch(page, off, zh_gbuf);
		if (col == 3U)
		{
			zh_fa_x = x;
			zh_fa_y = y;
			zh_fast_hz();
		}
		else
		{
			s4_blit_1bpp_glyph(x, y, 12U, 2U, zh_gbuf, col);
		}
		x = (UINT8)(x + ZH_HZ_W);
	}
	return x;
}

UINT8 s4_text12_col(UINT8 x, UINT8 y, const UINT8 *s, UINT8 col, UINT8 x_limit) __banked
{
	s4_ensure_gfx();
	if (x < 126U && y < 128U) s4_panel_mode = S4_PM_DIRTY;
	return s4_text12_in(x, y, s, col, x_limit);
}

/* ---- A. Off-Screen WRAM 8-Row Instant File/Recent Compositor ---- */

void s4_page_begin(void) __banked
{
	UINT8 r;
	memset(s4_page_buf, 0, 1248U);
	for (r = 0U; r < 8U; r++) s4_page_kinds[r] = 0xFFU;
	s4_defer_tab = 0xFFU;
	s4_defer_bar = 0xFFU;
	s4_defer_cur = 0xFEU;
}

static void s4_buf_or_glyph(UINT8 *row_buf, UINT8 x_rel, UINT8 bytes_per_row, const UINT8 *g)
{
	UINT8 col = (UINT8)(x_rel >> 3);
	s4_cnt   = col;
	zh_fa_sh = (UINT8)(x_rel & 7U);
	s4_dst   = (UINT16)(row_buf + col);
	s4_src   = (UINT16)g;
	if (bytes_per_row == 1U)
		s4_stage_glyph6();
	else
		s4_stage_glyph12();
}

static void s4_stage_row13_text(UINT8 *row_buf, const UINT8 *s)
{
	UINT8 x = 24U;
	UINT8 c1, c2, pa, page;
	UINT16 off;

	if (!s) return;
	while (*s && x < 125U)
	{
		c1 = *s++;
		if (c1 < 0x80U)
		{
			s4_buf_or_glyph(row_buf, (UINT8)(x - 24U), 1U, &ASC_DATA[(UINT16)((c1 << 3) + (c1 << 2))]);
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}
		if (*s == 0U) break;
		c2 = *s++;

		pa = zh_punct_in(c1, c2);
		if (pa != 0U)
		{
			s4_buf_or_glyph(row_buf, (UINT8)(x - 24U), 1U, &ASC_DATA[(UINT16)((pa << 3) + (pa << 2))]);
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}

		off = zh_glyph_in(c1, c2, &page);
		if (off == 0xFFFFU) continue;
		zh_fetch(page, off, zh_gbuf);
		s4_buf_or_glyph(row_buf, (UINT8)(x - 24U), 2U, zh_gbuf);
		x = (UINT8)(x + ZH_HZ_W);
	}
	for (pa = 0U; pa < 12U; pa++)
		row_buf[(UINT8)(pa * 13U + 12U)] &= 0xF8U;
}

void s4_page_set_row(UINT8 row, UINT8 kind, const UINT8 *s) __banked
{
	if (row >= 8U) return;
	s4_page_kinds[row] = kind;
	s4_stage_row13_text(&s4_page_buf[(UINT16)row * 156U], s);
}

/* Silky 1px pixel-accurate horizontal scroll for long filenames */
void s4_scroll_row12(UINT8 row, const UINT8 *s, UINT16 px_off) __banked
{
	UINT8 *rb = s4_page_buf;
	INT16 gx;
	UINT8 c1, c2, pa, page, cw, r, col, sh;
	const UINT8 *g;
	UINT16 off, bits;
	UINT32 w;
	UINT8 *p;

	if (row >= 8U || !s) return;
	s4_ensure_gfx();
	memset(rb, 0, 156U);

	if (px_off == 0U)
	{
		s4_stage_row13_text(rb, s);
	}
	else
	{
		gx = -(INT16)px_off;
		while (*s)
		{
			c1 = *s++;
			if (c1 < 0x80U)
			{
				cw = ZH_ASC_W;
				if ((INT16)(gx + (INT16)cw) <= 0) { gx += (INT16)cw; continue; }
				if (gx >= 101) break;
				g = &ASC_DATA[(UINT16)((c1 << 3) + (c1 << 2))];
			}
			else
			{
				if (*s == 0U) break;
				c2 = *s++;
				pa = zh_punct_in(c1, c2);
				if (pa != 0U)
				{
					cw = ZH_ASC_W;
					if ((INT16)(gx + (INT16)cw) <= 0) { gx += (INT16)cw; continue; }
					if (gx >= 101) break;
					g = &ASC_DATA[(UINT16)((pa << 3) + (pa << 2))];
				}
				else
				{
					off = zh_glyph_in(c1, c2, &page);
					if (off == 0xFFFFU) continue;
					cw = ZH_HZ_W;
					if ((INT16)(gx + (INT16)cw) <= 0) { gx += (INT16)cw; continue; }
					if (gx >= 101) break;
					zh_fetch(page, off, zh_gbuf);
					g = zh_gbuf;
				}
			}

			p = rb;
			for (r = 0U; r < 12U; r++, p += 13U)
			{
				bits = (cw == ZH_ASC_W)
				     ? ((UINT16)g[r] << 8)
				     : (((UINT16)g[(UINT8)(r << 1)] << 8) | g[(UINT8)((r << 1) + 1U)]);
				if (bits != 0U)
				{
					if (gx < 0)
					{
						bits <<= (UINT8)(-gx);
						p[0] |= (UINT8)(bits >> 8);
						p[1] |= (UINT8)bits;
					}
					else
					{
						col = (UINT8)((UINT8)gx >> 3);
						sh  = (UINT8)((UINT8)gx & 7U);
						w   = ((UINT32)bits << 8) >> sh;
						p[col] |= (UINT8)(w >> 16);
						if (col < 12U) p[col + 1U] |= (UINT8)(w >> 8);
						if (col < 11U) p[col + 2U] |= (UINT8)w;
					}
				}
			}
			gx += (INT16)cw;
		}

		for (r = 0U; r < 12U; r++)
			rb[(UINT8)(r * 13U + 12U)] &= 0xF8U;
	}

	s4_src  = (UINT16)rb;
	zh_fa_y = S4_ROW_YS[row];
	s4_blast_text12_cgb();
}

void s4_page_commit(void) __banked
{
	static const UINT8 gap_y[8] = { 16U, 31U, 46U, 62U, 77U, 92U, 108U, 124U };
	static const UINT8 gap_h[8] = {  3U,  3U,  4U,  3U,  3U,  4U,   4U,   4U };
	UINT8 r, kind, is_sub = 0U;
	UINT8 need_gaps = (UINT8)(s4_panel_mode != S4_PM_LIST8 &&
	                          s4_panel_mode != S4_PM_WIDE8 &&
	                          s4_panel_mode != S4_PM_BLANK);

	s4_ensure_gfx();

	if (s4_defer_bar != 0xFFU &&
	    (s4_defer_bar == S4_BAR_SD || s4_defer_bar == S4_BAR_PICK) &&
	    currentpath[0] == '/' && currentpath[1] != 0)
	{
		is_sub = 1U;
	}

	if (cgb_mode)
	{
		UINT16 icon_ptrs[8];
		for (r = 0U; r < 8U; r++)
		{
			kind = s4_page_kinds[r];
			s4_icon_pals[r] = (kind == 0xFFU) ? 0U : ((kind == 0U || kind == 3U) ? 1U : ((kind == 2U) ? 3U : 2U));
			if (kind == 0xFFU)      icon_ptrs[r] = (UINT16)S4_ROW_SLICE_EMPTY;
			else if (kind == 0U)    icon_ptrs[r] = (UINT16)S4_ROW_SLICE_FOLDER;
			else if (kind == 3U)    icon_ptrs[r] = (UINT16)S4_ROW_SLICE_STAR;
			else                    icon_ptrs[r] = (UINT16)S4_ROW_SLICE_CART;
		}

		wait_vbl_done();

		s4_hide_ab_footer();
		if (s4_defer_cur != 0xFEU)
		{
			if (s4_defer_cur < 8U) s4_set_cursor(s4_defer_cur);
			else                   s4_hide_cursor();
		}
		if (s4_defer_bar != 0xFFU) s4_place_bar_oam(s4_defer_bar, is_sub);
		SHOW_SPRITES;
		refresh_OAM();

		if (s4_panel_mode != S4_PM_LIST8)
		{
			s4_attr_rect_in(0U, 0U, 0U,  15U, 0U);
			s4_attr_rect_in(3U, 0U, 15U, 15U, 0U);
			if (s4_panel_mode != S4_PM_BLANK && s4_panel_mode != S4_PM_WIDE8)
			{
				s4_rect_in(3U, 2U, 124U, 2U, 0U);
				s4_clear_col0_rows();
			}
		}

		s4_src = (UINT16)s4_icon_pals;
		s4_commit_icon_attrs();

		for (r = 0U; r < 8U; r++)
		{
			s4_icon_src = icon_ptrs[r];
			zh_fa_y = S4_ROW_YS[r];
			s4_blast_icon12();
		}

		if (need_gaps)
		{
			zh_fa_y = 3U; s4_cnt = 1U; s4_clear_span_lines();
			for (r = 0U; r < 8U; r++)
			{
				s4_src  = (UINT16)&s4_page_buf[(UINT16)r * 156U];
				zh_fa_y = S4_ROW_YS[r];
				s4_blast_text12_cgb();
				zh_fa_y = gap_y[r];
				s4_cnt  = gap_h[r];
				s4_clear_span_lines();
			}
		}
		else
		{
			s4_src = (UINT16)s4_page_buf;
			for (r = 0U; r < 8U; r++)
			{
				zh_fa_y = S4_ROW_YS[r];
				s4_blast_text12_cgb();
			}
		}

		if (s4_defer_tab != 0xFFU && s4_shell_tab != s4_defer_tab)
			s4_switch_sidebar_tab(s4_defer_tab);
	}
	else
	{
		wait_vbl_done();
		s4_hide_ab_footer();
		if (s4_defer_cur != 0xFEU)
		{
			if (s4_defer_cur < 8U) s4_set_cursor(s4_defer_cur);
			else                   s4_hide_cursor();
		}
		SHOW_SPRITES;
		refresh_OAM();

		if (s4_defer_tab != 0xFFU && s4_shell_tab != s4_defer_tab)
			s4_switch_sidebar_tab(s4_defer_tab);
		if (need_gaps)
		{
			s4_rect_in(3U, 2U, 124U, 2U, 0U);
			s4_clear_col0_rows();
			s4_clear_8row_gaps();
		}

		s4_src = (UINT16)s4_page_buf;
		for (r = 0U; r < 8U; r++)
		{
			kind = s4_page_kinds[r];
			if (kind == 0xFFU)      s4_icon_src = (UINT16)S4_ROW_SLICE_EMPTY;
			else if (kind == 0U)    s4_icon_src = (UINT16)S4_ROW_SLICE_FOLDER;
			else if (kind == 3U)    s4_icon_src = (UINT16)S4_ROW_SLICE_STAR;
			else                    s4_icon_src = (UINT16)S4_ROW_SLICE_CART;
			zh_fa_y = S4_ROW_YS[r];
			s4_blast_row12();
		}
	}

	if (s4_defer_bar != 0xFFU)
	{
		s4_update_bottom_bar(s4_defer_bar, s4_defer_idx, s4_defer_tot);
		s4_defer_bar = 0xFFU;
	}
	s4_defer_tab = 0xFFU;
	s4_defer_cur = 0xFEU;
	s4_panel_mode = S4_PM_LIST8;
}

/* ---- B. Off-Screen WRAM 15-Tile Wide Multi-Row Blasters ---- */

void s4_wide_blast_single(UINT8 slot, UINT8 y) __banked
{
	if (slot >= 8U) return;
	s4_ensure_gfx();
	s4_src  = (UINT16)&s4_page_buf[(UINT16)slot * 180U];
	s4_p0   = s4_wide_lcol[slot];
	s4_p1   = s4_wide_rcol[slot];
	zh_fa_y = y;
	s4_blast_wide15();
}

void s4_wide_commit_8rows(UINT8 active_tab, UINT8 bar_mode, UINT8 cursor_row, UINT16 idx, UINT16 total) __banked
{
	static const UINT8 wgap_y[8] = { 16U, 31U, 46U, 62U, 77U, 92U, 108U, 124U };
	static const UINT8 wgap_h[8] = {  3U,  3U,  4U,  3U,  3U,  4U,   4U,   4U };
	UINT8 r;
	UINT8 need_gaps = (UINT8)(s4_panel_mode != S4_PM_WIDE8 &&
	                          s4_panel_mode != S4_PM_LIST8 &&
	                          s4_panel_mode != S4_PM_BLANK);

	s4_ensure_gfx();
	if (s4_shell_tab == 0xFFU)
		s4_draw_shell(active_tab, bar_mode, idx, total);

	wait_vbl_done();

	s4_hide_ab_footer();
	if (cursor_row < 8U) s4_set_cursor(cursor_row);
	else                 s4_hide_cursor();
	if (cgb_mode) s4_place_bar_oam(bar_mode, 0U);
	SHOW_SPRITES;
	refresh_OAM();

	if (s4_panel_mode != S4_PM_WIDE8)
	{
		if (cgb_mode)
			s4_attr_rect_in(0U, 0U, 15U, 15U, 0U);
		if (s4_panel_mode != S4_PM_BLANK && s4_panel_mode != S4_PM_LIST8)
			s4_rect_in(3U, 2U, 124U, 2U, 0U);
	}

	if (need_gaps)
	{
		zh_fa_y = 3U; s4_cnt = 1U; s4_clear_span_lines();
		for (r = 0U; r < 8U; r++)
		{
			s4_src  = (UINT16)&s4_page_buf[(UINT16)r * 180U];
			s4_p0   = s4_wide_lcol[r];
			s4_p1   = s4_wide_rcol[r];
			zh_fa_y = S4_ROW_YS[r];
			s4_blast_wide15();
			zh_fa_y = wgap_y[r];
			s4_cnt  = wgap_h[r];
			s4_clear_span_lines();
		}
	}
	else
	{
		for (r = 0U; r < 8U; r++)
		{
			s4_src  = (UINT16)&s4_page_buf[(UINT16)r * 180U];
			s4_p0   = s4_wide_lcol[r];
			s4_p1   = s4_wide_rcol[r];
			zh_fa_y = S4_ROW_YS[r];
			s4_blast_wide15();
		}
	}

	if (s4_shell_tab != active_tab)
		s4_switch_sidebar_tab(active_tab);

	s4_update_bottom_bar(bar_mode, idx, total);
	s4_panel_mode = S4_PM_WIDE8;
}

void s4_sub_commit(UINT8 mode_rows, UINT8 cur_x, UINT8 cur_y, UINT8 ax, UINT8 bx, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked
{
	static const UINT8 menu_ys[4]  = { 32U, 50U, 68U, 86U };
	static const UINT8 about_ys[5] = { 28U, 43U, 58U, 73U, 88U };
	UINT8 kind_bit = (UINT8)(mode_rows & 0x80U);
	const UINT8 *rys = kind_bit ? about_ys : menu_ys;
	UINT8 max_rows = kind_bit ? 5U : 4U;
	UINT8 rule_y   = kind_bit ? 104U : 103U;
	UINT8 foot_y   = kind_bit ? 109U : 108U;
	UINT8 pill_y   = kind_bit ? 111U : 110U;
	UINT8 fslot    = kind_bit ? 6U : 5U;
	UINT8 nrows    = (UINT8)(mode_rows & 0x07U);
	UINT8 same_sub;
	UINT8 r;

	s4_ensure_gfx();
	if (s4_shell_tab == 0xFFU)
		s4_draw_shell(0U, bar_mode, idx, total);

	same_sub = (UINT8)(cgb_mode && s4_panel_mode == S4_PM_SUB && s4_sub_kind == kind_bit);

	/* Bake Header Capsule vertical borders (x=8 & x=119, y=10..21) right in WRAM! */
	for (r = 0U; r < 12U; r++)
	{
		s4_page_buf[(UINT8)(r * 15U)]        |= 0x80U;
		s4_page_buf[(UINT8)(r * 15U + 13U)]  |= 0x01U;
	}

	wait_vbl_done();

	if (cur_x != 0U) s4_set_cursor_xy(cur_x, cur_y);
	else             s4_hide_cursor();
	s4_ab_pills_in(ax, bx, pill_y);
	if (cgb_mode) s4_place_bar_oam(bar_mode, 0U);
	SHOW_SPRITES;
	refresh_OAM();

	if (!same_sub)
	{
		if (cgb_mode)
		{
			s4_attr_rect_in(0U,  0U, 15U, 0U,  0U);
			s4_attr_rect_in(0U,  1U, 0U,  2U,  0U);
			s4_attr_rect_in(1U,  1U, 14U, 2U,  4U);
			s4_attr_rect_in(15U, 1U, 15U, 2U,  0U);
			s4_attr_rect_in(0U,  3U, 15U, 15U, 0U);
		}
		s4_rect_in(3U, 2U, 124U, 2U, 0U);
		zh_fa_y = 3U; s4_cnt = 5U; s4_clear_span_lines();
		zh_fa_y = 8U; s4_p0 = 0U;  s4_sub_hline15();
		zh_fa_y = 9U; s4_p0 = 1U;  s4_sub_hline15();
	}

	s4_src = (UINT16)&s4_page_buf[0];
	s4_p0 = 3U; s4_p1 = 3U; zh_fa_y = 10U;
	s4_blast_wide15();

	if (!same_sub)
	{
		zh_fa_y = 22U; s4_p0 = 1U; s4_sub_hline15();
		zh_fa_y = 23U; s4_p0 = 0U; s4_sub_hline15();
		zh_fa_y = 24U; s4_cnt = (UINT8)(rys[0] - 24U); s4_clear_span_lines();
	}

	for (r = 0U; r < max_rows; r++)
	{
		UINT8 ry = rys[r];
		UINT8 next_y = ((UINT8)(r + 1U) < max_rows) ? rys[(UINT8)(r + 1U)] : rule_y;
		if (same_sub)
		{
			s4_src  = (UINT16)&s4_page_buf[(UINT16)(r + 1U) * 180U];
			s4_p0   = (r < nrows) ? s4_wide_lcol[(UINT8)(r + 1U)] : 3U;
			s4_p1   = (r < nrows) ? s4_wide_rcol[(UINT8)(r + 1U)] : 3U;
			zh_fa_y = ry;
			s4_blast_wide15();
		}
		else if (r < nrows)
		{
			s4_src  = (UINT16)&s4_page_buf[(UINT16)(r + 1U) * 180U];
			s4_p0   = s4_wide_lcol[(UINT8)(r + 1U)];
			s4_p1   = s4_wide_rcol[(UINT8)(r + 1U)];
			zh_fa_y = ry;
			s4_blast_wide15();
			zh_fa_y = (UINT8)(ry + 12U);
			s4_cnt  = (UINT8)(next_y - (ry + 12U));
			s4_clear_span_lines();
		}
		else
		{
			zh_fa_y = ry;
			s4_cnt  = (UINT8)(next_y - ry);
			s4_clear_span_lines();
		}
	}

	if (!same_sub)
	{
		zh_fa_y = rule_y; s4_p0 = 2U; s4_sub_hline15();
		zh_fa_y = (UINT8)(rule_y + 1U);
		s4_cnt  = (UINT8)(foot_y - (rule_y + 1U));
		s4_clear_span_lines();
	}

	s4_src = (UINT16)&s4_page_buf[(UINT16)fslot * 180U];
	s4_p0 = 3U; s4_p1 = 3U; zh_fa_y = foot_y;
	s4_blast_wide15();

	if (!cgb_mode)
		s4_ab_pills_in(ax, bx, pill_y);

	if (!same_sub)
	{
		zh_fa_y = (UINT8)(foot_y + 12U);
		s4_cnt  = (UINT8)(128U - (foot_y + 12U));
		s4_clear_span_lines();
	}

	s4_update_bottom_bar(bar_mode, idx, total);
	s4_panel_mode = cgb_mode ? S4_PM_SUB : S4_PM_DIRTY;
	s4_sub_kind   = kind_bit;
}

/* ============================================================================
   4. Finalized Scheme 4 v5 Shell, 27px Zero-Flicker Tabs & Horizontal SD Bar
   ========================================================================== */

UINT8 s4_row_y(UINT8 row) __banked
{
	return (row < 8U) ? S4_ROW_YS[row] : 4U;
}

static void s4_place_spr2(UINT8 oam_slot, UINT8 x, UINT8 y, UINT8 tile0, UINT8 obp_id)
{
	UINT8 prop = cgb_mode ? (UINT8)(S_BANK | (obp_id & 7U)) : 0U;
	shadow_OAM[oam_slot].y = (UINT8)(y + 16U);
	shadow_OAM[oam_slot].x = (UINT8)(x + 8U);
	shadow_OAM[oam_slot].tile = tile0;
	shadow_OAM[oam_slot].prop = prop;

	shadow_OAM[(UINT8)(oam_slot + 1U)].y = (UINT8)(y + 16U);
	shadow_OAM[(UINT8)(oam_slot + 1U)].x = (UINT8)(x + 16U);
	shadow_OAM[(UINT8)(oam_slot + 1U)].tile = (UINT8)(tile0 + 2U);
	shadow_OAM[(UINT8)(oam_slot + 1U)].prop = prop;
}

static void s4_place_spr3(UINT8 oam_slot, UINT8 x, UINT8 y, UINT8 tile0, UINT8 obp_id)
{
	UINT8 prop = (UINT8)(S_BANK | (obp_id & 7U));
	UINT8 i;
	for (i = 0U; i < 3U; i++)
	{
		shadow_OAM[(UINT8)(oam_slot + i)].y = (UINT8)(y + 16U);
		shadow_OAM[(UINT8)(oam_slot + i)].x = (UINT8)(x + 8U + (UINT8)(i << 3));
		shadow_OAM[(UINT8)(oam_slot + i)].tile = (UINT8)(tile0 + (UINT8)(i << 1));
		shadow_OAM[(UINT8)(oam_slot + i)].prop = prop;
	}
}

void s4_set_cursor_xy(UINT8 x, UINT8 y) __banked
{
	s4_ensure_gfx();
	shadow_OAM[0].y = (UINT8)(y + 16U);
	shadow_OAM[0].x = (UINT8)(x + 8U);
	shadow_OAM[0].tile = S4_TILE_ARROW;
	shadow_OAM[0].prop = cgb_mode ? S_BANK : 0U;
	SHOW_SPRITES;
}

void s4_set_cursor(UINT8 row) __banked
{
	if (row >= 8U)
	{
		s4_hide_cursor();
		return;
	}
	s4_set_cursor_xy(4U, (UINT8)(S4_ROW_YS[row] + 2U));
}

void s4_hide_cursor(void) __banked
{
	shadow_OAM[0].y = 0U;
}

void s4_defer_cursor(UINT8 row) __banked
{
	s4_defer_cur = row;
}

void s4_hide_ab_footer(void) __banked
{
	shadow_OAM[7].y  = 0U;
	shadow_OAM[8].y  = 0U;
	shadow_OAM[9].y  = 0U;
	shadow_OAM[10].y = 0U;
}

/* Compact centered rounded-shadow "载入中..." toast over Left Main Window */
void s4_show_loading_toast(void) __banked
{
	UINT8 wb[14];
	UINT8 i;

	s4_ensure_gfx();
	if (s4_shell_tab == 0xFFU)
		s4_draw_shell(0U, S4_BAR_SD, 0U, 0U);
	else if (s4_shell_tab != 0U)
		s4_switch_sidebar_tab(0U);

	wait_vbl_done();
	s4_hide_ab_footer();
	s4_hide_cursor();
	SHOW_SPRITES;
	refresh_OAM();

	s4_attr_rect_in(2U, 6U, 13U, 10U, 0U);
	s4_rounded_box(22U, 50U, 105U, 78U, 3U, 0U, 2U);

	for (i = 0U; ZHS_READING[i]; i++) wb[i] = (UINT8)ZHS_READING[i];
	wb[i] = 0U;
	s4_text12_in(40U, 58U, wb, 3U, 102U);

	s4_panel_mode = S4_PM_DIRTY;
}

static void s4_blast_bar_tiles(const UINT8 *buf, UINT8 base_col, UINT8 ncols, UINT8 start_col, UINT8 keep0)
{
	UINT8 r, tc, b;
	UINT16 row_base;

	for (r = 0U; r < 10U; r++)
	{
		row_base = zh_ytab2[(UINT8)(130U + r)];
		for (tc = start_col; tc <= 15U; tc++)
		{
			b = buf[(UINT8)(r * ncols + (tc - base_col))];
			if (tc == 15U)
			{
				s4_dst  = (UINT16)(row_base + 0x00F0U);
				s4_keep = 0x07U;
				s4_p0   = b;
				s4_p1   = b;
				s4_vram_rmw();
			}
			else if (tc == start_col && keep0 != 0U)
			{
				s4_dst  = (UINT16)(row_base + ((UINT16)tc << 4));
				s4_keep = keep0;
				s4_p0   = (UINT8)(b & (UINT8)(~keep0));
				s4_p1   = s4_p0;
				s4_vram_rmw();
			}
			else
			{
				s4_dst = (UINT16)(row_base + ((UINT16)tc << 4));
				s4_p0  = b;
				s4_p1  = b;
				s4_cnt = 1U;
				s4_vram_set2();
			}
		}
	}
}

void s4_update_bottom_count(UINT16 idx, UINT16 total) __banked
{
	UINT8 cnt_buf[70];
	UINT8 col0, keep0;

	s4_ensure_gfx();
	if (s4_bar_frame_drawn && idx == s4_cur_idx && total == s4_cur_tot)
		return;

	s4_cur_cnt_x = s4_stage_bar_cnt_b(idx, total, s4_cur_cnt_x, cnt_buf, &col0, &keep0);
	s4_blast_bar_tiles(cnt_buf, 9U, 7U, col0, keep0);
	s4_cur_idx = idx;
	s4_cur_tot = total;
}

static const char *s4_bar_label(UINT8 bar_mode)
{
	if (bar_mode == S4_BAR_RECENT) return ZHS_TAB_RECENT;
	if (bar_mode == S4_BAR_SET)    return ZHS_TAB_SET;
	if (bar_mode == S4_BAR_PICK)   return ZHS_BAR_PICK;
	if (bar_mode == S4_BAR_DOC)    return ZHS_BAR_DOC;
	if (bar_mode == S4_BAR_MENU)   return ZHS_BAR_MENU;
	if (bar_mode == S4_BAR_SAVE)   return ZHS_BAR_SAVE;
	if (bar_mode == S4_BAR_CLOCK)  return ZHS_BAR_CLOCK;
	return ZHS_BAR_SD;
}

/* Dynamic Bottom-Left Icon (generous top/bottom margin — NEVER touches y=128!) */
static void s4_place_bar_oam(UINT8 bar_mode, UINT8 is_sub)
{
	if (is_sub)
		s4_place_spr2(13U, 6U, 131U, S4_TILE_MINI_DIR, 1U);
	else if (bar_mode == S4_BAR_RECENT || bar_mode == S4_BAR_CLOCK)
		s4_place_spr2(13U, 6U, 130U, S4_TILE_MINI_CLK, 2U);
	else if (bar_mode == S4_BAR_SET)
		s4_place_spr2(13U, 6U, 130U, S4_TILE_MINI_GEAR, 3U);
	else if (bar_mode == S4_BAR_MENU || bar_mode == S4_BAR_SAVE || bar_mode == S4_BAR_DOC)
		s4_place_spr2(13U, 6U, 130U, S4_TILE_MINI_CART, 5U);
	else
		s4_place_spr2(13U, 5U, 131U, S4_TILE_SD_CARD, 7U);
}

void s4_update_bottom_bar(UINT8 bar_mode, UINT16 idx, UINT16 total) __banked
{
	UINT8 is_sub = 0U;
	UINT8 is_sd_root, lbl_x;
	const char *target_s;
	char dir_buf[36];
	UINT8 full_buf[140];
	UINT8 i;

	s4_ensure_gfx();
	if (!s4_bar_frame_drawn)
	{
		s4_attr_rect_in(0U, 16U, 15U, 17U, 4U);
		s4_rect_in(0U, 128U, 127U, 143U, 1U);

		s4_rect_in(2U, 128U, 125U, 128U, 2U);
		s4_rect_in(2U, 129U, 125U, 139U, 0U);
		s4_rect_in(3U, 140U, 124U, 140U, 0U);

		s4_rect_in(1U, 128U, 1U, 139U, 3U);
		s4_rect_in(126U, 128U, 126U, 139U, 3U);
		s4_px_in(2U, 140U, 3U);
		s4_px_in(125U, 140U, 3U);
		s4_rect_in(3U, 141U, 124U, 141U, 3U);

		s4_rect_in(3U, 142U, 124U, 142U, 2U);
		s4_rect_in(4U, 143U, 123U, 143U, 2U);
		s4_px_in(2U, 141U, 2U);
		s4_px_in(125U, 141U, 2U);
		s4_bar_frame_drawn = 1U;
		s4_reset_bar_cache();
	}

	if ((bar_mode == S4_BAR_SD || bar_mode == S4_BAR_PICK) &&
	    currentpath[0] == '/' && currentpath[1] != 0)
	{
		const char *slash = my_strrchr((const char *)currentpath, '/');
		const char *sub   = (slash != NULL) ? (slash + 1) : ((const char *)currentpath + 1);
		if (*sub != 0)
		{
			is_sub = 1U;
			for (i = 0U; i < 34U && sub[i]; i++) dir_buf[i] = sub[i];
			dir_buf[i] = 0;
		}
	}
	if (!is_sub)
	{
		const char *lbl = s4_bar_label(bar_mode);
		for (i = 0U; i < 34U && lbl[i]; i++) dir_buf[i] = lbl[i];
		dir_buf[i] = 0;
	}
	target_s = dir_buf;

	/* Fast path: if bar icon & left label are unchanged, NEVER touch x=5..83! */
	if (bar_mode == s4_cur_bar_mode &&
	    is_sub   == s4_cur_bar_sub  &&
	    strcmp(target_s, s4_cur_bar_txt) == 0)
	{
		if (cgb_mode) s4_place_bar_oam(bar_mode, is_sub);
		s4_update_bottom_count(idx, total);
		return;
	}

	is_sd_root = (UINT8)(!is_sub && (bar_mode == S4_BAR_SD || bar_mode == S4_BAR_PICK));
	lbl_x = is_sd_root ? 19U : 18U;

	if (cgb_mode)
	{
		s4_place_bar_oam(bar_mode, is_sub);
	}
	else
	{
		s4_rect_in(4U, 129U, 15U, 139U, 0U);
	}

	/* In-place zero-erase write of Cols 2..15 (x=16..124, y=130..139)! */
	s4_cur_cnt_x = s4_stage_bar_full_b((const UINT8 *)target_s, lbl_x, idx, total, full_buf);
	s4_blast_bar_tiles(full_buf, 2U, 14U, 2U, 0U);

	if (!cgb_mode)
	{
		if (is_sub)
			s4_blit_icon2bpp(6U, 131U, 8U, S4_DMG_MINI_DIR);
		else if (bar_mode == S4_BAR_RECENT || bar_mode == S4_BAR_CLOCK)
			s4_blit_icon2bpp(6U, 130U, 9U, S4_DMG_MINI_CLK);
		else if (bar_mode == S4_BAR_SET)
			s4_blit_icon2bpp(6U, 130U, 9U, S4_DMG_MINI_GEAR);
		else if (bar_mode == S4_BAR_MENU || bar_mode == S4_BAR_SAVE || bar_mode == S4_BAR_DOC)
			s4_blit_icon2bpp(6U, 130U, 9U, S4_DMG_MINI_CART);
		else
			s4_blit_icon2bpp(5U, 131U, 8U, S4_DMG_SD_CARD);
	}

	s4_cur_bar_mode = bar_mode;
	s4_cur_bar_sub  = is_sub;
	for (i = 0U; i < 35U && target_s[i]; i++) s4_cur_bar_txt[i] = target_s[i];
	s4_cur_bar_txt[i] = 0;
	s4_cur_idx = idx;
	s4_cur_tot = total;
}

static void s4_draw_single_tab_fast(UINT8 ti, UINT8 is_act)
{
	static const UINT8 tab_y0[3]   = { 3U,  33U, 63U };
	static const UINT8 tab_tr0[3]  = { 0U,  4U,  8U  };
	static const UINT8 tab_tr1[3]  = { 3U,  7U,  11U };
	static const UINT8 tab_tile[3] = { S4_TILE_FOLDER, S4_TILE_CLOCK, S4_TILE_GEAR6 };
	UINT8 y0 = tab_y0[ti];
	UINT8 cx = is_act ? 141U : 140U;
	UINT8 ix = (UINT8)(cx - 6U);
	UINT8 iy = (UINT8)(y0 + 2U);
	UINT8 slot = (UINT8)((ti << 1) + (is_act ? 1U : 0U));

	if (cgb_mode)
	{
		s4_place_spr2((UINT8)(1U + (ti << 1)), ix, iy, tab_tile[ti], (UINT8)(ti + 1U));
		s4_attr_rect_in(16U, tab_tr0[ti], 19U, tab_tr1[ti], is_act ? 0U : 5U);
	}

	zh_fa_y     = y0;
	s4_src      = (UINT16)&S4_TAB_SLICES[(UINT16)slot * 232U];
	s4_icon_src = (UINT16)&S4_TAB_COL15[(UINT16)slot * 58U];
	s4_blast_tab26();

	if (!cgb_mode)
	{
		if (ti == 0U)      s4_blit_icon2bpp(ix, iy, 12U, S4_DMG_TAB_FOLDER);
		else if (ti == 1U) s4_blit_icon2bpp(ix, iy, 12U, S4_DMG_TAB_CLOCK);
		else               s4_blit_icon2bpp(ix, iy, 12U, S4_DMG_TAB_GEAR);
	}
}

static void s4_draw_sidebar_tabs(UINT8 active_tab)
{
	UINT8 ti;

	s4_attr_rect_in(16U, 0U, 19U, 11U, 5U);
	s4_rect_in(127U, 0U,  159U, 2U,  1U);
	s4_rect_in(127U, 32U, 159U, 32U, 1U);
	s4_rect_in(127U, 62U, 159U, 62U, 1U);
	s4_rect_in(127U, 92U, 159U, 95U, 1U);
	s4_rect_in(126U, 3U,  126U, 127U, 3U);

	for (ti = 0U; ti < 3U; ti++)
		s4_draw_single_tab_fast(ti, (UINT8)(ti == active_tab));
}

static void s4_switch_sidebar_tab(UINT8 new_tab)
{
	UINT8 old_tab = s4_shell_tab;

	if (old_tab >= 3U)
	{
		s4_draw_sidebar_tabs(new_tab);
		s4_shell_tab = new_tab;
		return;
	}
	if (old_tab == new_tab) return;

	s4_draw_single_tab_fast(old_tab, 0U);
	s4_draw_single_tab_fast(new_tab, 1U);
	s4_shell_tab = new_tab;
}

static void s4_draw_key_hints(void)
{
	s4_attr_rect_in(16U, 12U, 19U, 14U, 6U);
	s4_attr_rect_in(16U, 15U, 19U, 17U, 7U);
	s4_rect_in(127U, 96U, 159U, 143U, 1U);

	/* Shifted up 1px: SELECT y=96..104, 切换 y=107..116, START y=121..129, 菜单 y=132..141 */
	zh_fa_y = 96U;
	s4_src  = (UINT16)S4_BG_PILL_SEL;
	s4_blast_pill9();

	zh_fa_y = 121U;
	s4_src  = (UINT16)S4_BG_PILL_ST;
	s4_blast_pill9();

	if (cgb_mode)
	{
		s4_place_spr3(15U, 133U, 107U, S4_TILE_HINT_TAB,  6U);
		s4_place_spr3(18U, 133U, 132U, S4_TILE_HINT_MENU, 6U);
	}
	else
	{
		s4_text10_in(133U, 107U, (const UINT8 *)ZHS_KEY_TAB,  3U, 158U);
		s4_text10_in(133U, 132U, (const UINT8 *)ZHS_KEY_MENU, 3U, 158U);
	}
}

static void s4_ab_pills_in(UINT8 ax, UINT8 bx, UINT8 y)
{
	if (cgb_mode)
	{
		if (ax) s4_place_spr2(7U, ax, y, S4_TILE_BADGE_A, 4U);
		else { shadow_OAM[7].y = 0U; shadow_OAM[8].y = 0U; }

		if (bx) s4_place_spr2(9U, bx, y, S4_TILE_BADGE_B, 5U);
		else { shadow_OAM[9].y = 0U; shadow_OAM[10].y = 0U; }
	}
	else
	{
		if (ax) s4_blit_icon2bpp(ax, y, 9U, S4_DMG_BADGE_A);
		if (bx) s4_blit_icon2bpp(bx, y, 9U, S4_DMG_BADGE_B);
	}
}

void s4_draw_ab_pills_at(UINT8 ax, UINT8 bx, UINT8 y) __banked
{
	s4_ensure_gfx();
	if (!cgb_mode) s4_panel_mode = S4_PM_DIRTY;
	s4_ab_pills_in(ax, bx, y);
}

void s4_clear_left_panel(void) __banked
{
	s4_ensure_gfx();
	s4_hide_ab_footer();
	s4_attr_rect_in(0U, 0U, 15U, 15U, 0U);
	if (s4_panel_mode != S4_PM_BLANK)
	{
		s4_rect_in(3U, 2U, 124U, 2U, 0U);
		s4_fast_clear_panel();
		s4_panel_mode = S4_PM_BLANK;
	}
}

void s4_clear_left_row(UINT8 row) __banked
{
	UINT8 y0;

	if (row >= 8U) return;
	s4_panel_mode = S4_PM_DIRTY;
	s4_attr_rect_in(1U, (UINT8)(row << 1), 15U, (UINT8)((row << 1) + 1U), 0U);
	if (row == 0U)
	{
		s4_rect_in(3U, 2U, 124U, 2U, 0U);
		s4_rect_in(2U, 3U, 125U, 15U, 0U);
	}
	else
	{
		y0 = (UINT8)(row << 4);
		s4_rect_in(2U, y0, 125U, (UINT8)(y0 + 15U), 0U);
	}
}

void s4_draw_shell(UINT8 active_tab, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked
{
	s4_ensure_gfx();
	s4_hide_ab_footer();
	SHOW_SPRITES;

	if (s4_shell_tab == 0xFFU)
	{
		s4_bar_frame_drawn = 0U;
		s4_attr_rect_in(0U, 0U, 15U, 15U, 0U);
		s4_rect_in(0U, 0U, 127U, 2U, 1U);
		s4_rect_in(8U, 0U, 23U, 0U, 0U);
		s4_rect_in(0U, 3U, 0U, 127U, 1U);
		s4_rect_in(127U, 3U, 127U, 127U, 1U);

		s4_rect_in(3U, 1U, 124U, 1U, 3U);
		s4_px_in(2U, 2U, 3U);
		s4_px_in(125U, 2U, 3U);
		s4_rect_in(1U, 3U, 1U, 127U, 3U);
		s4_rect_in(126U, 3U, 126U, 127U, 3U);

		s4_rect_in(3U, 2U, 124U, 2U, 0U);
		s4_fast_clear_panel();

		s4_draw_sidebar_tabs(active_tab);
		s4_draw_key_hints();
		s4_update_bottom_bar(bar_mode, idx, total);
		s4_shell_tab = active_tab;
		s4_panel_mode = S4_PM_BLANK;
		return;
	}

	s4_clear_left_panel();
	if (s4_shell_tab != active_tab)
		s4_switch_sidebar_tab(active_tab);
	s4_update_bottom_bar(bar_mode, idx, total);
}

void s4_prepare_list_shell(UINT8 active_tab, UINT8 bar_mode, UINT16 idx, UINT16 total) __banked
{
	if (s4_shell_tab == 0xFFU)
	{
		s4_draw_shell(active_tab, bar_mode, idx, total);
		return;
	}
	s4_defer_tab = active_tab;
	s4_defer_bar = bar_mode;
	s4_defer_idx = idx;
	s4_defer_tot = total;
}

/* Minimal legacy entry points retained for main.c Draw_Text & sdlist.c */
void zh_box_forget(void) __banked {}

void zh_text_row(UINT8 y, UINT8 x, const UINT8 *str, UINT8 len) __banked
{
	UINT8 px, py, w;

	s4_ensure_gfx();
	s4_panel_mode = S4_PM_DIRTY;
	px = (UINT8)(x * 8U);
	py = (UINT8)(y * 8U);
	if (py > 132U) py = 132U;

	w = (UINT8)(len * 8U);
	if (w == 0U) w = 136U;
	if ((UINT16)(px + w) > 160U) w = (UINT8)(160U - px);

	if (w != 0U)
		s4_rect_in(px, py, (UINT8)(px + w - 1U), (UINT8)(py + 11U), (UINT8)(zh_last_bg & 3U));

	s4_text12_in(px, py, str, ((zh_last_bg & 3U) == 3U) ? 0U : 3U, (UINT8)(px + w));
}
