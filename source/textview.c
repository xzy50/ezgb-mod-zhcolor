/* ============================================================================
   textview.c  -  mod: a read-only viewer for text files (GBK + ASCII in zh)
   ========================================================================== */

#include <gb/gb.h>
#include <gb/drawing.h>
#include <string.h>

#include "ezgb_hw.h"
#include "main.h"
#include "ff.h"
#include "UI.h"
#include "Bank_fun.h"
#include "list12.h"
#include "font12.h"
#include "textview.h"
#include "ezcfg.h"

#ifdef LANG_ZH
#include "ui_zh.h"
#endif

#ifdef LANG_ZH
#pragma bank 30
#else
#include "modbank3.h"
#endif

extern UINT8 SD_buffer[0x200];
extern FIL gfil;
extern TCHAR currentpath[];
extern TCHAR currentpath_temp[];

#define SIZE_MAX_TV	65024U
#define MARKS_MAX	255U
#define COLS_MAX	42U

static UINT16 size;
static UINT16 loaded;
static UINT16 marks[MARKS_MAX + 1U];
static UINT8 marked;

static UINT8 up(UINT8 c)
{
	if((c >= 'a') && (c <= 'z')) return (UINT8)(c - 0x20U);
	return c;
}

static UINT8 is_text(const char *nm)
{
	UINT8 n = (UINT8)strlen(nm);
	const char *e;

	if(n < 4U) return 0U;
	e = nm + n - 3U;
	if((e[0] == '.') && (up((UINT8)e[1]) == 'M') && (up((UINT8)e[2]) == 'D')) return 1U;
	if(n < 5U) return 0U;
	e--;
	if(e[0] != '.') return 0U;
	if((up((UINT8)e[1]) == 'T') && (up((UINT8)e[2]) == 'X') && (up((UINT8)e[3]) == 'T')) return 1U;
	if((up((UINT8)e[1]) == 'I') && (up((UINT8)e[2]) == 'N') && (up((UINT8)e[3]) == 'I')) return 1U;
	if((up((UINT8)e[1]) == 'C') && (up((UINT8)e[2]) == 'F') && (up((UINT8)e[3]) == 'G')) return 1U;
	return 0U;
}

static UINT8 raw_byte(UINT16 pos)
{
	UINT16 base = pos & 0xFE00U;
	UINT16 got;

	if(base != loaded)
	{
		hw_set_page(A000Address_TF);
		f_lseek_bank(&gfil, (DWORD)base);
		memset(SD_buffer, 0, 0x200U);
		f_read_bank(&gfil, SD_buffer, 0x200U, &got);
		loaded = base;
	}
	return SD_buffer[pos & 0x1FFU];
}

#ifdef LANG_ZH

/* GBK + ASCII line wrapper fitting inside Left Main Window x=8..124 (116px) */
static UINT16 row(UINT16 pos, UINT8 *s)
{
	UINT8 out = 0U;
	UINT8 px = 0U;
	UINT8 c1, c2;
	UINT16 p = pos;

	while (p < size && out + 2U < COLS_MAX)
	{
		c1 = raw_byte(p);
		if (c1 == '\r') { p++; continue; }
		if (c1 == '\n') { p++; break; }
		if (c1 == '\t') c1 = ' ';

		if (c1 >= 0x81U && (UINT16)(p + 1U) < size)
		{
			if ((UINT8)(px + 12U) > 116U) break;
			c2 = raw_byte((UINT16)(p + 1U));
			s[out++] = c1;
			s[out++] = c2;
			px = (UINT8)(px + 12U);
			p += 2U;
		}
		else
		{
			if ((UINT8)(px + 6U) > 116U) break;
			if (c1 < 0x20U || c1 > 0x7EU) c1 = '?';
			s[out++] = c1;
			px = (UINT8)(px + 6U);
			p++;
		}
	}
	s[out] = 0U;
	return p;
}

#else

static UINT8 at(UINT16 pos)
{
	UINT8 c = raw_byte(pos);
	if(c == '\r') return 0U;
	if(c == '\t') return ' ';
	if(c == '\n') return c;
	if((c < 0x20U) || (c > 0x7EU)) return '?';
	return c;
}

static UINT16 row(UINT16 pos, UINT8 *s)
{
	UINT8 n = 0U;
	UINT8 fits;
	UINT8 cut;
	UINT8 c;
	UINT16 p = pos;
	UINT16 after = 0U;
	UINT16 ends[COLS_MAX + 1U];

	while((p < size) && (n < COLS_MAX))
	{
		c = at(p);
		p++;
		if(c == '\n')
		{
			after = p;
			break;
		}
		if(c == 0U) continue;
		s[n] = c;
		ends[n] = p;
		n++;
	}
	s[n] = 0U;
	if(n == 0U) return p;
	fits = ui_font ? font12_fit(s, 0U) : ((n > 20U) ? 20U : n);
	if(fits >= n) return after ? after : p;
	if(fits == 0U) fits = 1U;
	cut = fits;
	while((cut > 1U) && (s[cut] != ' ') && (s[cut - 1U] != ' ')) cut--;
	if(cut <= 1U) cut = fits;
	s[cut] = 0U;
	p = ends[cut - 1U];
	while((p < size) && (at(p) == ' ')) p++;
	return p;
}

#endif

static UINT16 row_pos(UINT16 n)
{
	UINT8 s[COLS_MAX + 1U];
	UINT8 m = (UINT8)(n >> 3);
	UINT8 i;
	UINT16 pos;

	while(marked < m)
	{
		pos = marks[marked];
		for(i = 0U; i < 8U; i++) pos = row(pos, s);
		marked++;
		marks[marked] = pos;
	}
	pos = marks[m];
	for(i = (UINT8)(n & 7U); i; i--) pos = row(pos, s);
	return pos;
}

static UINT8 rows_now(void)
{
#ifdef LANG_ZH
	return 8U;
#else
	return ui_font ? 9U : 15U;
#endif
}

#ifndef LANG_ZH
static UINT16 draw_row(UINT8 r, UINT16 pos)
{
	UINT8 s[COLS_MAX + 1U];
	UINT8 n;

	s[0] = 0U;
	if(pos < size) pos = row(pos, s);
	color(BLACK, WHITE, SOLID);
	if(ui_font)
	{
		font12_draw(s, 0U, (UINT8)(16U + r * 12U), F12_NORMAL);
		return pos;
	}
	n = (UINT8)strlen((char *)s);
	if(n > 20U) n = 20U;
	memset(s + n, ' ', (UINT8)(20U - n));
	s[20] = 0U;
	Draw_Text(s, 20U, 0U, (UINT8)(2U + r));
	return pos;
}
#endif

static UINT16 page(UINT16 pos, UINT16 top_line)
{
	UINT8 r;
	UINT8 rows = rows_now();

#ifdef LANG_ZH
	UINT8 s[COLS_MAX + 1U];
	s4_wide_begin(8U);
	for (r = 0U; (r < rows) && (pos < size); r++)
	{
		s[0] = 0U;
		pos = row(pos, s);
		if (s[0]) s4_wide_text12(r, 8U, s, 124U);
	}
	s4_wide_commit_8rows(0U, S4_BAR_DOC, 0xFFU, (UINT16)(top_line + 1U), (UINT16)((size >> 5) + 1U));
	return pos;
#else
	(void)top_line;
	color(BLACK, WHITE, SOLID);
	DrawGB(3);
	for(r = 0U; (r < rows) && (pos < size); r++) pos = draw_row(r, pos);
	return pos;
#endif
}

#ifndef LANG_ZH
void vram_copy_line(UINT8 *dst, UINT8 *src);

static UINT8 *line_at(UINT8 y)
{
	return (UINT8 *)(UINT16)(0x8100U + (UINT16)(y >> 3) * 0x140U + (UINT16)((y & 7U) << 1));
}

static void rows_move(UINT8 up_dir)
{
	UINT8 h = ui_font ? 12U : 8U;
	UINT8 y0 = 16U;
	UINT8 y;
	UINT8 end = (UINT8)(y0 + rows_now() * h);

	if(up_dir)
	{
		for(y = y0; y < (UINT8)(end - h); y++) vram_copy_line(line_at(y), line_at((UINT8)(y + h)));
	}
	else
	{
		for(y = (UINT8)(end - 1U); y >= (UINT8)(y0 + h); y--) vram_copy_line(line_at(y), line_at((UINT8)(y - h)));
	}
}
#endif

UINT8 text_view(const char *name) __banked
{
	UINT16 top = 0U;
	UINT16 was = 0xFFFFU;
	UINT8 rows = rows_now();
	UINT8 keys;
	UINT16 next;
	UINT16 n;
	UINT8 font = ui_font;

	if(!is_text(name)) return 0U;
	n = (UINT16)strlen(currentpath) + (UINT16)strlen(name) + 2U;
	if(n > MAX_path_len) return 0U;
	strcpy(currentpath_temp, currentpath);
	if(currentpath[1]) strcat(currentpath_temp, "/");
	strcat(currentpath_temp, name);
	hw_set_page(A000Address_TF);
	if(f_open_bank(&gfil, currentpath_temp, FA_READ) != FR_OK) return 0U;
	size = (f_size(&gfil) > (DWORD)SIZE_MAX_TV) ? SIZE_MAX_TV : (UINT16)f_size(&gfil);
	loaded = 0xFFFFU;
#ifndef LANG_ZH
	if(ui_font) ui_font = 3U;
#endif

	while(joypad()) wait_vbl_done();
	pad_take();
	marks[0] = 0U;
	marked = 0U;
	next = 0U;
	while(1)
	{
		if(top != was)
		{
			next = page(row_pos(top), top);
			was = top;
		}
		do
		{
			wait_vbl_done();
			keys = pad_menu();
		} while(!(keys & (J_A | J_B | J_UP | J_DOWN | J_LEFT | J_RIGHT | J_START)));
		if(keys & (J_B | J_START)) break;
		if(keys & J_UP)
		{
			if(top)
			{
				top--;
#ifndef LANG_ZH
				was = top;
				rows_move(0U);
				draw_row(0U, row_pos(top));
				next = row_pos((UINT16)(top + rows));
#endif
			}
		}
		else if(keys & J_DOWN)
		{
			if((next < size) && (top + rows < 2040U))
			{
				top++;
#ifndef LANG_ZH
				was = top;
				rows_move(1U);
				next = draw_row((UINT8)(rows - 1U), next);
#endif
			}
		}
		else if(keys & J_LEFT) top = (top > (UINT16)(rows - 1U)) ? (UINT16)(top - (rows - 1U)) : 0U;
		else if((next < size) && (top + rows + rows < 2040U)) top += (UINT16)(rows - 1U);
	}
	while(joypad()) wait_vbl_done();
	ui_font = font;
	hw_set_page(A000Address_TF);
	f_close_bank(&gfil);
	return 1U;
}
