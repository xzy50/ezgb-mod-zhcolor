/* ============================================================================
   ui_zh_ext.c  -  Bank 1 WRAM Wide-Row, Bottom-Bar & Clean Launch Handoff
   ========================================================================== */

#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>

#pragma bank 1

#include "main.h"
#include "ui_zh.h"
#include "ezcfg.h"
#include "s4_assets.h"

extern const UINT8 ASC_DATA[1536];
extern UINT8 zh_gbuf[24];
extern UINT8 s4_page_buf[1440];
extern UINT8 s4_wide_lcol[8];
extern UINT8 s4_wide_rcol[8];

extern UINT8 zh_punct_in(UINT8 c1, UINT8 c2);
extern UINT16 zh_glyph_in(UINT8 c1, UINT8 c2, UINT8 *page);

#include "s4_assets_b1.inc"

void s4_apply_palettes(void) __banked
{
	UINT8 pal, i;

	if (!cgb_mode)
	{
		BGP_REG  = 0xE4U;
		OBP0_REG = 0xE4U;
		OBP1_REG = 0xE4U;
		return;
	}

	if (!(LCDC_REG & 0x80U))
	{
		BCPS_REG = 0x80U;
		OCPS_REG = 0x80U;
		for (i = 0U; i < 64U; i++)
		{
			BCPD_REG = S4_BGP_DATA[i];
			OCPD_REG = S4_OBP_DATA[i];
		}
		return;
	}

	for (pal = 0U; pal < 8U; pal++)
	{
		wait_vbl_done();
		BCPS_REG = (UINT8)(0x80U | (pal << 3));
		OCPS_REG = (UINT8)(0x80U | (pal << 3));
		for (i = 0U; i < 8U; i++)
		{
			BCPD_REG = S4_BGP_DATA[(UINT8)((pal << 3) + i)];
			OCPD_REG = S4_OBP_DATA[(UINT8)((pal << 3) + i)];
		}
	}
}

/* Zero-glitch VBlank-locked LCD shutdown + 1x speed restore before game boot:
   1. Wait for VBlank (LY=144), blank sprites & set all palettes to pure white,
   2. Scan 1 clean white frame so real GBC LCD liquid-crystal cells discharge evenly,
   3. Turn LCDC_REG off strictly at VBlank (LY=144),
   4. Execute cpu_slow() ONLY while LCDC_REG == 0 (preventing STOP scanline tearing!),
   5. Disable interrupts after cpu_slow() (since GBDK cpu_slow() executes EI). */
void s4_prepare_launch(void) __banked
{
	UINT8 i;

	if (LCDC_REG & 0x80U)
	{
		while (LY_REG >= 144U) {}
		while (LY_REG < 144U) {}
		HIDE_SPRITES;
		BGP_REG  = 0x00U;
		OBP0_REG = 0x00U;
		OBP1_REG = 0x00U;
		if (cgb_mode)
		{
			BCPS_REG = 0x80U;
			OCPS_REG = 0x80U;
			for (i = 0U; i < 64U; i++)
			{
				BCPD_REG = 0xFFU;
				OCPD_REG = 0xFFU;
			}
		}
		while (LY_REG >= 144U) {}
		while (LY_REG < 144U) {}
		LCDC_REG = 0x00U;
	}

	if (cgb_mode)
		cpu_slow();

	disable_interrupts();
}

static const UINT8 *s4_find_hz10_local(UINT8 c1, UINT8 c2)
{
	UINT8 lo = 0U, hi = S4_HZ10_COUNT, mid;
	UINT16 target = ((UINT16)c1 << 8) | c2;
	UINT16 cur;

	while (lo < hi)
	{
		mid = (UINT8)(lo + ((UINT8)(hi - lo) >> 1));
		cur = ((UINT16)S4_HZ10[mid].c1 << 8) | S4_HZ10[mid].c2;
		if (cur == target) return S4_HZ10[mid].rows;
		if (cur < target) lo = (UINT8)(mid + 1U);
		else              hi = mid;
	}
	return 0;
}

UINT8 s4_fetch_hz10_b(UINT8 c1, UINT8 c2, UINT8 *dst20) __banked
{
	const UINT8 *g = s4_find_hz10_local(c1, c2);
	if (!g) return 0U;
	memcpy(dst20, g, 20U);
	return 1U;
}

UINT16 s4_text12_width(const UINT8 *s) __banked
{
	UINT16 w = 0U;
	UINT8 c1, c2, pg;

	while (*s)
	{
		c1 = *s++;
		if (c1 < 0x80U) { w += ZH_ASC_W; continue; }
		if (*s == 0U) break;
		c2 = *s++;
		if (zh_punct_in(c1, c2) != 0U) w += ZH_ASC_W;
		else if (zh_glyph_in(c1, c2, &pg) != 0xFFFFU) w += ZH_HZ_W;
	}
	return w;
}

void s4_wide_begin(UINT8 count) __banked
{
	UINT8 i;
	if (count > 8U) count = 8U;
	memset(s4_page_buf, 0, (UINT16)count * 180U);
	for (i = 0U; i < 8U; i++)
	{
		s4_wide_lcol[i] = 3U;
		s4_wide_rcol[i] = 3U;
	}
}

void s4_wide_colors(UINT8 slot, UINT8 lcol, UINT8 rcol) __banked
{
	if (slot < 8U)
	{
		s4_wide_lcol[slot] = lcol;
		s4_wide_rcol[slot] = rcol;
	}
}

static void s4_wide_or_glyph(UINT8 *slot_buf, UINT8 x, UINT8 y_in, UINT8 h, UINT8 bpr, const UINT8 *g)
{
	UINT8 xr, col, sh, r;
	UINT16 bits;
	UINT32 w;
	UINT8 *p;

	if (x < 8U || x >= 125U) return;
	xr  = (UINT8)(x - 8U);
	col = (UINT8)(xr >> 3);
	sh  = (UINT8)(xr & 7U);

	for (r = 0U; r < h; r++)
	{
		if ((UINT8)(y_in + r) >= 12U) break;
		bits = (bpr == 1U)
		     ? ((UINT16)g[r] << 8)
		     : (((UINT16)g[(UINT8)(r << 1)] << 8) | g[(UINT8)((r << 1) + 1U)]);
		if (bits != 0U)
		{
			w = ((UINT32)bits << 8) >> sh;
			p = &slot_buf[(UINT8)((y_in + r) * 15U + col)];
			p[0] |= (UINT8)(w >> 16);
			if (col < 14U) p[1] |= (UINT8)(w >> 8);
			if (col < 13U) p[2] |= (UINT8)w;
		}
	}
}

UINT8 s4_wide_text12(UINT8 slot, UINT8 x, const UINT8 *s, UINT8 x_limit) __banked
{
	UINT8 *sb;
	UINT8 c1, c2, pa, page;
	UINT16 off;

	if (slot >= 8U || !s) return x;
	sb = &s4_page_buf[(UINT16)slot * 180U];

	while (*s)
	{
		c1 = *s++;
		if (c1 < 0x80U)
		{
			if ((UINT8)(x + ZH_ASC_W) > x_limit) break;
			s4_wide_or_glyph(sb, x, 0U, 12U, 1U, &ASC_DATA[(UINT16)c1 * 12U]);
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}
		if (*s == 0U) break;
		c2 = *s++;

		pa = zh_punct_in(c1, c2);
		if (pa != 0U)
		{
			if ((UINT8)(x + ZH_ASC_W) > x_limit) break;
			s4_wide_or_glyph(sb, x, 0U, 12U, 1U, &ASC_DATA[(UINT16)pa * 12U]);
			x = (UINT8)(x + ZH_ASC_W);
			continue;
		}

		if ((UINT8)(x + ZH_HZ_W) > x_limit) break;
		off = zh_glyph_in(c1, c2, &page);
		if (off == 0xFFFFU) continue;
		zh_fetch(page, off, zh_gbuf);
		s4_wide_or_glyph(sb, x, 0U, 12U, 2U, zh_gbuf);
		x = (UINT8)(x + ZH_HZ_W);
	}
	return x;
}

UINT8 s4_wide_text10(UINT8 slot, UINT8 x, const UINT8 *s, UINT8 x_limit) __banked
{
	UINT8 *sb;
	UINT8 c1, c2, pa, page;
	const UINT8 *g;
	UINT16 off;

	if (slot >= 8U || !s) return x;
	sb = &s4_page_buf[(UINT16)slot * 180U];

	while (*s)
	{
		c1 = *s++;
		if (c1 < 0x80U)
		{
			if ((UINT8)(x + 5U) > x_limit) break;
			if (c1 >= 0x20U && c1 <= 0x7EU)
				s4_wide_or_glyph(sb, x, 1U, 10U, 1U, &S4_ASC10[(UINT16)(c1 - 0x20U) * 10U]);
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
				s4_wide_or_glyph(sb, x, 1U, 10U, 1U, &S4_ASC10[(UINT16)(pa - 0x20U) * 10U]);
			x = (UINT8)(x + 5U);
			continue;
		}

		g = s4_find_hz10_local(c1, c2);
		if (g)
		{
			if ((UINT8)(x + 10U) > x_limit) break;
			s4_wide_or_glyph(sb, x, 1U, 10U, 2U, g);
			x = (UINT8)(x + 10U);
		}
		else
		{
			if ((UINT8)(x + 12U) > x_limit) break;
			off = zh_glyph_in(c1, c2, &page);
			if (off != 0xFFFFU)
			{
				zh_fetch(page, off, zh_gbuf);
				s4_wide_or_glyph(sb, x, 0U, 12U, 2U, zh_gbuf);
			}
			x = (UINT8)(x + 12U);
		}
	}
	return x;
}

/* ============================================================================
   Zero-Flicker In-Place Bottom-Bar 10px Compositors (y=130..139)
   ========================================================================== */

static void s4_bar_or_glyph(UINT8 *buf, UINT8 base_x, UINT8 ncols, UINT8 x, UINT8 bpr, const UINT8 *g)
{
	UINT8 xr, col, sh, r;
	UINT16 bits;
	UINT32 w;
	UINT8 *p;

	if (x < base_x || x >= 125U) return;
	xr  = (UINT8)(x - base_x);
	col = (UINT8)(xr >> 3);
	sh  = (UINT8)(xr & 7U);
	if (col >= ncols) return;

	for (r = 0U; r < 10U; r++)
	{
		bits = (bpr == 1U)
		     ? ((UINT16)g[r] << 8)
		     : (((UINT16)g[(UINT8)(r << 1)] << 8) | g[(UINT8)((r << 1) + 1U)]);
		if (bits != 0U)
		{
			w = ((UINT32)bits << 8) >> sh;
			p = &buf[(UINT8)(r * ncols + col)];
			p[0] |= (UINT8)(w >> 16);
			if ((UINT8)(col + 1U) < ncols) p[1] |= (UINT8)(w >> 8);
			if ((UINT8)(col + 2U) < ncols) p[2] |= (UINT8)w;
		}
	}
}

static void s4_fmt_num_pad(char **pp, UINT16 v, UINT8 width)
{
	char *p = *pp;
	if (width >= 4U || v >= 1000U)
	{
		*p++ = (char)('0' + (UINT8)(v / 1000U));
		v %= 1000U;
	}
	if (width >= 3U || v >= 100U)
	{
		*p++ = (char)('0' + (UINT8)(v / 100U));
		v %= 100U;
	}
	*p++ = (char)('0' + (UINT8)(v / 10U));
	*p++ = (char)('0' + (UINT8)(v % 10U));
	*pp = p;
}

static UINT8 s4_fmt_bar_cnt(UINT16 idx, UINT16 total, char *cbuf)
{
	char *p = cbuf;
	UINT8 w = (total >= 1000U) ? 4U : ((total >= 100U) ? 3U : 2U);
	s4_fmt_num_pad(&p, idx, w);
	*p++ = '/';
	s4_fmt_num_pad(&p, total, w);
	*p = 0;
	return (UINT8)(123U - (UINT8)((UINT8)(p - cbuf) * 5U));
}

UINT8 s4_stage_bar_cnt_b(UINT16 idx, UINT16 total, UINT8 prev_cnt_x, UINT8 *buf70, UINT8 *out_col0, UINT8 *out_keep0) __banked
{
	char cbuf[12];
	UINT8 x0, eff_x, i, cx;

	x0 = s4_fmt_bar_cnt(idx, total, cbuf);
	memset(buf70, 0, 70U); /* Cols 9..15 (x=72..127), 7 cols x 10 rows */

	cx = x0;
	for (i = 0U; cbuf[i]; i++)
	{
		s4_bar_or_glyph(buf70, 72U, 7U, cx, 1U, &S4_ASC10[(UINT16)((UINT8)cbuf[i] - 0x20U) * 10U]);
		cx = (UINT8)(cx + 5U);
	}
	for (i = 0U; i < 10U; i++)
		buf70[(UINT8)(i * 7U + 6U)] &= 0xF8U;

	eff_x = (prev_cnt_x < x0) ? prev_cnt_x : x0;
	if (eff_x < 72U) eff_x = 72U;
	*out_col0  = (UINT8)(eff_x >> 3);
	*out_keep0 = (UINT8)(~(0xFFU >> (eff_x & 7U)));
	return x0;
}

UINT8 s4_stage_bar_full_b(const UINT8 *lbl, UINT8 lbl_x, UINT16 idx, UINT16 total, UINT8 *buf140) __banked
{
	char cbuf[12];
	UINT8 x0, cx, c1, c2, pa, page, i;
	const UINT8 *g;
	UINT8 g10_tmp[20];
	UINT16 off;
	UINT8 x_limit;

	x0 = s4_fmt_bar_cnt(idx, total, cbuf);
	memset(buf140, 0, 140U); /* Cols 2..15 (x=16..127), 14 cols x 10 rows */

	cx = x0;
	for (i = 0U; cbuf[i]; i++)
	{
		s4_bar_or_glyph(buf140, 16U, 14U, cx, 1U, &S4_ASC10[(UINT16)((UINT8)cbuf[i] - 0x20U) * 10U]);
		cx = (UINT8)(cx + 5U);
	}

	x_limit = (UINT8)(x0 - 3U);
	cx = (lbl_x < 16U) ? 16U : lbl_x;
	while (lbl && *lbl)
	{
		c1 = *lbl++;
		if (c1 < 0x80U)
		{
			if ((UINT8)(cx + 5U) > x_limit) break;
			if (c1 >= 0x20U && c1 <= 0x7EU)
				s4_bar_or_glyph(buf140, 16U, 14U, cx, 1U, &S4_ASC10[(UINT16)(c1 - 0x20U) * 10U]);
			cx = (UINT8)(cx + 5U);
			continue;
		}
		if (*lbl == 0U) break;
		c2 = *lbl++;

		pa = zh_punct_in(c1, c2);
		if (pa != 0U)
		{
			if ((UINT8)(cx + 5U) > x_limit) break;
			if (pa >= 0x20U && pa <= 0x7EU)
				s4_bar_or_glyph(buf140, 16U, 14U, cx, 1U, &S4_ASC10[(UINT16)(pa - 0x20U) * 10U]);
			cx = (UINT8)(cx + 5U);
			continue;
		}

		g = s4_find_hz10_local(c1, c2);
		if (g)
		{
			if ((UINT8)(cx + 10U) > x_limit) break;
			s4_bar_or_glyph(buf140, 16U, 14U, cx, 2U, g);
			cx = (UINT8)(cx + 10U);
		}
		else
		{
			if ((UINT8)(cx + 12U) > x_limit) break;
			off = zh_glyph_in(c1, c2, &page);
			if (off != 0xFFFFU)
			{
				zh_fetch(page, off, zh_gbuf);
				memcpy(g10_tmp, &zh_gbuf[2], 20U);
				g10_tmp[0]  |= zh_gbuf[0];
				g10_tmp[1]  |= zh_gbuf[1];
				g10_tmp[18] |= zh_gbuf[22];
				g10_tmp[19] |= zh_gbuf[23];
				s4_bar_or_glyph(buf140, 16U, 14U, cx, 2U, g10_tmp);
			}
			cx = (UINT8)(cx + 12U);
		}
	}

	for (i = 0U; i < 10U; i++)
		buf140[(UINT8)(i * 14U + 13U)] &= 0xF8U;

	return x0;
}
