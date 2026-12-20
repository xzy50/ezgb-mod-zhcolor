/* ============================================================================
   s4_pages.c  -  Chinese CGB Settings Tab, Clock Editor & Modal Cards
   Lives in Bank 4 alongside rommenu.c.
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>
#include <string.h>

#pragma bank 4

#include "ezgb_hw.h"
#include "main.h"
#include "RTC.h"
#include "ezcfg.h"
#include "plays.h"
#include "ui_zh.h"
#include "zh_str.h"
#include "s4_pages.h"

extern const UINT8 ASC_DATA[1536];
extern TCHAR currentpath_temp[MAX_path_len];
extern UINT8 Save_new_SAVE_b(UINT32 filesize) __banked;

#define S4_SET_COUNT 11U

#define SET_R_CLOCK    0U
#define SET_R_AUTOSAVE 1U
#define SET_R_CLEAN    2U
#define SET_R_FLAUNCH  3U
#define SET_R_FGAME    4U
#define SET_R_PLAYS    5U
#define SET_R_DAILY    6U
#define SET_R_RTCSD    7U
#define SET_R_SKIP     8U
#define SET_R_SGB      9U
#define SET_R_ABOUT    10U

#define UNBCD_B(x) ((UINT8)(((x) & 0x0FU) + (((x) >> 4) * 10U)))
#define TO_BCD(x)  ((UINT8)((((x) / 10U) << 4) + ((x) % 10U)))

static UINT8 wbuf[48];

static UINT8 s4p_text12(UINT8 x, UINT8 y, const char *s, UINT8 col, UINT8 x_limit)
{
	UINT8 i;
	for (i = 0U; i < 46U && s[i]; i++) wbuf[i] = (UINT8)s[i];
	wbuf[i] = 0U;
	return s4_text12_col(x, y, wbuf, col, x_limit);
}

static void s4p_put2(char *p, UINT8 v)
{
	p[0] = (char)('0' + (UINT8)(v / 10U));
	p[1] = (char)('0' + (UINT8)(v % 10U));
}

static char s4p_hex1(UINT8 v)
{
	return (char)((v < 10U) ? ('0' + v) : ('A' - 10U + v));
}

static UINT8 s4p_fw_ver(void)
{
	UINT8 v;
	hw_set_page(A000Address_read_FPGA_ver);
	v = HW_WINDOW_REG;
	hw_set_page(A000Address_TF);
	return v;
}

static void s4p_read_rtc(UINT8 *dt)
{
	hw_set_page(A000Address_RTC);
	dt[0] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 8))   & 0x7FU); /* sec */
	dt[1] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 9))   & 0x7FU); /* min */
	dt[2] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 0xA)) & 0x3FU); /* hour */
	dt[3] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 0xB)) & 0x3FU); /* day */
	dt[4] = *((volatile UINT8 *)(Base_RTCbuffer + 0xC)) & 0x07U;          /* wkd */
	dt[5] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 0xD)) & 0x1FU); /* mon */
	dt[6] = UNBCD_B(*((volatile UINT8 *)(Base_RTCbuffer + 0xE)));         /* yr */
	hw_set_page(A000Address_TF);

	if (dt[6] > 99U) dt[6] = 26U;
	if (dt[5] < 1U || dt[5] > 12U) dt[5] = 1U;
	if (dt[3] < 1U || dt[3] > 31U) dt[3] = 1U;
	if (dt[2] > 23U) dt[2] = 0U;
	if (dt[1] > 59U) dt[1] = 0U;
	if (dt[0] > 59U) dt[0] = 0U;
}

static UINT8 s4p_days_in_month(UINT8 yr, UINT8 mo)
{
	static const UINT8 dim[13] = { 0,31,28,31,30,31,30,31,31,30,31,30,31 };
	if (mo < 1U || mo > 12U) return 31U;
	if (mo == 2U && (yr & 3U) == 0U) return 29U;
	return dim[mo];
}

static UINT8 s4p_weekday(UINT8 yr, UINT8 mo, UINT8 d)
{
	static const UINT8 t[12] = { 0,3,2,5,0,3,5,1,4,6,2,4 };
	UINT16 y = (UINT16)(2000U + yr);
	UINT16 w;
	if (mo < 3U) y--;
	w = (UINT16)(y + y / 4U - y / 100U + y / 400U + t[mo - 1U] + d);
	return (UINT8)((w % 7U) + 1U);
}

static void s4p_write_rtc(const UINT8 *dt)
{
	UINT8 cfg_t[7];

	hw_set_page(A000Address_RTC);
	*((volatile UINT8 *)(Base_RTCbuffer + 8))   = TO_BCD(dt[0]);
	*((volatile UINT8 *)(Base_RTCbuffer + 9))   = TO_BCD(dt[1]);
	*((volatile UINT8 *)(Base_RTCbuffer + 0xA)) = TO_BCD(dt[2]);
	*((volatile UINT8 *)(Base_RTCbuffer + 0xB)) = TO_BCD(dt[3]);
	*((volatile UINT8 *)(Base_RTCbuffer + 0xC)) = s4p_weekday(dt[6], dt[5], dt[3]);
	*((volatile UINT8 *)(Base_RTCbuffer + 0xD)) = TO_BCD(dt[5]);
	*((volatile UINT8 *)(Base_RTCbuffer + 0xE)) = TO_BCD(dt[6]);
	HW_BEGIN();
	HW_RTC_PAGE = 1;
	HW_END();
	hw_set_page(A000Address_TF);

	cfg_t[0] = dt[0]; cfg_t[1] = dt[1]; cfg_t[2] = dt[2];
	cfg_t[3] = dt[3]; cfg_t[4] = 1U;    cfg_t[5] = dt[5]; cfg_t[6] = dt[6];
	cfg_timeset(cfg_t);
}

/* ============================================================================
   Modal Toast, Alert & Boot RTC / Save Cards inside Left Main Window
   ========================================================================== */

static void s4p_center_line(UINT8 y, const UINT8 *s, UINT8 col)
{
	UINT16 w;
	UINT8 x;

	w = s4_text12_width(s);
	if (w >= 96U) x = 16U;
	else x = (UINT8)(64U - (UINT8)(w >> 1));
	s4_text12_col(x, y, s, col, 114U);
}

static void s4p_draw_modal_card(const char *title)
{
	UINT16 tw;
	UINT8 tx, i;

	s4_attr_rect(1U, 2U, 14U, 15U, 0U);
	s4_fill_rect(8U, 16U, 119U, 118U, 0U);
	s4_fill_rect(10U, 119U, 118U, 120U, 2U);
	s4_fill_rect(120U, 19U, 121U, 118U, 2U);

	s4_attr_rect(1U, 2U, 14U, 3U, 4U);
	s4_fill_rect(9U, 17U, 118U, 30U, 0U);
	s4_hline(10U, 117U, 16U, 3U);
	s4_put_px(9U, 17U, 3U);
	s4_put_px(118U, 17U, 3U);
	s4_vline(8U, 18U, 116U, 3U);
	s4_vline(119U, 18U, 116U, 3U);
	s4_hline(9U, 118U, 31U, 3U);
	s4_put_px(9U, 117U, 3U);
	s4_put_px(118U, 117U, 3U);
	s4_hline(10U, 117U, 118U, 3U);

	for (i = 0U; i < 44U && title[i]; i++) wbuf[i] = (UINT8)title[i];
	wbuf[i] = 0U;
	tw = s4_text12_width(wbuf);
	tx = (tw < 104U) ? (UINT8)(64U - (UINT8)(tw >> 1)) : 12U;
	s4_text12_col(tx, 18U, wbuf, 3U, 116U);
}

void s4_card_toast(const UINT8 *s1, const UINT8 *s2) __banked
{
	UINT8 y0, y1;

	wait_vbl_done();
	s4_hide_cursor();
	s4_hide_ab_footer();
	SHOW_SPRITES;
	refresh_OAM();
	y0 = s2 ? 40U : 48U;
	y1 = s2 ? 92U : 82U;

	s4_attr_rect(1U, (UINT8)(y0 >> 3), 14U, (UINT8)((y1 + 2U) >> 3), 0U);
	s4_rounded_box(10U, y0, 117U, y1, 3U, 0U, 2U);

	if (s2)
	{
		if (s1) s4p_center_line(50U, s1, 3U);
		s4p_center_line(68U, s2, 2U);
	}
	else if (s1)
	{
		s4p_center_line(59U, s1, 3U);
	}
}

void s4_card_alert_a(const UINT8 *s1, const UINT8 *s2) __banked
{
	wait_vbl_done();
	s4_hide_cursor();
	s4_draw_ab_pills_at(44U, 0U, 86U);
	SHOW_SPRITES;
	refresh_OAM();

	s4_attr_rect(1U, 4U, 14U, 13U, 0U);
	s4_rounded_box(10U, 34U, 117U, 102U, 3U, 0U, 2U);

	if (s1) s4p_center_line(44U, s1, 3U);
	if (s2) s4p_center_line(62U, s2, 2U);

	s4_hline(14U, 113U, 80U, 2U);
	s4p_text12(56U, 84U, ZHS_BTN_OK, 3U, 114U);

	pad_take();
	while (!(pad_take() & J_A)) wait_vbl_done();
}

static void s4p_fmt_dt_pair(const UINT8 *t, UINT8 is_hex, char *d_out, char *t_out)
{
	UINT8 i, v;
	for (i = 0U; i < 3U; i++)
	{
		v = t[i];
		if (is_hex)
		{
			d_out[i * 3U]     = s4p_hex1((UINT8)(v >> 4));
			d_out[i * 3U + 1] = s4p_hex1((UINT8)(v & 0x0FU));
		}
		else
		{
			s4p_put2(&d_out[i * 3U], v);
		}
		d_out[i * 3U + 2] = '-';

		v = t[3U + i];
		if (is_hex)
		{
			t_out[i * 3U]     = s4p_hex1((UINT8)(v >> 4));
			t_out[i * 3U + 1] = s4p_hex1((UINT8)(v & 0x0FU));
		}
		else
		{
			s4p_put2(&t_out[i * 3U], v);
		}
		t_out[i * 3U + 2] = ':';
	}
	d_out[8] = 0;
	t_out[8] = 0;
}

UINT8 s4_boot_rtc_prompt(const UINT8 *chip_raw, const UINT8 *sd_rtc) __banked
{
	char d_str[10], t_str[10];
	UINT8 keys;

	s4_shell_invalidate();
	s4_draw_shell(0U, S4_BAR_CLOCK, 1U, 1U);
	s4_hide_cursor();

	s4p_draw_modal_card(ZHS_RTC_TITLE);

	s4p_fmt_dt_pair(chip_raw, 1U, d_str, t_str);
	s4p_text12(14U, 37U, ZHS_RTC_CHIP, 2U, 42U);
	s4p_text12(44U, 37U, d_str, 2U, 116U);
	s4p_text12(44U, 51U, t_str, 2U, 116U);

	s4p_fmt_dt_pair(sd_rtc, 0U, d_str, t_str);
	s4p_text12(14U, 67U, ZHS_RTC_SD, 3U, 42U);
	s4p_text12(44U, 67U, d_str, 3U, 116U);
	s4p_text12(44U, 81U, t_str, 3U, 116U);

	s4_hline(12U, 115U, 97U, 2U);
	s4_draw_ab_pills_at(15U, 67U, 102U);
	s4p_text12(27U, 100U, ZHS_BTN_RESTORE, 3U, 64U);
	s4p_text12(79U, 100U, ZHS_BTN_SKIP,    3U, 116U);

	while (joypad() & (J_A | J_B)) wait_vbl_done();
	while (1)
	{
		wait_vbl_done();
		keys = joypad();
		if (keys & (J_A | J_B)) break;
	}
	while (joypad() & (J_A | J_B)) wait_vbl_done();

	s4_hide_ab_footer();
	s4_clear_left_panel();
	return (keys & J_A) ? 1U : 0U;
}

void s4_boot_save_dialog(UINT32 save_blocks, UINT8 autosave) __banked
{
	UINT8 keys, n, k, fail;
	UINT32 filesize = (save_blocks << 13);

	s4_shell_invalidate();
	s4_draw_shell(0U, S4_BAR_SAVE, 1U, 1U);
	s4_hide_cursor();

	s4p_draw_modal_card(ZHS_SAV_ASK);

	n = (UINT8)strlen(currentpath_temp);
	k = (n > 7U) ? 7U : 0U;
	for (n = 0U; n < 44U && currentpath_temp[k + n]; n++)
		wbuf[n] = (UINT8)currentpath_temp[k + n];
	if (n > 4U && wbuf[n - 4U] == '.') n = (UINT8)(n - 4U);
	wbuf[n] = 0U;
	s4p_center_line(56U, wbuf, 3U);

	if (autosave != 1U)
	{
		s4_hline(12U, 115U, 95U, 2U);
		s4_draw_ab_pills_at(15U, 67U, 101U);
		s4p_text12(27U, 99U, ZHS_BTN_SAVE, 3U, 64U);
		s4p_text12(79U, 99U, ZHS_BTN_SKIP, 3U, 116U);
		pad_take();
		while (1)
		{
			wait_vbl_done();
			keys = pad_take();
			if (keys & J_A) break;
			if (keys & J_B)
			{
				s4_hide_ab_footer();
				s4_clear_left_panel();
				return;
			}
		}
	}

	s4_hide_ab_footer();
	s4_fill_rect(10U, 92U, 117U, 116U, 0U);
	s4p_text12(28U, 98U, ZHS_SAV_BUSY, 2U, 115U);

	fail = Save_new_SAVE_b(filesize);
	s4_fill_rect(10U, 82U, 117U, 116U, 0U);
	if (fail != 0U)
	{
		s4p_text12(22U, 84U, ZHS_SAV_ERR1, 3U, 115U);
		s4_draw_ab_pills_at(0U, 30U, 102U);
		s4p_text12(42U, 100U, ZHS_BTN_BACK, 2U, 115U);
		while (!(joypad() & J_B)) wait_vbl_done();
		while (joypad() & J_B) wait_vbl_done();
		s4_hide_ab_footer();
	}
	else
	{
		s4p_text12(22U, 98U, ZHS_SAV_OK, 3U, 115U);
		delay(400);
	}
	s4_clear_left_panel();
}

/* ============================================================================
   Inline RTC Clock Editor & 5-Row System Info Card inside Left Main Window
   ========================================================================== */

/* Atomic in-place clock field renderer (direct VRAM tile update) */
static void s4p_draw_clk_field(UINT8 x, UINT8 y, UINT16 val, UINT8 digits, UINT8 sel)
{
	char b[5];
	UINT8 x0 = (UINT8)(x - 1U);
	UINT8 w_px = (UINT8)(digits * 6U + 2U);
	UINT8 tc0 = (UINT8)(x0 >> 3);
	UINT8 tc1 = (UINT8)((x0 + w_px - 1U) >> 3);
	UINT8 ncols = (UINT8)(tc1 - tc0 + 1U);
	UINT8 base_x = (UINT8)(tc0 << 3);
	UINT32 box_w = (0xFFFFFFFFUL << (UINT8)(32U - w_px)) >> (x0 & 7U);
	UINT8 r, d, c, bm, im;
	UINT32 txt_w, ink_w;

	if (digits == 4U)
	{
		s4p_put2(b, (UINT8)(val / 100U));
		s4p_put2(b + 2, (UINT8)(val % 100U));
	}
	else
	{
		s4p_put2(b, (UINT8)val);
	}

	for (r = 0U; r < 14U; r++)
	{
		txt_w = 0UL;
		if (r >= 1U && r <= 12U)
		{
			UINT8 gy = (UINT8)(r - 1U);
			for (d = 0U; d < digits; d++)
			{
				UINT8 gb = ASC_DATA[(UINT16)((UINT8)b[d]) * 12U + gy];
				if (gb)
				{
					UINT8 dx = (UINT8)((x - base_x) + d * 6U);
					txt_w |= ((UINT32)gb << 24) >> dx;
				}
			}
		}
		ink_w = sel ? (box_w & (~txt_w)) : (box_w & txt_w);
		for (c = 0U; c < ncols; c++)
		{
			UINT8 shift = (UINT8)(24U - (c << 3));
			bm = (UINT8)(box_w >> shift);
			im = (UINT8)(ink_w >> shift);
			s4_rmw_tile_xy((UINT8)(tc0 + c), (UINT8)(y - 1U + r), (UINT8)(~bm), im, im);
		}
	}
}

static void s4p_draw_clk_idx(UINT8 idx, const UINT8 *dt, UINT8 sel)
{
	if      (idx == 0U) s4p_draw_clk_field(33U, 40U, (UINT16)(2000U + dt[6]), 4U, sel);
	else if (idx == 1U) s4p_draw_clk_field(66U, 40U, dt[5], 2U, sel);
	else if (idx == 2U) s4p_draw_clk_field(87U, 40U, dt[3], 2U, sel);
	else if (idx == 3U) s4p_draw_clk_field(39U, 62U, dt[2], 2U, sel);
	else if (idx == 4U) s4p_draw_clk_field(59U, 62U, dt[1], 2U, sel);
	else                s4p_draw_clk_field(79U, 62U, dt[0], 2U, sel);
}

static void s4p_stage_str12(UINT8 slot, UINT8 x, const char *s, UINT8 x_limit)
{
	UINT8 i;
	for (i = 0U; i < 46U && s[i]; i++) wbuf[i] = (UINT8)s[i];
	wbuf[i] = 0U;
	s4_wide_text12(slot, x, wbuf, x_limit);
}

static void s4p_stage_header(const char *s)
{
	UINT8 i, tx;
	UINT16 tw;
	for (i = 0U; i < 46U && s[i]; i++) wbuf[i] = (UINT8)s[i];
	wbuf[i] = 0U;
	tw = s4_text12_width(wbuf);
	tx = (tw < 108U) ? (UINT8)(64U - (UINT8)(tw >> 1)) : 10U;
	s4_wide_text12(0U, tx, wbuf, 118U);
}

static void s4p_clock_editor(void)
{
	UINT8 dt[7];
	UINT8 pos = 0U, prev_pos, keys, maxd, i;

	s4_wide_begin(6U);
	s4p_stage_header(ZHS_CLK_TITLE);
	s4_wide_colors(4U, 2U, 2U);
	s4p_stage_str12(4U, 16U, ZHS_CLK_HINT1, 124U);
	s4p_stage_str12(5U, 28U, ZHS_BTN_SAVE,   66U);
	s4p_stage_str12(5U, 80U, ZHS_BTN_CANCEL, 123U);
	s4_sub_commit(4U, 0U, 0U, 16U, 68U, S4_BAR_CLOCK, 1U, 11U);

	s4p_read_rtc(dt);

	/* Draw static separators once (marks s4_panel_mode dirty so exit cleans y=39..74!) */
	s4p_text12(59U, 40U, "-", 3U, 124U);
	s4p_text12(80U, 40U, "-", 3U, 124U);
	s4p_text12(52U, 62U, ":", 3U, 124U);
	s4p_text12(72U, 62U, ":", 3U, 124U);
	for (i = 0U; i < 6U; i++)
		s4p_draw_clk_idx(i, dt, (UINT8)(i == pos));

	pad_take();

	while (1)
	{
		wait_vbl_done();
		keys = pad_menu();
		if (!keys) continue;

		if (keys & J_B) break;
		if (keys & J_A)
		{
			s4p_write_rtc(dt);
			break;
		}
		if (keys & J_LEFT)
		{
			prev_pos = pos;
			pos = pos ? (UINT8)(pos - 1U) : 5U;
			s4p_draw_clk_idx(prev_pos, dt, 0U);
			s4p_draw_clk_idx(pos, dt, 1U);
		}
		else if (keys & J_RIGHT)
		{
			prev_pos = pos;
			pos = (pos < 5U) ? (UINT8)(pos + 1U) : 0U;
			s4p_draw_clk_idx(prev_pos, dt, 0U);
			s4p_draw_clk_idx(pos, dt, 1U);
		}
		else if (keys & (J_UP | J_DOWN))
		{
			UINT8 inc = (keys & J_UP) ? 1U : 0U;
			UINT8 old_day = dt[3];
			if (pos == 0U)
			{
				dt[6] = inc ? ((dt[6] >= 99U) ? 0U : (UINT8)(dt[6] + 1U))
				            : (dt[6] ? (UINT8)(dt[6] - 1U) : 99U);
			}
			else if (pos == 1U)
			{
				dt[5] = inc ? ((dt[5] >= 12U) ? 1U : (UINT8)(dt[5] + 1U))
				            : ((dt[5] <= 1U) ? 12U : (UINT8)(dt[5] - 1U));
			}
			else if (pos == 2U)
			{
				maxd = s4p_days_in_month(dt[6], dt[5]);
				dt[3] = inc ? ((dt[3] >= maxd) ? 1U : (UINT8)(dt[3] + 1U))
				            : ((dt[3] <= 1U) ? maxd : (UINT8)(dt[3] - 1U));
			}
			else if (pos == 3U)
			{
				dt[2] = inc ? ((dt[2] >= 23U) ? 0U : (UINT8)(dt[2] + 1U))
				            : (dt[2] ? (UINT8)(dt[2] - 1U) : 23U);
			}
			else if (pos == 4U)
			{
				dt[1] = inc ? ((dt[1] >= 59U) ? 0U : (UINT8)(dt[1] + 1U))
				            : (dt[1] ? (UINT8)(dt[1] - 1U) : 59U);
			}
			else
			{
				dt[0] = inc ? ((dt[0] >= 59U) ? 0U : (UINT8)(dt[0] + 1U))
				            : (dt[0] ? (UINT8)(dt[0] - 1U) : 59U);
			}
			maxd = s4p_days_in_month(dt[6], dt[5]);
			if (dt[3] > maxd) dt[3] = maxd;
			s4p_draw_clk_idx(pos, dt, 1U);
			if (pos != 2U && dt[3] != old_day)
				s4p_draw_clk_idx(2U, dt, 0U);
		}
	}
}

/* 5-Row System Version Info Card (Default Theme):
     Row 1 (y=28): 硬件固件: FW5
     Row 2 (y=43): 内核版本: v1.06c
     Row 3 (y=58): 界面主题: 默认主题
     Row 4 (y=73): 系统字库: Fusion12
     Row 5 (y=88): 存储速率: 高速模式 / 兼容半速
     Rule  (y=104) + [A][B] 返回设置 (y=109..120) */
static void s4p_about_card(void)
{
	UINT8 fw, wkd, keys;
	char fw_s[12];
	UINT8 p = 0U;

	fw = s4p_fw_ver();
	hw_set_page(A000Address_RTC);
	wkd = *((volatile UINT8 *)(Base_RTCbuffer + 0xC)) & 0x07U;
	hw_set_page(A000Address_TF);

	fw_s[p++] = 'F';
	fw_s[p++] = 'W';
	if (fw >= 10U) fw_s[p++] = (char)('0' + (UINT8)(fw / 10U));
	fw_s[p++] = (char)('0' + (UINT8)(fw % 10U));
	if (fw_mod[0] && fw_mod[0] < 10U && fw_mod[1] < 10U)
	{
		fw_s[p++] = '-';
		fw_s[p++] = 'M';
		fw_s[p++] = (char)('0' + fw_mod[0]);
		fw_s[p++] = '.';
		fw_s[p++] = (char)('0' + fw_mod[1]);
	}
	else if (sgb_auto)
	{
		fw_s[p++] = '-';
		fw_s[p++] = 'M';
		fw_s[p++] = 'O';
		fw_s[p++] = 'D';
	}
	fw_s[p] = 0;

	s4_wide_begin(7U);
	s4p_stage_header(ZHS_ABT_TITLE);
	s4p_stage_str12(1U, 12U, ZHS_ABT_HW, 124U);
	s4p_stage_str12(1U, 72U, fw_s, 124U);
	s4p_stage_str12(2U, 12U, ZHS_ABT_KRN, 124U);
	s4p_stage_str12(3U, 12U, ZHS_ABT_THEME, 124U);
	s4p_stage_str12(4U, 12U, ZHS_ABT_FONT, 124U);
	s4p_stage_str12(5U, 12U, (wkd == 7U) ? ZHS_ABT_SD_HALF : ZHS_ABT_SD_FULL, 124U);
	s4p_stage_str12(6U, 44U, ZHS_BTN_RET_SET, 124U);
	s4_sub_commit(0x85U, 0U, 0U, 18U, 30U, S4_BAR_SET, 11U, 11U);

	pad_take();
	while (1)
	{
		wait_vbl_done();
		keys = pad_take();
		if (keys & (J_A | J_B | J_SELECT | J_START)) break;
	}
}

/* ============================================================================
   Tab 2: Settings Main Loop (8 Visible Rows inside Left Main Window)
   ========================================================================== */

static UINT8 s4p_get_autosave(void)
{
	UINT8 v;
	HW_BANK = SAVE_info_sram_bank;
	hw_set_page(A000Address_SRAM);
	v = *((volatile UINT8 *)(FlashBase_SRAM + 0x200));
	HW_BANK = 0;
	hw_set_page(A000Address_TF);
	return (v == 1U) ? 1U : 0U;
}

static void s4p_set_autosave(UINT8 v)
{
	HW_BANK = SAVE_info_sram_bank;
	hw_set_page(A000Address_SRAM);
	*((volatile UINT8 *)(FlashBase_SRAM + 0x200)) = v;
	HW_BANK = 0;
	hw_set_page(A000Address_TF);
	cfg_autosave_set(v);
}

static void s4p_stage_set_row(UINT8 slot, UINT8 item_idx, const UINT8 *rtc_dt, UINT8 fw_ver)
{
	static const char * const labels[S4_SET_COUNT] = {
		ZHS_SET_CLOCK,
		ZHS_SET_AUTOSAVE,
		ZHS_SET_CLEAN,
		ZHS_SET_FLAUNCH,
		ZHS_SET_FGAME,
		ZHS_SET_PLAYS,
		ZHS_SET_DAILY,
		ZHS_SET_RTCSD,
		ZHS_SET_SKIPBOOT,
		ZHS_SET_SGB,
		ZHS_SET_ABOUT,
	};

	UINT8 vcol = 2U;
	char vbuf[24];
	const char *vptr = vbuf;
	UINT8 i, n;
	UINT16 vw;
	UINT8 vx;

	fw_ver;
	s4p_stage_str12(slot, 12U, labels[item_idx], 64U);

	if (item_idx == SET_R_CLOCK)
	{
		s4p_put2(vbuf, rtc_dt[5]);
		vbuf[2] = '-';
		s4p_put2(vbuf + 3, rtc_dt[3]);
		vbuf[5] = ' ';
		s4p_put2(vbuf + 6, rtc_dt[2]);
		vbuf[8] = ':';
		s4p_put2(vbuf + 9, rtc_dt[1]);
		vbuf[11] = 0;
		s4_wide_colors(slot, 3U, 3U);
		for (i = 0U; vbuf[i]; i++) wbuf[i] = (UINT8)vbuf[i];
		wbuf[i] = 0U;
		s4_wide_text10(slot, 68U, wbuf, 124U);
		return;
	}
	else if (item_idx == SET_R_AUTOSAVE)
	{
		i = s4p_get_autosave();
		vptr = i ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = i ? 3U : 2U;
	}
	else if (item_idx == SET_R_CLEAN)
	{
		vptr = tags_hide ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = tags_hide ? 3U : 2U;
	}
	else if (item_idx == SET_R_FLAUNCH)
	{
		i = (cfg_flaunch[0] != '#') ? 1U : 0U;
		vptr = i ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = i ? 3U : 2U;
	}
	else if (item_idx == SET_R_FGAME)
	{
		const char *g = cfg_flaunch;
		n = (UINT8)strlen(g);
		for (i = 0U; i < n; i++)
			if (cfg_flaunch[i] == '/') g = cfg_flaunch + i + 1U;
		if (*g == '#') g++;
		if (!*g)
		{
			vptr = (cfg_flaunch[0] == '#') ? ZHS_VAL_UNSET : ZHS_VAL_AUTO_ROM;
			vcol = 2U;
		}
		else
		{
			for (i = 0U; i < 22U && g[i] && g[i] != '.'; i++) vbuf[i] = g[i];
			vbuf[i] = 0;
			vcol = 3U;
		}
	}
	else if (item_idx == SET_R_PLAYS)
	{
		i = plays_sort_on();
		vptr = i ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = i ? 3U : 2U;
	}
	else if (item_idx == SET_R_DAILY)
	{
		vptr = cfg_daily ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = cfg_daily ? 3U : 2U;
	}
	else if (item_idx == SET_R_RTCSD)
	{
		vptr = cfg_rtcsd ? ZHS_VAL_ON : ZHS_VAL_OFF;
		vcol = cfg_rtcsd ? 3U : 2U;
	}
	else if (item_idx == SET_R_SKIP)
	{
		if (!cfg_skip_ok())
		{
			vptr = ZHS_VAL_LOCKED;
			vcol = 2U;
		}
		else
		{
			i = cfg_bootrom ? 0U : 1U;
			vptr = i ? ZHS_VAL_ON : ZHS_VAL_OFF;
			vcol = i ? 3U : 2U;
		}
	}
	else if (item_idx == SET_R_SGB)
	{
		if (sgb_auto)
		{
			vptr = ZHS_VAL_AUTO;
			vcol = 3U;
		}
		else
		{
			i = sgb_record();
			vptr = i ? ZHS_VAL_ON : ZHS_VAL_OFF;
			vcol = i ? 3U : 2U;
		}
	}
	else
	{
		memcpy(vbuf, "v1.06c", 7U);
		vcol = 2U;
	}

	s4_wide_colors(slot, 3U, vcol);
	for (i = 0U; i < 46U && vptr[i]; i++) wbuf[i] = (UINT8)vptr[i];
	wbuf[i] = 0U;
	vw = s4_text12_width(wbuf);
	vx = (vw <= 58U) ? (UINT8)(123U - (UINT8)vw) : 65U;
	s4_wide_text12(slot, vx, wbuf, 124U);
}

static void s4p_draw_set_row(UINT8 item_idx, UINT8 screen_row, const UINT8 *rtc_dt, UINT8 fw_ver)
{
	s4_wide_begin(1U);
	s4p_stage_set_row(0U, item_idx, rtc_dt, fw_ver);
	s4_wide_blast_single(0U, s4_row_y(screen_row));
}

static void s4p_draw_set_window(UINT8 top, UINT8 sel, const UINT8 *rtc_dt, UINT8 fw_ver)
{
	UINT8 r;
	s4_wide_begin(8U);
	for (r = 0U; r < 8U; r++)
	{
		if ((UINT8)(top + r) < S4_SET_COUNT)
			s4p_stage_set_row(r, (UINT8)(top + r), rtc_dt, fw_ver);
	}
	s4_wide_commit_8rows(2U, S4_BAR_SET, (UINT8)(sel - top), (UINT16)(sel + 1U), S4_SET_COUNT);
}

UINT8 s4_settings_tab(UINT8 start_row) __banked
{
	UINT8 sel = (start_row < S4_SET_COUNT) ? start_row : 0U;
	UINT8 top = (sel >= 8U) ? (UINT8)(sel - 7U) : 0U;
	UINT8 rtc_dt[7];
	UINT8 last_min, fw_ver, keys, n;
	UINT8 orig_tags = tags_hide;
	UINT8 orig_plays = plays_sort_on();

	fw_ver = s4p_fw_ver();
	s4p_read_rtc(rtc_dt);
	last_min = rtc_dt[1];

	s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
	pad_take();

	while (1)
	{
		wait_vbl_done();

		if (((UINT8)sys_time & 0x1FU) == 0U && top == 0U)
		{
			s4p_read_rtc(rtc_dt);
			if (rtc_dt[1] != last_min)
			{
				last_min = rtc_dt[1];
				s4p_draw_set_row(0U, 0U, rtc_dt, fw_ver);
			}
		}

		keys = pad_menu();
		if (!keys) continue;

		if (keys & (J_SELECT | J_B | J_START))
		{
			cfg_flush();
			return (tags_hide != orig_tags || plays_sort_on() != orig_plays) ? 1U : 0U;
		}

		if (keys & J_UP)
		{
			sel = sel ? (UINT8)(sel - 1U) : (UINT8)(S4_SET_COUNT - 1U);
			if (sel < top)
			{
				top = sel;
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
			else if ((UINT8)(sel - top) >= 8U)
			{
				top = (UINT8)(S4_SET_COUNT - 8U);
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
			else
			{
				s4_set_cursor((UINT8)(sel - top));
				s4_update_bottom_count((UINT16)(sel + 1U), S4_SET_COUNT);
			}
		}
		else if (keys & J_DOWN)
		{
			sel = ((UINT8)(sel + 1U) < S4_SET_COUNT) ? (UINT8)(sel + 1U) : 0U;
			if (sel < top)
			{
				top = 0U;
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
			else if ((UINT8)(sel - top) >= 8U)
			{
				top = (UINT8)(sel - 7U);
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
			else
			{
				s4_set_cursor((UINT8)(sel - top));
				s4_update_bottom_count((UINT16)(sel + 1U), S4_SET_COUNT);
			}
		}
		else if (keys & J_LEFT)
		{
			if (sel > 0U)
			{
				UINT8 old_top = top;
				sel = (sel >= 8U) ? (UINT8)(sel - 8U) : 0U;
				if (sel < top) top = sel;
				if (top != old_top)
				{
					s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
				}
				else
				{
					s4_set_cursor((UINT8)(sel - top));
					s4_update_bottom_count((UINT16)(sel + 1U), S4_SET_COUNT);
				}
			}
		}
		else if (keys & J_RIGHT)
		{
			if ((UINT8)(sel + 1U) < S4_SET_COUNT)
			{
				UINT8 old_top = top;
				sel = ((UINT8)(sel + 8U) < S4_SET_COUNT) ? (UINT8)(sel + 8U) : (UINT8)(S4_SET_COUNT - 1U);
				if ((UINT8)(sel - top) >= 8U) top = (UINT8)(sel - 7U);
				if (top != old_top)
				{
					s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
				}
				else
				{
					s4_set_cursor((UINT8)(sel - top));
					s4_update_bottom_count((UINT16)(sel + 1U), S4_SET_COUNT);
				}
			}
		}
		else if (keys & J_A)
		{
			if (sel == SET_R_CLOCK)
			{
				s4p_clock_editor();
				s4p_read_rtc(rtc_dt);
				last_min = rtc_dt[1];
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
			else if (sel == SET_R_AUTOSAVE)
			{
				s4p_set_autosave(s4p_get_autosave() ^ 1U);
				s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
			}
			else if (sel == SET_R_CLEAN)
			{
				tags_hide ^= 1U;
				cfg_changed(CFG_OTHER);
				s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
			}
			else if (sel == SET_R_FLAUNCH)
			{
				n = (UINT8)strlen(cfg_flaunch);
				if (cfg_flaunch[0] == '#')
				{
					memmove(cfg_flaunch, cfg_flaunch + 1, n);
					cfg_changed(CFG_OTHER);
					{
						UINT8 s1[20], s2[20], i;
						for (i = 0U; ZHS_FLAUNCH_TIP1[i]; i++) s1[i] = (UINT8)ZHS_FLAUNCH_TIP1[i];
						s1[i] = 0U;
						for (i = 0U; ZHS_FLAUNCH_TIP2[i]; i++) s2[i] = (UINT8)ZHS_FLAUNCH_TIP2[i];
						s2[i] = 0U;
						s4_card_alert_a(s1, s2);
					}
					s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
				}
				else if (n < FLAUNCH_MAX)
				{
					memmove(cfg_flaunch + 1, cfg_flaunch, (UINT16)(n + 1U));
					cfg_flaunch[0] = '#';
					cfg_changed(CFG_OTHER);
					s4p_draw_set_row(SET_R_FLAUNCH, (UINT8)(SET_R_FLAUNCH - top), rtc_dt, fw_ver);
					if (SET_R_FGAME >= top && (UINT8)(SET_R_FGAME - top) < 8U)
						s4p_draw_set_row(SET_R_FGAME, (UINT8)(SET_R_FGAME - top), rtc_dt, fw_ver);
				}
			}
			else if (sel == SET_R_FGAME)
			{
				pick_rom = 1U;
				cfg_flush();
				return 2U;
			}
			else if (sel == SET_R_PLAYS)
			{
				plays_sort_set(plays_sort_on() ? 0U : 1U);
				s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
			}
			else if (sel == SET_R_DAILY)
			{
				cfg_daily ^= 1U;
				cfg_changed(CFG_OTHER);
				s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
			}
			else if (sel == SET_R_RTCSD)
			{
				cfg_rtcsd ^= 1U;
				cfg_changed(CFG_OTHER);
				s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
			}
			else if (sel == SET_R_SKIP)
			{
				if (cfg_skip_ok())
				{
					cfg_bootrom ^= 1U;
					cfg_changed(CFG_BOOTROM);
					s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
				}
			}
			else if (sel == SET_R_SGB)
			{
				if (!sgb_auto)
				{
					cfg_changed(CFG_SGB);
					s4p_draw_set_row(sel, (UINT8)(sel - top), rtc_dt, fw_ver);
				}
			}
			else if (sel == SET_R_ABOUT)
			{
				s4p_about_card();
				s4p_draw_set_window(top, sel, rtc_dt, fw_ver);
			}
		}
	}
}
