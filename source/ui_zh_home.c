/* ============================================================================
   ui_zh_home.c  -  Bank 0 fast glyph fetch, 16x SD copy & pre-baked tab slices
   ========================================================================== */

#include <gb/gb.h>
#include <string.h>
#include "s4_assets.h"

#define ZH_GLYPH_BYTES 24U

static const UINT16 S4_MUL94[9] = { 0U, 94U, 188U, 282U, 376U, 470U, 564U, 658U, 752U };

/* Copy the 24-byte glyph at offset `off` of ROM bank `page` into RAM dst. */
void zh_fetch(UINT8 page, UINT16 off, UINT8 *dst)
{
	UINT8 old = _current_bank;

	SWITCH_ROM(page);
	memcpy(dst, (const void *)(0x4000U + off), ZH_GLYPH_BYTES);
	SWITCH_ROM(old);
}

UINT8 zh_punct_in(UINT8 c1, UINT8 c2)
{
	if ((c1 == 0xA3U) && (c2 >= 0xA1U) && (c2 <= 0xFEU))
		return (UINT8)(c2 - 0x80U);
	if ((c1 == 0xA1U) && (c2 == 0xA1U))
		return ' ';
	if ((c1 == 0xA8U) && ((c2 == 0x43U) || (c2 == 0x44U)))
		return '-';
	return 0U;
}

UINT16 zh_glyph_in(UINT8 c1, UINT8 c2, UINT8 *page)
{
	UINT16 code = ((UINT16)c1 << 8) | c2;
	UINT16 loc;

	if (c2 < 0xA1U || c2 > 0xFEU || c1 > 0xF7U) { *page = 0U; return 0xFFFFU; }

	if      (code >= 0xF1BCU) { *page = 21U; loc = S4_MUL94[(UINT8)(c1 - 0xF1U)] + c2 - 0xBCU; }
	else if (code >= 0xEAA4U) { *page = 20U; loc = S4_MUL94[(UINT8)(c1 - 0xEAU)] + c2 - 0xA4U; }
	else if (code >= 0xE2EAU) { *page = 19U; loc = S4_MUL94[(UINT8)(c1 - 0xE2U)] + c2 - 0xEAU; }
	else if (code >= 0xDBD2U) { *page = 18U; loc = S4_MUL94[(UINT8)(c1 - 0xDBU)] + c2 - 0xD2U; }
	else if (code >= 0xD4BAU) { *page = 17U; loc = S4_MUL94[(UINT8)(c1 - 0xD4U)] + c2 - 0xBAU; }
	else if (code >= 0xCDA2U) { *page = 16U; loc = S4_MUL94[(UINT8)(c1 - 0xCDU)] + c2 - 0xA2U; }
	else if (code >= 0xC5E8U) { *page = 15U; loc = S4_MUL94[(UINT8)(c1 - 0xC5U)] + c2 - 0xE8U; }
	else if (code >= 0xBED0U) { *page = 14U; loc = S4_MUL94[(UINT8)(c1 - 0xBEU)] + c2 - 0xD0U; }
	else if (code >= 0xB7B8U) { *page = 13U; loc = S4_MUL94[(UINT8)(c1 - 0xB7U)] + c2 - 0xB8U; }
	else if (code >= 0xB0A0U) { *page = 12U; loc = S4_MUL94[(UINT8)(c1 - 0xB0U)] + c2 - 0xA0U; }
	else if (code >= 0xA8B9U) { *page = 11U; loc = S4_MUL94[(UINT8)(c1 - 0xA8U)] + c2 - 0xB9U; }
	else if (code >= 0xA1A0U) { *page = 10U; loc = S4_MUL94[(UINT8)(c1 - 0xA1U)] + c2 - 0xA1U; }
	else                      { *page = 0U;  return 0xFFFFU; }

	if (loc >= 682U) { *page = 0U; return 0xFFFFU; }
	return (UINT16)((loc << 4) + (loc << 3));
}

/* 16x-unrolled 512-byte copy from 0xA000 SD window to dst (DE=dst, BC=src in __sdcccall(1)). */
void s4_copy_sd512(UINT8 *dst, const UINT8 *src) __naked
{
	(void)dst;
	(void)src;
	__asm
	ld	h, b
	ld	l, c
	ld	b, #32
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

#include "s4_tab_home.inc"
