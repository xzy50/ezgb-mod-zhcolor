/* ============================================================================
   rommenu.c  -  mod: hold A (or press START in zh) on a game for its options
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>
#include <string.h>

#include "ezgb_hw.h"
#include "main.h"
#include "ff.h"
#include "UI.h"
#include "Bank_fun.h"
#include "ezcfg.h"
#include "rommenu.h"
#include "savemgr.h"
#include "plays.h"
#include "textview.h"
#include "list12.h"
#include "font12.h"

#ifdef LANG_ZH
#include "ui_zh.h"
#include "zh_str.h"
#endif

#pragma bank 4

extern FM_FILE_FS *pFilename_buffer;
extern TCHAR currentpath[];
extern UINT8 pad_prev;

#define HOLD_FRAMES	30U
#define NAME_COLS	18U
#define NAME_MAX12	26U
#define ITEMS		4U

static UINT8 up(UINT8 c)
{
	if((c >= 'a') && (c <= 'z')) return (UINT8)(c - 0x20U);
	return c;
}

static UINT8 is_rom(const UINT8 *nm)
{
	UINT8 n = (UINT8)strlen((const char *)nm);

	if((n > 3U) && (nm[n - 3U] == '.') && (up(nm[n - 2U]) == 'G') && (up(nm[n - 1U]) == 'B')) return 1U;
	if((n > 4U) && (nm[n - 4U] == '.') && (up(nm[n - 3U]) == 'G') && (up(nm[n - 2U]) == 'B') &&
	   (up(nm[n - 1U]) == 'C')) return 1U;
	return 0U;
}

static UINT8 path_of(const char *name, char *dst, UINT8 lead)
{
	UINT16 n = (UINT16)strlen(currentpath) + (UINT16)strlen(name) + 1U + lead;

	if(n > FLAUNCH_MAX) return 0U;
	dst[0] = '#';
	strcpy(dst + lead, currentpath);
	if(currentpath[1]) strcat(dst, "/");
	strcat(dst, name);
	return 1U;
}

static UINT8 is_flaunch(const char *name)
{
	char p[FLAUNCH_MAX + 1U];

	if(!path_of(name, p, 0U)) return 0U;
	return strcmp(p, cfg_flaunch + ((cfg_flaunch[0] == '#') ? 1U : 0U)) ? 0U : 1U;
}

#ifdef LANG_ZH
static const char *rm_zh_item_label(UINT8 i, const char *name)
{
	if (i == 0U) return ZHS_RM_START;
	if (i == 1U) return ZHS_RM_SAVES;
	if (i == 2U) return star_query((const UINT8 *)name) ? ZHS_RM_UNSTAR : ZHS_RM_STAR;
	return is_flaunch(name) ? ((cfg_flaunch[0] != '#') ? ZHS_RM_FL_ON : ZHS_RM_FL_SET) : ZHS_RM_FL_OFF;
}

static void rm_zh_stage_str(UINT8 slot, UINT8 x, const char *s, UINT8 x_limit)
{
	UINT8 wb[48], i;
	for (i = 0U; i < 46U && s[i]; i++) wb[i] = (UINT8)s[i];
	wb[i] = 0U;
	s4_wide_text12(slot, x, wb, x_limit);
}

static void rm_zh_draw_item(UINT8 i, const char *name)
{
	static const UINT8 item_ys[4] = { 32U, 50U, 68U, 86U };
	s4_wide_begin(1U);
	rm_zh_stage_str(0U, 18U, rm_zh_item_label(i, name), 124U);
	s4_wide_blast_single(0U, item_ys[i]);
}

static void rm_zh_draw_all(UINT8 sel, const char *name)
{
	UINT8 wb[48];
	UINT8 i, cut = 0xFFU, tx;
	UINT16 tw;

	s4_wide_begin(6U);

	for (i = 0U; i < 44U && name[i]; i++)
	{
		if (tags_hide && i >= 2U && name[i - 1U] == ' ' && (name[i] == '(' || name[i] == '['))
		{
			cut = (UINT8)(i - 1U);
			break;
		}
		if (i >= 1U && name[i] == '.') cut = i;
	}
	while (cut != 0xFFU && cut > 1U && name[cut - 1U] == ' ') cut--;
	for (i = 0U; i < 44U && name[i]; i++)
	{
		if (cut != 0xFFU && i >= cut) break;
		wb[i] = (UINT8)name[i];
	}
	wb[i] = 0U;
	tw = s4_text12_width(wb);
	tx = (tw < 108U) ? (UINT8)(64U - (UINT8)(tw >> 1)) : 10U;
	s4_wide_text12(0U, tx, wb, 118U);

	for (i = 0U; i < ITEMS; i++)
		rm_zh_stage_str((UINT8)(1U + i), 18U, rm_zh_item_label(i, name), 124U);

	rm_zh_stage_str(5U, 28U, ZHS_BTN_OK,   66U);
	rm_zh_stage_str(5U, 80U, ZHS_BTN_BACK, 123U);

	s4_sub_commit(4U, 6U, (UINT8)(32U + sel * 18U + 2U), 16U, 68U, S4_BAR_MENU, (UINT16)(sel + 1U), ITEMS);
}
#else
static void item_draw(UINT8 i, UINT8 sel, const char *name)
{
	UINT8 s[20];

	memset(s, ' ', 19U);
	s[19] = 0U;
	s[0] = sel ? '>' : ' ';
	if(i == 0U) memcpy(s + 2, "Start", 5U);
	else if(i == 1U) memcpy(s + 2, "Manage saves", 12U);
	else if(i == 2U) memcpy(s + 2, star_query((const UINT8 *)name) ? "Unstar" : "Star  ", 6U);
	else
	{
		memcpy(s + 2, "Fast launch: ", 13U);
		memcpy(s + 15, is_flaunch(name) ? ((cfg_flaunch[0] != '#') ? "YES" : "OFF") : "NO ", 3U);
	}
	color(BLACK, DKGREY, SOLID);
	Draw_Text(s, 18U, 1U, (UINT8)(7U + i * 2U));
}
#endif

UINT8 rom_menu_ex(UINT16 show_offset, UINT16 file_select, UINT8 instant) __banked
{
	char name[MAX_filename_len];
	char p[FLAUNCH_MAX + 1U];
#ifndef LANG_ZH
	UINT8 s[20];
#endif
	UINT16 n = (UINT16)(show_offset + file_select);
	UINT8 t;
	UINT8 sel = 0U;
	UINT8 keys;
	UINT8 last;

	HW_BANK = Folder_sram_bank + (UINT8)(n / Num_perBank);
	strcpy(name, (const char *)pFilename_buffer[n % Num_perBank].filename);

	if(!is_rom((const UINT8 *)name))
	{
		if(!text_view(name)) return instant ? 1U : 0U;
		color(BLACK, WHITE, SOLID);
#ifndef LANG_ZH
		DrawGB(3);
#endif
		hw_set_page(A000Address_SRAM);
		Show_filename(show_offset, file_select);
		return 1U;
	}

	if(!instant)
	{
		for(t = 0U; t < HOLD_FRAMES; t++)
		{
			wait_vbl_done();
			if(!(joypad() & J_A)) return 0U;
		}
	}

redraw:
#ifdef LANG_ZH
	rm_zh_draw_all(sel, name);
#else
	color(BLACK, DKGREY, SOLID);
	box(0, 16, 159, ui_font ? 139 : 135, M_FILL);
	memcpy(s, "Options", 8U);
	Draw_Text(s, 7U, 1U, 3U);
	mq_start((const UINT8 *)name, 1U, 5U, NAME_COLS, WHITE, BLACK);
	for(t = 0U; t < ITEMS; t++) item_draw(t, (t == sel) ? 1U : 0U, name);
	memcpy(s, "[B]back      [A]ok", 19U);
	Draw_Text(s, 18U, 1U, 15U);
	popup_rules(15U, ui_font ? 139U : 135U, 84U);
#endif

	last = joypad();
	while(1)
	{
		wait_vbl_done();
#ifndef LANG_ZH
		mq_step();
#endif
		keys = joypad();
		if(keys == last) continue;
		last = keys;
		if(keys & (J_B | J_START)) break;
		if(keys & (J_UP | J_DOWN))
		{
#ifndef LANG_ZH
			item_draw(sel, 0U, name);
#endif
			if(keys & J_UP) sel = sel ? (UINT8)(sel - 1U) : (UINT8)(ITEMS - 1U);
			else sel = ((UINT8)(sel + 1U) < ITEMS) ? (UINT8)(sel + 1U) : 0U;
#ifdef LANG_ZH
			s4_set_cursor_xy(6U, (UINT8)(32U + sel * 18U + 2U));
			s4_update_bottom_count((UINT16)(sel + 1U), ITEMS);
#else
			item_draw(sel, 1U, name);
#endif
		}
		else if(keys & J_A)
		{
			if(sel == 0U)
			{
				while(joypad()) wait_vbl_done();
#ifdef LANG_ZH
				if (!instant)
				{
					hw_set_page(A000Address_SRAM);
					Show_filename(show_offset, file_select);
				}
				HW_BANK = Folder_sram_bank + (UINT8)(n / Num_perBank);
				return instant ? 3U : 0U;
#else
				color(BLACK, WHITE, SOLID);
				DrawGB(3);
				hw_set_page(A000Address_SRAM);
				Show_filename(show_offset, file_select);
				HW_BANK = Folder_sram_bank + (UINT8)(n / Num_perBank);
				return instant ? 3U : 0U;
#endif
			}
			if(sel == 2U)
			{
				star_toggle((const UINT8 *)name);
				follow_set((const UINT8 *)name);
				while(joypad()) wait_vbl_done();
#ifdef LANG_ZH
				/* keep [A]/[B] synced until list_zh_show commits! */
#else
				color(BLACK, WHITE, SOLID);
#endif
				return 2U;
			}
			if(sel == 1U)
			{
				save_manager(name);
#ifndef LANG_ZH
				color(BLACK, WHITE, SOLID);
				DrawGB(3);
				hw_set_page(A000Address_SRAM);
				Show_filename(show_offset, file_select);
#endif
				goto redraw;
			}
			if(is_flaunch(name))
			{
				cfg_flaunch[0] = '#';
				cfg_flaunch[1] = 0;
			}
			else
			{
				if(!path_of(name, p, (cfg_flaunch[0] == '#') ? 1U : 0U)) continue;
				strcpy(cfg_flaunch, p);
			}
			cfg_changed(CFG_OTHER);
			cfg_flush();
#ifdef LANG_ZH
			rm_zh_draw_item(3U, name);
#else
			item_draw(3U, 1U, name);
#endif
		}
	}
	while(joypad() & (J_B | J_START)) wait_vbl_done();
#ifdef LANG_ZH
	/* keep [A]/[B] synced until list_zh_show commits! */
#else
	color(BLACK, WHITE, SOLID);
	DrawGB(3);
#endif
	hw_set_page(A000Address_SRAM);
	Show_filename(show_offset, file_select);
	return 1U;
}

UINT8 rom_menu(UINT16 show_offset, UINT16 file_select) __banked
{
	return rom_menu_ex(show_offset, file_select, 0U);
}
