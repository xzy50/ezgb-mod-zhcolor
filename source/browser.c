/* ============================================================================
   browser.c  -  mod: high-speed directory scanner & global sorter (bank 8)
   ========================================================================== */

#include <gb/gb.h>
#include <string.h>
#include <gb/drawing.h>

#include "ezgb_hw.h"
#include "main.h"
#include "ff.h"
#include "plays.h"
#ifdef LANG_ZH
#include "SD_operate.h"
#include "ui_zh.h"
#endif

#pragma bank 8

extern FILINFO fileinfo;
extern DIR dir;
extern TCHAR currentpath[];
extern FM_FILE_FS *pFilename_buffer;
extern UINT16 game_folder_total;
extern UINT8 Read_file_end;
extern UINT8 readdir_fail;
extern UINT8 readdir_stage;

#ifdef LANG_ZH
extern FATFS EZcardFs;
extern WCHAR LfnBuf[];
extern TCHAR lfname_temp[];
extern TCHAR currentpath_temp[];
extern char s4_wram_empty[2];
extern UINT8 nav_dir_already_open;
extern UINT8 cp_u2o_str(const WCHAR *wsrc, UINT8 *dst);
#define STAGE_BANK      25U
#define STAGE_MAX       192U
static UINT8 hide_buf[128];
static UINT8 hide_checked;
static UINT16 sort_n;
static UINT8 copy_len_arg;

static void copy_bytes_fast(void *dst, const void *src) __naked
{
	(void)dst; (void)src;
	__asm
	ld	h, b
	ld	l, c
	ld	a, (_copy_len_arg)
	ld	b, a
	srl	b
	srl	b
	jr	Z, 00002$
00001$:
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	dec	b
	jr	NZ, 00001$
00002$:
	ld	a, (_copy_len_arg)
	and	a, #0x03
	ret	Z
	ld	b, a
00003$:
	ld	a, (hl+)
	ld	(de), a
	inc	de
	dec	b
	jr	NZ, 00003$
	ret
	__endasm;
}
#endif

#define KEY_BANK	31U
#define KEY_LEN		16U
#define LIST_MAX	((UINT16)Num_perBank * (UINT16)(KEY_BANK - Folder_sram_bank))
#define KEYS		((UINT8 *)FlashBase_SRAM)
#define RANKS		((UINT16 *)(FlashBase_SRAM + LIST_MAX * KEY_LEN))

static UINT8 key_a[KEY_LEN];
#ifndef LANG_ZH
static UINT8 key_b[KEY_LEN];
#endif

#define UP_CH(c) (((UINT8)(c) >= 'a' && (UINT8)(c) <= 'z') ? (UINT8)((c) - 0x20U) : (UINT8)(c))

static char *entry_name(void)
{
	return *fileinfo.lfname ? fileinfo.lfname : fileinfo.fname;
}

static UINT8 up(UINT8 c)
{
	return UP_CH(c);
}

static UINT8 same_name(const char *s, const char *t)
{
	while(*t)
	{
		if(UP_CH(*s) != (UINT8)*t) return 0U;
		s++;
		t++;
	}
	return (*s == 0) ? 1U : 0U;
}

static UINT8 hidden_ending_n(const char *fn, UINT8 n)
{
	const char *e;
	UINT8 c3;

	if(n < 4U) return 0U;
	e = fn + n - 4U;
	if(e[0] != '.') return 0U;
	c3 = (UINT8)(e[3] | 0x20U);
	if(c3 == 'c') return 0U; /* Instant fast-pass for .gbc! */
	if(same_name(e + 1, "GBA")) return 1U;
	if(same_name(e + 1, "NDS")) return 1U;
	if(same_name(e + 1, "SAV")) return 1U;
	if(same_name(e + 1, "ESV")) return 1U;
	if(same_name(e + 1, "DAT")) return 1U;
	return 0U;
}

static UINT8 hidden_ending(const char *fn)
{
	return hidden_ending_n(fn, (UINT8)strlen(fn));
}

extern UINT8 SD_buffer[0x200];
extern FIL gfil;
extern FRESULT f_open_bank(FIL *fp, const TCHAR *path, BYTE mode);
extern FRESULT f_read_bank(FIL *fp, void *buff, UINT btr, UINT *br);
extern FRESULT f_close_bank(FIL *fp);

static UINT8 hide_ok;
static char hide_path[11];

static void hide_load(void)
{
	UINT16 br = 0U;
	UINT16 i = 1U;
	UINT16 o = 0U;
	UINT16 at;
	UINT8 c;
	UINT8 n;
	UINT8 f;

	hide_ok = 0U;
	memcpy(hide_path, "/.ezgbhide", 11U);
	hw_set_page(A000Address_TF);
	if(f_open_bank(&gfil, hide_path, FA_READ) != FR_OK) return;
	if(f_read_bank(&gfil, SD_buffer + 1, 0x1FEU, &br) != FR_OK) br = 0U;
	f_close_bank(&gfil);
	if(br > 0x1FEU) br = 0x1FEU;
	br++;

	while(i < br)
	{
		while((i < br) && ((SD_buffer[i] == ' ') || (SD_buffer[i] == '\t'))) i++;
		f = 0x80U;
		if((i < br) && (SD_buffer[i] == '*'))
		{
			f = 0U;
			i++;
		}
		if((i < br) && (SD_buffer[i] == '#')) f = 0xFFU;
		at = o++;
		n = 0U;
		for(; i < br; i++)
		{
			c = SD_buffer[i];
			if(c == '\n')
			{
				i++;
				break;
			}
			if((c == '\r') || (f == 0xFFU) || (n == 127U)) continue;
			if((c >= 'A') && (c <= 'Z')) c += 32U;
			SD_buffer[o++] = c;
			n++;
		}
		while(n && ((SD_buffer[o - 1U] == ' ') || (SD_buffer[o - 1U] == '\t')))
		{
			o--;
			n--;
		}
		if((n == 0U) || (f == 0xFFU)) o = at;
		else SD_buffer[at] = (UINT8)(f | n);
	}
	SD_buffer[o] = 0U;
#ifdef LANG_ZH
	if(o < 127U)
	{
		memcpy(hide_buf, SD_buffer, o + 1U);
		hide_ok = 1U;
	}
	else
	{
		hide_ok = 2U;
	}
#else
	hide_ok = 1U;
#endif
}

static UINT8 low(UINT8 c)
{
	if((c >= 'A') && (c <= 'Z')) return (UINT8)(c + 32U);
	return c;
}

static UINT8 hide_listed_n(const char *fn, UINT8 len)
{
	const UINT8 *t;
	const UINT8 *p;
	UINT8 n;
	UINT8 i;

	if(!hide_ok) return 0U;
#ifdef LANG_ZH
	t = (hide_ok == 1U) ? hide_buf : SD_buffer;
#else
	t = SD_buffer;
#endif
	while(*t)
	{
		n = (UINT8)(*t & 0x7FU);
		if((n <= len) && (!(*t & 0x80U) || (n == len)))
		{
			p = (const UINT8 *)fn + (len - n);
			for(i = 0U; i < n; i++) if(low(p[i]) != t[1U + i]) break;
			if(i == n) return 1U;
		}
		t += 1U + n;
	}
	return 0U;
}

static UINT8 hide_listed(const char *fn)
{
	return hide_listed_n(fn, (UINT8)strlen(fn));
}

static UINT8 lone_scan;

static UINT8 entry_class(void)
{
	char *fn;
	UINT8 is_dir;
	UINT8 n;

	if(!tags_hide && !lone_scan)
	{
		if(fileinfo.fattrib & AM_VOL) return 0U;
		if((fileinfo.fname[0] == '.') && ((fileinfo.fname[1] == 0) ||
		   ((fileinfo.fname[1] == '.') && (fileinfo.fname[2] == 0)))) return 0U;
		return (fileinfo.fattrib & AM_DIR) ? 2U : 1U;
	}
	if(fileinfo.fname[0] == '.') return 0U;
	fn = entry_name();
	if((fn[0] == '.') || (fn[0] == '_')) return 0U;
	if(fileinfo.fattrib & (AM_VOL | AM_HID | AM_SYS)) return 0U;

	is_dir = (fileinfo.fattrib & AM_DIR) ? 1U : 0U;
	if(lone_scan)
	{
		if(is_dir) return 2U;
		n = (UINT8)strlen(fn);
		if((n >= 4U) && same_name(fn + n - 4U, ".DAT")) return 0U;
		if(same_name(fn, "EZGB.CFG") || same_name(fn, "FLAUNCH.CFG")) return 0U;
		return 1U;
	}
	if(hidden_ending(fn)) return 0U;
	if(same_name(fn, "EZGB.CFG")) return 0U;
	if(same_name(fn, "FLAUNCH.CFG")) return 0U;
	if(same_name(fn, "SAVER")) return 0U;
	if(hide_listed(fn)) return 0U;
	return is_dir ? 2U : 1U;
}

static void keys_page(void)
{
	hw_set_page(A000Address_SRAM);
	HW_BANK = KEY_BANK;
}

static UINT8 plays_mode;

#ifdef LANG_ZH
static void copy16_fast(void *dst, const void *src) __naked
{
	(void)dst; (void)src;
	__asm
	ld	h, b
	ld	l, c
	ld	b, #4
00001$:
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	dec	b
	jr	NZ, 00001$
	ret
	__endasm;
}

static UINT8 plays_wram_cnt;

static void plays_cache_init(void)
{
	plays_wram_cnt = 0xFFU;
	if (!plays_mode) return;
	hw_set_page(A000Address_SRAM);
	HW_BANK = SAVE_info_sram_bank;
	if (*((UINT8 *)0xB7F8U) == 'P' && *((UINT8 *)0xB7F9U) == 'L')
	{
		UINT8 cnt = *((UINT8 *)0xB7FAU);
		if (cnt <= 30U)
		{
			plays_wram_cnt = cnt;
			if (cnt) memcpy(currentpath_temp, (const void *)0xB800U, (UINT16)cnt << 3);
		}
	}
}

static void plays_hash_asm(const UINT8 *fn, UINT8 *hk) __naked
{
	(void)fn; (void)hk;
	__asm
	push	bc
	ld	hl, #5381
	ld	bc, #0x0000
00001$:
	ld	a, (de)
	or	a, a
	jr	Z, 00003$
	inc	de
	cp	a, #0x61
	jr	C, 00002$
	cp	a, #0x7B
	jr	NC, 00002$
	sub	a, #0x20
00002$:
	push	de
	ld	d, h
	ld	e, l
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, de
	ld	e, a
	ld	d, #0x00
	add	hl, de
	ld	a, c
	add	a, l
	ld	c, a
	ld	a, b
	adc	a, h
	ld	b, a
	pop	de
	jr	00001$
00003$:
	pop	de
	ld	a, h
	ld	(de), a
	inc	de
	ld	a, l
	ld	(de), a
	inc	de
	ld	a, b
	ld	(de), a
	inc	de
	ld	a, c
	ld	(de), a
	ret
	__endasm;
}

static UINT8 plays_fast_lookup(const UINT8 *fn, UINT8 *launches)
{
	UINT8 lo, hi, mid;
	UINT8 hk[4];
	const UINT8 *e;
	int d;

	if (plays_wram_cnt == 0xFFU)
		return plays_lookup(fn, launches);

	*launches = 0U;
	if (plays_wram_cnt == 0U) return 0U;

	plays_hash_asm(fn, hk);

	lo = 0U;
	hi = plays_wram_cnt;
	while (lo < hi)
	{
		mid = (UINT8)((lo + hi) >> 1);
		e = (const UINT8 *)currentpath_temp + ((UINT16)mid << 3);
		d = memcmp(hk, e, 4U);
		if (d == 0)
		{
			*launches = e[5] ? 0xFFU : e[4];
			return (UINT8)(e[6] & 1U);
		}
		if (d < 0) hi = mid;
		else       lo = (UINT8)(mid + 1U);
	}
	return 0U;
}
#endif

static void key_store(UINT16 n, UINT8 cls, const char *fn)
{
	UINT8 i = 1U;
	UINT8 c;
	UINT8 *k;
	UINT8 launches;

	key_a[0] = (cls == 2U) ? 0U : 2U;
	if((cls != 2U) && plays_mode)
	{
#ifdef LANG_ZH
		if(plays_fast_lookup((const UINT8 *)fn, &launches) & 1U) key_a[0] = 1U;
#else
		if(plays_lookup((const UINT8 *)fn, &launches) & 1U) key_a[0] = 1U;
#endif
		if(plays_mode & 2U)
		{
			key_a[1] = (UINT8)(255U - launches);
			i = 2U;
		}
	}
	for(; i < 14U; i++)
	{
		c = (UINT8)*fn;
		if(c) fn++;
		key_a[i] = UP_CH(c);
	}
	key_a[14] = (UINT8)(n >> 8);
	key_a[15] = (UINT8)n;

	keys_page();
	k = KEYS + (n << 4);
#ifdef LANG_ZH
	copy16_fast(k, key_a);
#else
	memcpy(k, key_a, KEY_LEN);
#endif
}

#ifdef LANG_ZH
/* Pure SM83 assembly heapsort sift-down of _key_a across KEYS[0..sort_n-1]!
   Replaces C sift + key_lt + memcpy (~16x faster: sorts 165 entries in ~1.5 frames!) */
static void sift_from_key_a(UINT16 root) __naked
{
	(void)root;
	__asm
00010$:
	ld	l, e
	ld	h, d
	add	hl, hl
	inc	hl
	ld	a, (_sort_n)
	ld	c, a
	ld	a, (_sort_n + 1)
	ld	b, a
	ld	a, l
	sub	a, c
	ld	a, h
	sbc	a, b
	jp	NC, 00090$

	push	de
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	a, h
	add	a, #0xA0
	ld	h, a

	inc	de
	ld	a, e
	sub	a, c
	ld	a, d
	sbc	a, b
	dec	de
	jr	NC, 00030$

	push	de
	push	hl
	ld	d, h
	ld	e, l
	ld	bc, #0x0010
	add	hl, bc
	ld	b, #8
00020$:
	ld	a, (de)
	cp	a, (hl)
	jr	NZ, 00021$
	inc	e
	inc	l
	ld	a, (de)
	cp	a, (hl)
	jr	NZ, 00021$
	inc	e
	inc	l
	dec	b
	jr	NZ, 00020$
	pop	hl
	pop	de
	jr	00030$
00021$:
	pop	hl
	pop	de
	jr	NC, 00030$
	inc	de
	ld	bc, #0x0010
	add	hl, bc

00030$:
	push	de
	push	hl
	ld	de, #_key_a
	ld	b, #8
00031$:
	ld	a, (de)
	cp	a, (hl)
	jr	NZ, 00032$
	inc	de
	inc	l
	ld	a, (de)
	cp	a, (hl)
	jr	NZ, 00032$
	inc	de
	inc	l
	dec	b
	jr	NZ, 00031$
	pop	hl
	pop	de
	pop	de
	jr	00090$
00032$:
	pop	bc
	pop	de
	jr	NC, 00089$

	pop	hl
	push	de
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	a, h
	add	a, #0xA0
	ld	h, a
	ld	d, b
	ld	e, c
	ld	b, #4
00040$:
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	dec	b
	jr	NZ, 00040$

	pop	de
	jp	00010$

00089$:
	pop	de
00090$:
	ld	l, e
	ld	h, d
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	a, h
	add	a, #0xA0
	ld	h, a
	ld	de, #_key_a
	ld	b, #4
00091$:
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	ld	a, (de)
	inc	de
	ld	(hl+), a
	dec	b
	jr	NZ, 00091$
	ret
	__endasm;
}

static void keys_sort(UINT16 n)
{
	UINT16 i;
	UINT8 *p;

	if(n < 2U) return;
	keys_page();
	sort_n = n;
	i = n >> 1;
	p = KEYS + (i << 4);
	while(i)
	{
		i--;
		p -= 16U;
		copy16_fast(key_a, p);
		sift_from_key_a(i);
	}
	i = n;
	p = KEYS + (n << 4);
	while(--i)
	{
		p -= 16U;
		copy16_fast(key_a, p);
		copy16_fast(p, KEYS);
		sort_n = i;
		sift_from_key_a(0U);
	}
}
#else
static void sift(UINT16 root, UINT16 n)
{
	UINT16 child;
	UINT8 *pc;

	memcpy(key_a, KEYS + (root << 4), KEY_LEN);
	while(1)
	{
		child = (UINT16)((root << 1) + 1U);
		if(child >= n) break;
		pc = KEYS + (child << 4);
		if(((UINT16)(child + 1U) < n) && (memcmp(pc, pc + KEY_LEN, KEY_LEN) < 0))
		{
			child++;
			pc += KEY_LEN;
		}
		if(memcmp(key_a, pc, KEY_LEN) >= 0) break;
		memcpy(KEYS + (root << 4), pc, KEY_LEN);
		root = child;
	}
	memcpy(KEYS + (root << 4), key_a, KEY_LEN);
}

static void keys_sort(UINT16 n)
{
	UINT16 i;
	UINT8 *last;

	if(n < 2U) return;
	keys_page();
	i = n >> 1;
	while(i)
	{
		i--;
		sift(i, n);
	}
	i = n;
	while(--i)
	{
		last = KEYS + (i << 4);
		memcpy(key_b, last, KEY_LEN);
		memcpy(last, KEYS, KEY_LEN);
		memcpy(KEYS, key_b, KEY_LEN);
		sift(0U, i);
	}
}
#endif

static void ranks_build(UINT16 n, UINT8 sorted)
{
	UINT16 i;
	UINT16 ord;
	UINT8 *k;

	keys_page();
	k = KEYS;
	for(i = 0U; i < n; i++)
	{
		if(sorted)
		{
			ord = ((UINT16)k[14] << 8) | k[15];
			RANKS[ord] = (k[0] == 1U) ? (UINT16)(i | 0x8000U) : i;
			k += KEY_LEN;
		}
		else
		{
			RANKS[i] = i;
		}
	}
}

static UINT8 list_cut;

#define BUF_A	(SD_buffer)
#define BUF_B	(SD_buffer + 0x100U)

static UINT8 *rec_at(UINT16 row)
{
	hw_set_page(A000Address_SRAM);
	HW_BANK = Folder_sram_bank + (UINT8)(row >> 5);
	return (UINT8 *)&pFilename_buffer[row & 31U];
}

static void rec_swap(UINT16 a, UINT16 b)
{
#ifdef LANG_ZH
	FM_FILE_FS *ra;
	FM_FILE_FS *rb;
	UINT8 la, lb;
	UINT8 fa, fb;
	UINT32 sa, sb;

	ra = (FM_FILE_FS *)rec_at(a);
	la = ra->fn_len;
	fa = ra->fattrib;
	sa = ra->fsize;
	copy_len_arg = (UINT8)(la + 1U);
	copy_bytes_fast(BUF_A, ra->filename);

	rb = (FM_FILE_FS *)rec_at(b);
	lb = rb->fn_len;
	fb = rb->fattrib;
	sb = rb->fsize;
	copy_len_arg = (UINT8)(lb + 1U);
	copy_bytes_fast(BUF_B, rb->filename);

	copy_len_arg = (UINT8)(la + 1U);
	copy_bytes_fast(rb->filename, BUF_A);
	rb->fn_len  = la;
	rb->fattrib = fa;
	rb->fsize   = sa;

	ra = (FM_FILE_FS *)rec_at(a);
	copy_len_arg = (UINT8)(lb + 1U);
	copy_bytes_fast(ra->filename, BUF_B);
	ra->fn_len  = lb;
	ra->fattrib = fb;
	ra->fsize   = sb;
#else
	UINT16 off;
	UINT16 len;

	for(off = 0U; off < sizeof(FM_FILE_FS); off += 0x100U)
	{
		len = sizeof(FM_FILE_FS) - off;
		if(len > 0x100U) len = 0x100U;
		memcpy(BUF_A, rec_at(a) + off, len);
		memcpy(BUF_B, rec_at(b) + off, len);
		memcpy(rec_at(b) + off, BUF_A, len);
		memcpy(rec_at(a) + off, BUF_B, len);
	}
#endif
}

static UINT8 rec_order(UINT16 a, UINT16 b)
{
	UINT8 ca;
	UINT8 cb;

#ifdef LANG_ZH
	UINT8 k = 0U;
	while(1)
	{
		ca = UP_CH(((FM_FILE_FS *)rec_at(a))->filename[k]);
		cb = UP_CH(((FM_FILE_FS *)rec_at(b))->filename[k]);
		if(ca != cb) break;
		if(!ca) return 0U;
		k++;
	}
#else
	const UINT8 *p = BUF_A;
	const UINT8 *q = BUF_B;
	memcpy(BUF_A, rec_at(a), MAX_filename_len);
	memcpy(BUF_B, rec_at(b), MAX_filename_len);
	while(1)
	{
		ca = up(*p++);
		cb = up(*q++);
		if(ca != cb) break;
		if(!ca) return 0U;
	}
#endif
	if(ca < cb) return 0U;
	rec_swap(a, b);
	return 1U;
}

static void permute_by_ranks(UINT16 n)
{
	UINT16 i, r, t;
	FM_FILE_FS *e;

	ranks_build(n, 1U);
	for(i = 0U; i < n; i++)
	{
		while(1)
		{
			keys_page();
			r = RANKS[i];
			t = r & 0x7FFFU;
			if(t == i) break;
			rec_swap(i, t);
			keys_page();
			RANKS[i] = RANKS[t];
			RANKS[t] = r;
		}
		e = (FM_FILE_FS *)rec_at(i);
		if(e->fattrib != AM_DIR) e->fattrib = (r & 0x8000U) ? FATTR_STARRED : 0x20U;
	}
}

static void ties_fix(UINT16 n)
{
	UINT16 i;
	UINT16 j;
	UINT16 start = 0U;
	UINT8 *k;

	keys_page();
	k = KEYS + KEY_LEN;
	for(i = 1U; i < n; i++, k += KEY_LEN)
	{
#ifdef LANG_ZH
		if (k[13] != (k - KEY_LEN)[13] || k[12] != (k - KEY_LEN)[12] ||
		    k[11] != (k - KEY_LEN)[11] || memcmp(k - KEY_LEN, k, 11U))
#else
		if(memcmp(k - KEY_LEN, k, KEY_LEN - 2U))
#endif
		{
			start = i;
			continue;
		}
		for(j = i; j > start; j--) if(!rec_order((UINT16)(j - 1U), j)) break;
		keys_page();
	}
}

static UINT8 open_dir(void)
{
	UINT8 res;

	hw_set_page(A000Address_TF);
#ifdef LANG_ZH
	s4_wram_empty[0] = 0;
	res = f_opendir(&dir, s4_wram_empty);
#else
	res = f_opendir(&dir, currentpath);
#endif
	if(res != FR_OK)
	{
		readdir_fail = res;
		readdir_stage = 9U;
		return 0U;
	}
	return 1U;
}

static UINT8 next_entry(UINT8 stage)
{
	UINT8 res;
	UINT8 cls;

	while(1)
	{
		hw_set_page(A000Address_TF);
		res = f_readdir(&dir, &fileinfo);
		if(res != FR_OK)
		{
			readdir_fail = res;
			readdir_stage = stage;
			return 0U;
		}
		if(fileinfo.fname[0] == 0) return 0U;
		cls = entry_class();
		if(cls) return cls;
	}
}

#ifdef LANG_ZH
static const UINT8 LFN_OFF13[19] = {
	0U, 13U, 26U, 39U, 52U, 65U, 78U, 91U, 104U, 117U,
	130U, 143U, 156U, 169U, 182U, 195U, 208U, 221U, 234U
};

static UINT8 sum_sfn_fast(const UINT8 *ent) __naked
{
	(void)ent;
	__asm
	ld	h, d
	ld	l, e
	xor	a, a
	ld	b, #11
00001$:
	rrca
	add	a, (hl)
	inc	hl
	dec	b
	jr	NZ, 00001$
	ret
	__endasm;
}

static void lfn_unpack13_asm(WCHAR *dst, const UINT8 *ent) __naked
{
	(void)dst; (void)ent;
	__asm
	ld	h, b
	ld	l, c
	inc	hl
	ld	b, #10
00001$:
	ld	a, (hl+)
	ld	(de), a
	inc	de
	dec	b
	jr	NZ, 00001$
	inc	hl
	inc	hl
	inc	hl
	ld	b, #12
00002$:
	ld	a, (hl+)
	ld	(de), a
	inc	de
	dec	b
	jr	NZ, 00002$
	inc	hl
	inc	hl
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl+)
	ld	(de), a
	inc	de
	ld	a, (hl)
	ld	(de), a
	ret
	__endasm;
}

static UINT8 sfn_to_str(const UINT8 *ent, UINT8 *dst)
{
	UINT8 i = 0U, o = 0U, c;
	UINT8 nt = ent[12];

	while (i < 11U)
	{
		c = ent[i++];
		if (c == ' ') continue;
		if (c == 0x05U) c = 0xE5U;
		if (i == 9U) dst[o++] = '.';
		if (c >= 'A' && c <= 'Z' && (nt & ((i >= 9U) ? 0x10U : 0x08U)))
			c = (UINT8)(c + 0x20U);
		dst[o++] = c;
	}
	dst[o] = 0U;
	return o;
}

static UINT8 fast_entry_class(UINT8 sfn0, UINT8 attr, const char *fn, UINT8 fn_len)
{
	UINT8 is_dir = (attr & AM_DIR) ? 1U : 0U;

	if (!tags_hide)
		return is_dir ? 2U : 1U;

	if (sfn0 == '.' || fn[0] == '.' || fn[0] == '_') return 0U;
	if (attr & (AM_HID | AM_SYS)) return 0U;
	if (hidden_ending_n(fn, fn_len)) return 0U;
	if (fn_len == 8U && same_name(fn, "EZGB.CFG")) return 0U;
	if (fn_len == 11U && same_name(fn, "FLAUNCH.CFG")) return 0U;
	if (fn_len == 5U && same_name(fn, "SAVER")) return 0U;
	if (hide_listed_n(fn, fn_len)) return 0U;
	return is_dir ? 2U : 1U;
}

static void migrate_staged_192(void)
{
	UINT8 b, s, len, fa;
	UINT32 fsz;
	FM_FILE_FS *se, *de;

	hw_set_page(A000Address_SRAM);
	for (b = 0U; b < 6U; b++)
	{
		for (s = 0U; s < 32U; s++)
		{
			HW_BANK = (UINT8)(STAGE_BANK + b);
			se = &pFilename_buffer[s];
			len = se->fn_len;
			fa  = se->fattrib;
			fsz = se->fsize;
			copy_len_arg = (UINT8)(len + 1U);
			copy_bytes_fast(lfname_temp, se->filename);

			HW_BANK = (UINT8)(Folder_sram_bank + b);
			de = &pFilename_buffer[s];
			copy_len_arg = (UINT8)(len + 1U);
			copy_bytes_fast(de->filename, lfname_temp);
			de->fn_len  = len;
			de->fattrib = fa;
			de->fsize   = fsz;
		}
	}
}
#endif

void Read_all_DIR(void) __banked
{
#ifdef LANG_ZH
	UINT8 cls, cut = 0U, staged_fast = 1U;
	UINT8 fn_len, launches;
	const char *fn;
	FM_FILE_FS *e;
	UINT16 n = 0U, i, r;

	game_folder_total = 0;
	Read_file_end = 1;
	readdir_fail = 0;

	if (!hide_checked && currentpath[1] != 0)
	{
		hide_checked = 1U;
		hide_load();
	}
	plays_mode = plays_active();
	plays_cache_init();

restart_dir_scan:
	if (nav_dir_already_open) nav_dir_already_open = 0U;
	else if(!open_dir()) return;

	if ((hide_ok <= 1U) && (EZcardFs.fs_type == FS_FAT32 || EZcardFs.fs_type == FS_FAT16))
	{
		UINT32 cur_clust = dir.clust;
		UINT32 cur_sect  = dir.sect;
		UINT32 cached_fat = 0xFFFFFFFFUL;
		UINT32 fat_sect, tmp_cl;
		UINT16 root_left = (cur_clust == 0UL) ? (UINT16)(EZcardFs.n_rootdir >> 4) : 0U;
		UINT8  sec_in_cl = 0U, csz, sec_cnt = 0U, toast_up = 0U;
		UINT8  lfn_ord = 0xFFU, lfn_sum = 0U;
		UINT8  eidx, c0, attr, ord, woff;
		const UINT8 *ent;
		const UINT8 *pf;

		while (cur_sect != 0UL)
		{
			hw_set_page(A000Address_TF);
			if (Read_SD_sectors(cur_sect, 1U, EZcardFs.win) != 0U)
			{
				readdir_fail = FR_DISK_ERR;
				readdir_stage = 3U;
				break;
			}

			if (++sec_cnt == 3U && !toast_up) { toast_up = 1U; s4_show_loading_toast(); }
			ent = EZcardFs.win;
			for (eidx = 0U; eidx < 16U; eidx++, ent += 32U)
			{
				c0 = ent[0];
				if (c0 == 0x00U) goto fast_scan_done;
				if (c0 == 0xE5U) { lfn_ord = 0xFFU; continue; }

				attr = (UINT8)(ent[11] & 0x3FU);
				if (attr == 0x0FU)
				{
					if (ent[26] != 0U || ent[27] != 0U) { lfn_ord = 0xFFU; continue; }
					ord = (UINT8)(c0 & 0x3FU);
					if (c0 & 0x40U)
					{
						if (ord == 0U || ord > 19U) { lfn_ord = 0xFFU; continue; }
						lfn_sum = ent[13];
						lfn_ord = ord;
					}
					if (ord != lfn_ord || ent[13] != lfn_sum || ord == 0U || ord > 19U)
					{
						lfn_ord = 0xFFU;
						continue;
					}
					woff = LFN_OFF13[(UINT8)(ord - 1U)];
					lfn_unpack13_asm(&LfnBuf[woff], ent);
					if (c0 & 0x40U) LfnBuf[woff + 13U] = 0U;
					lfn_ord--;
					continue;
				}

				if (attr & AM_VOL) { lfn_ord = 0xFFU; continue; }
				if (c0 == '.' && (ent[1] == ' ' || (ent[1] == '.' && ent[2] == ' ')))
				{
					lfn_ord = 0xFFU;
					continue;
				}

				if (!hide_checked && lfn_ord == 0U && LfnBuf[0] == '.' &&
				    ((LfnBuf[1] | 0x20U) == 'e') && ((LfnBuf[5] | 0x20U) == 'h'))
				{
					hide_checked = 1U;
					EZcardFs.winsect = 0xFFFFFFFFUL;
					hide_load();
					n = 0U;
					cut = 0U;
					staged_fast = 1U;
					goto restart_dir_scan;
				}

				if (tags_hide && (c0 == '.' || (attr & (AM_HID | AM_SYS))))
				{
					lfn_ord = 0xFFU;
					continue;
				}

				fn_len = 0U;
				if (lfn_ord == 0U && sum_sfn_fast(ent) == lfn_sum)
					fn_len = cp_u2o_str(LfnBuf, (UINT8 *)lfname_temp);
				lfn_ord = 0xFFU;

				if (fn_len == 0U)
					fn_len = sfn_to_str(ent, (UINT8 *)lfname_temp);

				cls = fast_entry_class(c0, attr, lfname_temp, fn_len);
				if (!cls) continue;

				if (n >= LIST_MAX)
				{
					cut = 1U;
					goto fast_scan_done;
				}
				if (staged_fast && n == STAGE_MAX)
				{
					migrate_staged_192();
					staged_fast = 0U;
				}

				hw_set_page(A000Address_SRAM);
				HW_BANK = (UINT8)((staged_fast ? STAGE_BANK : Folder_sram_bank) + (UINT8)(n >> 5));
				e = &pFilename_buffer[n & 31U];
				copy_len_arg = (UINT8)(fn_len + 1U);
				copy_bytes_fast(e->filename, lfname_temp);
				e->fn_len = fn_len;
				if (cls == 2U)
				{
					UINT8 *pfz = (UINT8 *)&e->fsize;
					e->fattrib = AM_DIR;
					pfz[0] = ent[26];
					pfz[1] = ent[27];
					if (EZcardFs.fs_type == FS_FAT32)
					{
						pfz[2] = ent[20];
						pfz[3] = ent[21];
						if (e->fsize == EZcardFs.dirbase) e->fsize = 0UL;
					}
					else
					{
						pfz[2] = 0U;
						pfz[3] = 0U;
					}
				}
				else
				{
					e->fattrib = 0x20U;
				}

				key_store(n, cls, lfname_temp);
				n++;
			}

			if (cur_clust == 0UL)
			{
				if (--root_left == 0U) break;
				cur_sect++;
			}
			else if (++sec_in_cl < EZcardFs.csize)
			{
				cur_sect++;
			}
			else
			{
				sec_in_cl = 0U;
				if (EZcardFs.fs_type == FS_FAT32)
				{
					fat_sect = EZcardFs.fatbase + (cur_clust >> 7);
					if (fat_sect != cached_fat)
					{
						hw_set_page(A000Address_TF);
						if (Read_SD_sectors(fat_sect, 1U, SD_buffer) != 0U)
						{
							readdir_fail = FR_DISK_ERR;
							readdir_stage = 3U;
							break;
						}
						cached_fat = fat_sect;
					}
					pf = SD_buffer + (((UINT16)cur_clust & 0x7FU) << 2);
					cur_clust = (UINT32)pf[0] | ((UINT32)pf[1] << 8) |
					            ((UINT32)pf[2] << 16) | ((UINT32)(pf[3] & 0x0FU) << 24);
				}
				else
				{
					fat_sect = EZcardFs.fatbase + (cur_clust >> 8);
					if (fat_sect != cached_fat)
					{
						hw_set_page(A000Address_TF);
						if (Read_SD_sectors(fat_sect, 1U, SD_buffer) != 0U)
						{
							readdir_fail = FR_DISK_ERR;
							readdir_stage = 3U;
							break;
						}
						cached_fat = fat_sect;
					}
					pf = SD_buffer + (((UINT16)cur_clust & 0xFFU) << 1);
					cur_clust = (UINT32)pf[0] | ((UINT32)pf[1] << 8);
					if (cur_clust >= 0xFFF8UL) break;
				}
				if (cur_clust < 2UL || cur_clust >= EZcardFs.n_fatent) break;
				tmp_cl = cur_clust - 2UL;
				csz = EZcardFs.csize;
				while (csz > 1U) { tmp_cl <<= 1; csz >>= 1; }
				cur_sect = EZcardFs.database + tmp_cl;
			}
		}
	fast_scan_done:
		hide_checked = 1U;
		EZcardFs.winsect = 0xFFFFFFFFUL;
	}
	else
	{
		if (!hide_checked)
		{
			hide_checked = 1U;
			hide_load();
			if (!open_dir()) return;
		}
		staged_fast = 0U;
		while((cls = next_entry(3U)) != 0U)
		{
			if(n >= LIST_MAX) { cut = 1U; break; }
			fn = entry_name();
			fn_len = (UINT8)strlen(fn);
			if(fn_len >= (MAX_filename_len - 1U)) fn_len = MAX_filename_len - 1U;

			hw_set_page(A000Address_SRAM);
			HW_BANK = Folder_sram_bank + (UINT8)(n >> 5);
			e = &pFilename_buffer[n & 31U];
			memcpy(e->filename, fn, fn_len);
			e->filename[fn_len] = 0U;
			e->fn_len  = fn_len;
			e->fattrib = (cls == 2U) ? AM_DIR : 0x20U;
			e->fsize   = 0UL;

			key_store(n, cls, fn);
			n++;
		}
	}

	if(readdir_fail)
	{
		EZcardFs.winsect = 0xFFFFFFFFUL;
		hw_set_page(A000Address_TF);
		return;
	}

	game_folder_total = n;
	list_cut = cut;

	if(cut)
	{
		if(staged_fast) migrate_staged_192();
		if(plays_mode)
		{
			for(i = 0U; i < n; i++)
			{
				e = (FM_FILE_FS *)rec_at(i);
				if(e->fattrib == AM_DIR) continue;
				copy_len_arg = (UINT8)(e->fn_len + 1U);
				copy_bytes_fast(lfname_temp, e->filename);
				r = plays_fast_lookup((const UINT8 *)lfname_temp, &launches);
				((FM_FILE_FS *)rec_at(i))->fattrib = (r & 1U) ? FATTR_STARRED : 0x20U;
			}
		}
		hw_set_page(A000Address_TF);
		cut_box();
		return;
	}

	if(n > 0U)
	{
		keys_sort(n);
		if(staged_fast)
		{
			UINT8 i8, n8 = (UINT8)n, orig8, star, fa;
			UINT32 fsz = 0UL;
			UINT8 *k = KEYS;

			hw_set_page(A000Address_SRAM);
			for(i8 = 0U; i8 < n8; i8++, k += 16U)
			{
				HW_BANK = KEY_BANK;
				orig8 = k[15];
				star  = (k[0] == 1U) ? 1U : 0U;

				HW_BANK = (UINT8)(STAGE_BANK + (UINT8)(orig8 >> 5));
				e = &pFilename_buffer[orig8 & 31U];
				fn_len = e->fn_len;
				fa = (e->fattrib == AM_DIR) ? AM_DIR : (star ? FATTR_STARRED : 0x20U);
				if (fa == AM_DIR) fsz = e->fsize;
				copy_len_arg = (UINT8)(fn_len + 1U);
				copy_bytes_fast(lfname_temp, e->filename);

				HW_BANK = (UINT8)(Folder_sram_bank + (UINT8)(i8 >> 5));
				e = &pFilename_buffer[i8 & 31U];
				copy_len_arg = (UINT8)(fn_len + 1U);
				copy_bytes_fast(e->filename, lfname_temp);
				e->fn_len  = fn_len;
				e->fattrib = fa;
				if (fa == AM_DIR) e->fsize = fsz;
			}
		}
		else
		{
			permute_by_ranks(n);
		}
		ties_fix(n);
	}

	hw_set_page(A000Address_TF);
#else
	UINT8 cls;
	UINT8 cut = 0U;
	UINT8 star;
	UINT8 *name;
	UINT16 n = 0U;
	UINT16 k;
	UINT16 row;
	UINT8 slot;

	game_folder_total = 0;
	Read_file_end = 1;
	readdir_fail = 0;

	hide_load();
	plays_mode = plays_active();

	if(!open_dir()) return;
	while((cls = next_entry(3U)) != 0U)
	{
		if(n >= LIST_MAX)
		{
			cut = 1U;
			break;
		}
		key_store(n, cls, entry_name());
		n++;
	}
	if(readdir_fail) return;

	if(!cut) keys_sort(n);
	ranks_build(n, cut ? 0U : 1U);

	if(!open_dir()) return;
	for(k = 0U; k < n; k++)
	{
		cls = next_entry(4U);
		if(!cls) break;

		keys_page();
		row = RANKS[k];
		star = (row & 0x8000U) ? 1U : 0U;
		row &= 0x7FFFU;
		HW_BANK = Folder_sram_bank + (UINT8)(row / Num_perBank);
		slot = (UINT8)(row % Num_perBank);
		name = pFilename_buffer[slot].filename;

		pFilename_buffer[slot].fattrib = (cls == 2U) ? AM_DIR : (star ? FATTR_STARRED : 0x20);
		strncpy((char *)name, entry_name(), MAX_filename_len - 1);
		name[MAX_filename_len - 1] = 0;
	}
	game_folder_total = n;
	list_cut = cut;
	if(!cut && !readdir_fail && (k == n)) ties_fix(n);

	hw_set_page(A000Address_TF);
	if(cut) cut_box();
#endif
}

UINT8 browser_lone_rom(void) __banked
{
	extern TCHAR lfname_temp[];
	extern TCHAR currentpath_temp[];
	UINT8 cls;
	UINT8 files = 0U;
	UINT8 n;
	const char *fn;

	memset(&fileinfo, 0, sizeof(fileinfo));
	fileinfo.lfname = lfname_temp;
	fileinfo.lfsize = MAX_filename_len;
	readdir_fail = 0;
	if(!open_dir()) return 0U;
	lone_scan = 1U;
	while((cls = next_entry(3U)) != 0U)
	{
		if(cls == 2U) continue;
		if(++files > 1U) break;
		fn = entry_name();
		n = (UINT8)strlen(fn);
		if(!(((n > 3U) && same_name(fn + n - 3U, ".GB")) ||
		     ((n > 4U) && same_name(fn + n - 4U, ".GBC"))))
		{
			files = 2U;
			break;
		}
		strcpy(currentpath_temp, fn);
	}
	lone_scan = 0U;
	if(files != 1U) return 0U;
	strcpy(lfname_temp, currentpath_temp);
	return 1U;
}

UINT8 name_shown(const FM_FILE_FS *e) __banked
{
#ifdef LANG_ZH
	(void)e;
	return 0U;
#else
	const UINT8 *s = e->filename;
	UINT8 i;
	UINT8 cut = 0xFFU;

	if(tags_hide && (e->fattrib != AM_DIR))
	{
		for(i = 0U; (i < 0xFEU) && s[i]; i++)
		{
			if((i >= 2U) && (s[i - 1U] == ' ') && ((s[i] == '(') || (s[i] == '[')))
			{
				cut = (UINT8)(i - 1U);
				break;
			}
			if((i >= 1U) && (s[i] == '.')) cut = i;
		}
		while((cut != 0xFFU) && (cut > 1U) && (s[cut - 1U] == ' ')) cut--;
		if(cut != 0xFFU) return cut;
	}
	for(i = 0U; (i < 0xFEU) && s[i]; i++) {}
	return i;
#endif
}

static void follow(UINT16 *show_offset, UINT8 *file_select)
{
	UINT16 i;
	UINT16 off;
	UINT16 max;
	UINT8 m;

	for(i = 0U; i < game_folder_total; i++)
	{
		m = follow_match(((FM_FILE_FS *)rec_at(i))->filename);
		if(m == 0U) return;
		if(m == 2U)
		{
			max = (game_folder_total > LIST_ROWS) ? (UINT16)(game_folder_total - LIST_ROWS) : 0U;
			off = (i >= *file_select) ? (UINT16)(i - *file_select) : 0U;
			if(off > max) off = max;
			*show_offset = off;
			*file_select = (UINT8)(i - off);
			break;
		}
	}
	follow_clear();
}

void list_resort(UINT16 *show_offset, UINT8 *file_select) __banked
{
	extern TCHAR lfname_temp[];
	FM_FILE_FS *e;
	UINT16 n = game_folder_total;
	UINT16 i;
	UINT16 r;
	UINT8 launches;
	UINT8 dir_e;

	plays_mode = plays_active();
#ifdef LANG_ZH
	if (n > 32U) s4_show_loading_toast();
	plays_cache_init();
#endif
	if(list_cut)
	{
		for(i = 0U; i < n; i++)
		{
			e = (FM_FILE_FS *)rec_at(i);
			if(e->fattrib == AM_DIR) continue;
			strcpy(lfname_temp, (const char *)e->filename);
			r = plays_lookup((const UINT8 *)lfname_temp, &launches);
			((FM_FILE_FS *)rec_at(i))->fattrib = (r & 1U) ? FATTR_STARRED : 0x20;
		}
	}
	else
	{
		for(i = 0U; i < n; i++)
		{
			e = (FM_FILE_FS *)rec_at(i);
			dir_e = (e->fattrib == AM_DIR) ? 2U : 1U;
			strcpy(lfname_temp, (const char *)e->filename);
			key_store(i, dir_e, lfname_temp);
		}
		keys_sort(n);
		permute_by_ranks(n);
		ties_fix(n);
	}
	follow(show_offset, file_select);
	hw_set_page(A000Address_TF);
}
