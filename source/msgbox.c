/* ============================================================================
   msgbox.c  -  mod: the small status box
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>
#include <string.h>

#include "ezgb_hw.h"
#include "main.h"
#include "list12.h"
#include "font12.h"

#ifdef LANG_ZH
#include "ui_zh.h"
#include "zh_str.h"
#include "s4_pages.h"
#endif

#include "modbank2.h"

#ifndef LANG_ZH
static void msg_draw(const UINT8 *s, UINT8 n)
{
	UINT8 w;

	if(ui_font)
	{
		w = font12_end(s, 0U);
		font12_field(s, (UINT8)(80U - (w >> 1)), 64U, F12_NORMAL, 122U);
		return;
	}
	Draw_Text(s, n, (UINT8)((20U - n) >> 1), 8U);
}
#endif

void msg_box(const UINT8 *text) __banked
{
#ifdef LANG_ZH
	UINT8 s[24];
	UINT8 n = (UINT8)strlen((const char *)text);
	if (n > 22U) n = 22U;
	while (n && (text[n - 1U] == ' ')) n--;
	memcpy(s, text, n);
	s[n] = 0U;
	s4_card_toast(s, NULL);
#else
	UINT8 s[20];
	UINT8 n = (UINT8)strlen((const char *)text);
	UINT8 y0;
	UINT8 y1;

	if(n > 19U) n = 19U;
	while(n && (text[n - 1U] == ' ')) n--;
	memcpy(s, text, n);
	s[n] = 0U;
	y0 = ui_font ? 52U : 54U;
	y1 = ui_font ? 87U : 81U;
	color(WHITE, WHITE, SOLID);
	box(33, y0, 126, y1, M_FILL);
	color(BLACK, WHITE, SOLID);
	box(33, y0, 126, y1, M_NOFILL);
	box(34, (UINT8)(y0 + 1U), 125, (UINT8)(y1 - 1U), M_NOFILL);
	box(36, (UINT8)(y0 + 3U), 123, (UINT8)(y1 - 3U), M_NOFILL);
	msg_draw(s, n);
#endif
}

void msg_text(const UINT8 *text) __banked
{
#ifdef LANG_ZH
	msg_box(text);
#else
	UINT8 s[20];
	UINT8 n = (UINT8)strlen((const char *)text);

	if(n > 19U) n = 19U;
	while(n && (text[n - 1U] == ' ')) n--;
	memcpy(s, text, n);
	s[n] = 0U;
	color(WHITE, WHITE, SOLID);
	box(38, 64, 121, ui_font ? 75U : 71U, M_FILL);
	color(BLACK, WHITE, SOLID);
	msg_draw(s, n);
#endif
}

void popup_rules_clear(UINT8 row, UINT8 y1) __banked
{
	UINT8 yr = (UINT8)(row << 3);

#ifndef LANG_ZH
	if(ui_font) yr -= 3U;
	else
#endif
	yr -= 5U;
	color(WHITE, DKGREY, SOLID);
	box(1, yr, 158, (UINT8)(y1 - 1U), M_FILL);
	color(BLACK, DKGREY, SOLID);
}

void battery_box(UINT8 erase) __banked
{
#ifdef LANG_ZH
	UINT8 s1[20], s2[20], btn[10];
	if (erase)
	{
		s4_hide_ab_footer();
		s4_clear_left_panel();
		s4_shell_invalidate();
		return;
	}
	s4_shell_invalidate();
	s4_draw_shell(0U, S4_BAR_SD, 0U, 0U);
	strcpy((char *)s1, ZHS_BAT_DRY1);
	strcpy((char *)s2, ZHS_BAT_DRY2);
	s4_attr_rect(1U, 4U, 14U, 13U, 0U);
	s4_rounded_box(10U, 34U, 117U, 102U, 3U, 0U, 2U);
	s4_text12_col(26U, 44U, s1, 3U, 114U);
	s4_text12_col(26U, 62U, s2, 2U, 114U);
	s4_hline(14U, 113U, 80U, 2U);
	s4_draw_ab_pills_at(44U, 0U, 86U);
	strcpy((char *)btn, ZHS_BTN_CONT);
	s4_text12_col(56U, 84U, btn, 3U, 114U);
#else
	UINT8 s[13];

	color(WHITE, WHITE, SOLID);
	box(25, 46, 134, 89, M_FILL);
	color(BLACK, WHITE, SOLID);
	if(erase) return;
	box(25, 46, 134, 89, M_NOFILL);
	box(26, 47, 133, 88, M_NOFILL);
	box(28, 49, 131, 86, M_NOFILL);
	memcpy(s, "Battery dry!", 13U);
	Draw_Text(s, 12U, 4U, 7U);
	memcpy(s, "[A] ok", 7U);
	Draw_Text(s, 6U, 7U, 9U);
#endif
}

void popup_rules(UINT8 row, UINT8 y1, UINT8 xv) __banked
{
	UINT8 yr = (UINT8)(row << 3);

#ifndef LANG_ZH
	if(ui_font)
	{
		yr -= 3U;
		xv = 79U;
	}
	else
#endif
	yr -= 5U;
	color(BLACK, WHITE, SOLID);
	line(1, yr, 158, yr);
	line(xv, yr, xv, (UINT8)(y1 - 1U));
	color(BLACK, DKGREY, SOLID);
}

UINT8 pad_take(void);

void flaunch_box(void) __banked
{
#ifdef LANG_ZH
	UINT8 s1[20], s2[20];
	strcpy((char *)s1, ZHS_FLAUNCH_TIP1);
	strcpy((char *)s2, ZHS_FLAUNCH_TIP2);
	s4_card_alert_a(s1, s2);
#else
	UINT8 s[15];

	color(WHITE, WHITE, SOLID);
	box(17, 40, 142, 103, M_FILL);
	color(BLACK, WHITE, SOLID);
	box(17, 40, 142, 103, M_NOFILL);
	box(18, 41, 141, 102, M_NOFILL);
	box(20, 43, 139, 100, M_NOFILL);
	memcpy(s, "Hold START at", 14U);
	Draw_Text(s, 13U, 3U, 6U);
	memcpy(s, "boot to cancel", 15U);
	Draw_Text(s, 14U, 3U, 8U);
	memcpy(s, "[A] ok", 7U);
	Draw_Text(s, 6U, 7U, 10U);
	pad_take();
	while(!(pad_take() & J_A)) wait_vbl_done();
#endif
}

void cut_box(void) __banked
{
#ifdef LANG_ZH
	UINT8 s1[20], s2[20];
	strcpy((char *)s1, ZHS_TOO_MANY1);
	strcpy((char *)s2, ZHS_TOO_MANY2);
	s4_card_toast(s1, s2);
	delay(1200);
	s4_shell_invalidate();
#else
	UINT8 s[18];

	color(WHITE, WHITE, SOLID);
	box(4, 46, 155, 89, M_FILL);
	color(BLACK, WHITE, SOLID);
	box(4, 46, 155, 89, M_NOFILL);
	box(5, 47, 154, 88, M_NOFILL);
	box(7, 49, 152, 86, M_NOFILL);
	memcpy(s, "Too many files.", 16U);
	if(ui_font)
	{
		font12_field(s, (UINT8)(80U - (font12_end(s, 0U) >> 1)), 54U, F12_NORMAL, 150U);
		memcpy(s, "First 416 shown.", 17U);
		font12_field(s, (UINT8)(80U - (font12_end(s, 0U) >> 1)), 69U, F12_NORMAL, 150U);
	}
	else
	{
		Draw_Text(s, 15U, 2U, 7U);
		memcpy(s, "First 416 shown.", 17U);
		Draw_Text(s, 16U, 2U, 9U);
	}
	delay(2000);
#endif
}
