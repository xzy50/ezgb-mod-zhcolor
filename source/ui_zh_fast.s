; ============================================================================
;  ui_zh_fast.s  -  zh build only: real-GBC Mode-0/1 hardware-safe VRAM engine
;
;  Hardware Timing Guarantee (DMG 1x & CGB 2x):
;    Every VRAM write waits strictly for (rSTAT & 0x02) == 0 (Mode 0 HBlank or
;    Mode 1 VBlank; NEVER Mode 2 or Mode 3). Each DI..EI transaction executes
;    at most 1 tile (9..18 M-cycles = 18..36 PPU dots in CGB 2x, 36..72 PPU
;    dots in DMG 1x), well within the 80-dot Mode 2 OAM-scan cushion before
;    Mode 3 locks VRAM. Zero VRAM writes can ever be dropped on real GBC!
; ============================================================================

	.module	ui_zh_fast
	.area	_CODE_2

	.globl	_zh_fast_ascii
	.globl	_zh_fast_hz
	.globl	_zh_fa_x, _zh_fa_y, _zh_fa_off
	.globl	_zh_fa_sh, _zh_fa_row, _zh_fa_hz, _zh_fa_lc
	.globl	_ASC_DATA, _zh_gbuf
	.globl	_zh_ytab2

	.globl	_zh_fast_fill
	.globl	_zh_ff_y0, _zh_ff_y1, _zh_ff_p0, _zh_ff_p1

	.globl	_s4_vram_rmw
	.globl	_s4_vram_set2
	.globl	_s4_set_attr_span
	.globl	_s4_copy_vram_bank1
	.globl	_s4_commit_icon_attrs
	.globl	_s4_blast_icon12
	.globl	_s4_blast_text12_cgb
	.globl	_s4_sub_hline15
	.globl	_s4_blast_row12
	.globl	_s4_blast_wide15
	.globl	_s4_blast_tab26
	.globl	_s4_clear_col0_rows
	.globl	_s4_clear_8row_gaps
	.globl	_s4_clear_span_lines
	.globl	_s4_fast_clear_panel
	.globl	_s4_blast_pill9
	.globl	_s4_stage_glyph6
	.globl	_s4_stage_glyph12
	.globl	_s4_dst, _s4_keep, _s4_p0, _s4_p1, _s4_cnt, _s4_src, _s4_icon_src, _s4_sp_save

rSTAT		= 0xFF41
rLY		= 0xFF44
rVBK		= 0xFF4F

.macro	WR_OR_B ?lbl
	DI
lbl:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,lbl
	LD	A,(HL)
	OR	B
	LD	(HL+),A
	LD	A,(HL)
	OR	B
	LD	(HL),A
	EI
.endm

.macro	WR_OR_C ?lbl
	DI
lbl:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,lbl
	LD	A,(HL)
	OR	C
	LD	(HL+),A
	LD	A,(HL)
	OR	C
	LD	(HL),A
	EI
.endm

.macro	HL_ADD_16 ?lbl
	LD	A,L
	ADD	#0x10
	LD	L,A
	JR	NC,lbl
	INC	H
lbl:
.endm

; ---- y -> VRAM row base (plane0). 144 entries, matching drawing.s .y_table ----
_zh_ytab2::
	.word	0x8100,0x8102,0x8104,0x8106,0x8108,0x810A,0x810C,0x810E
	.word	0x8240,0x8242,0x8244,0x8246,0x8248,0x824A,0x824C,0x824E
	.word	0x8380,0x8382,0x8384,0x8386,0x8388,0x838A,0x838C,0x838E
	.word	0x84C0,0x84C2,0x84C4,0x84C6,0x84C8,0x84CA,0x84CC,0x84CE
	.word	0x8600,0x8602,0x8604,0x8606,0x8608,0x860A,0x860C,0x860E
	.word	0x8740,0x8742,0x8744,0x8746,0x8748,0x874A,0x874C,0x874E
	.word	0x8880,0x8882,0x8884,0x8886,0x8888,0x888A,0x888C,0x888E
	.word	0x89C0,0x89C2,0x89C4,0x89C6,0x89C8,0x89CA,0x89CC,0x89CE
	.word	0x8B00,0x8B02,0x8B04,0x8B06,0x8B08,0x8B0A,0x8B0C,0x8B0E
	.word	0x8C40,0x8C42,0x8C44,0x8C46,0x8C48,0x8C4A,0x8C4C,0x8C4E
	.word	0x8D80,0x8D82,0x8D84,0x8D86,0x8D88,0x8D8A,0x8D8C,0x8D8E
	.word	0x8EC0,0x8EC2,0x8EC4,0x8EC6,0x8EC8,0x8ECA,0x8ECC,0x8ECE
	.word	0x9000,0x9002,0x9004,0x9006,0x9008,0x900A,0x900C,0x900E
	.word	0x9140,0x9142,0x9144,0x9146,0x9148,0x914A,0x914C,0x914E
	.word	0x9280,0x9282,0x9284,0x9286,0x9288,0x928A,0x928C,0x928E
	.word	0x93C0,0x93C2,0x93C4,0x93C6,0x93C8,0x93CA,0x93CC,0x93CE
	.word	0x9500,0x9502,0x9504,0x9506,0x9508,0x950A,0x950C,0x950E
	.word	0x9640,0x9642,0x9644,0x9646,0x9648,0x964A,0x964C,0x964E

; ============================================================================
;  Shared Mode-0/1 Hardware-Safe Primitives
; ============================================================================

; Load HL = zh_ytab2[_zh_fa_y] (Col 0 plane 0). Preserves DE!
s4_row_hl_y:
	LD	A,(_zh_fa_y)
	LD	C,A
	LD	B,#0x00
	LD	HL,#_zh_ytab2
	ADD	HL,BC
	ADD	HL,BC
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	RET

; Write 2 horizontally adjacent tiles (B,C) and (D,E) at HL (9 M-cycles/tile!).
; Preserves B, C, D, E; advances HL by +0x20.
s4_wr2_hl:
	DI
1$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,1$
	LD	(HL),B
	INC	L
	LD	(HL),C
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	JR	NC,2$
	INC	H
2$:	DI
3$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,3$
	LD	(HL),D
	INC	L
	LD	(HL),E
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	RET	NC
	INC	H
	RET

; Clear Col 0 interior (x=2..7, preserving x=0..1 bits 7..6) and advance HL to Col 1.
; Preserves B, C, D, E!
s4_rmw_col0:
	DI
1$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,1$
	LD	A,(HL)
	AND	#0xC0
	LD	(HL+),A
	LD	A,(HL)
	AND	#0xC0
	LD	(HL),A
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	RET	NC
	INC	H
	RET

; RMW Col 15 interior (x=120..125 from B,C masked 0xFC, preserving x=126..127 bits 1..0).
; Preserves B, C, D, E!
s4_rmw_col15:
	DI
1$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,1$
	LD	A,(HL)
	AND	#0x03
	OR	B
	LD	(HL+),A
	LD	A,(HL)
	AND	#0x03
	OR	C
	LD	(HL),A
	EI
	RET

; ============================================================================
;  _s4_vram_rmw: Atomic Mode-0/1-safe RMW of 2-plane tile row at (_s4_dst)
; ============================================================================
_s4_vram_rmw::
	PUSH	BC
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	A,(_s4_keep)
	LD	B,A
	LD	A,(_s4_p0)
	LD	C,A
	LD	A,(_s4_p1)
	LD	E,A
	DI
1$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,1$
	LD	A,(HL)
	AND	B
	OR	C
	LD	(HL+),A
	LD	A,(HL)
	AND	B
	OR	E
	LD	(HL),A
	EI
	POP	BC
	RET

; ============================================================================
;  _s4_vram_set2: Write _s4_cnt full tiles horizontally starting at (_s4_dst)
; ============================================================================
_s4_vram_set2::
	PUSH	BC
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	A,(_s4_p0)
	LD	D,A
	LD	A,(_s4_p1)
	LD	E,A
	LD	A,(_s4_cnt)
	OR	A
	JR	Z,13$
	LD	B,A
10$:
	DI
11$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,11$
	LD	(HL),D
	INC	HL
	LD	(HL),E
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	JR	NC,12$
	INC	H
12$:
	DEC	B
	JR	NZ,10$
13$:
	POP	BC
	RET

; ============================================================================
;  _s4_set_attr_span: Write _s4_cnt bytes of value _s4_p0 into VRAM Bank 1
;  Strictly <= 3 bytes (17 M-cycles = 34 dots) per Mode-0/1 window; rVBK=0 on EI!
; ============================================================================
_s4_set_attr_span::
	PUSH	BC
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	A,(_s4_p0)
	LD	C,A
	LD	A,(_s4_cnt)
	OR	A
	JR	Z,25$
	LD	B,A
20$:
	LD	A,#0x01
	DI
	LDH	(rVBK),A
21$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,21$
	LD	A,C
	LD	(HL+),A
	DEC	B
	JR	Z,24$
	LD	(HL+),A
	DEC	B
	JR	Z,24$
	LD	(HL+),A
	XOR	A
	LDH	(rVBK),A
	EI
	DEC	B
	JR	NZ,20$
	POP	BC
	RET
24$:
	XOR	A
	LDH	(rVBK),A
	EI
25$:
	POP	BC
	RET

; ============================================================================
;  _s4_commit_icon_attrs: Write 8x2x2 list icon attrs (Cols 1..2, Rows 0..15)
;  Each 2x2 block = 4 bytes = 17 M-cycles (34 dots) in Mode 0/1; rVBK=0 on EI!
; ============================================================================
_s4_commit_icon_attrs::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	HL,#0x9801
	LD	BC,#0x001F
	LD	A,#0x08
	LD	(_zh_fa_row),A
25$:
	LD	A,(DE)
	INC	DE
	PUSH	AF
	LD	A,#0x01
	DI
	LDH	(rVBK),A
26$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,26$
	POP	AF
	LD	(HL+),A
	LD	(HL),A
	ADD	HL,BC
	LD	(HL+),A
	LD	(HL),A
	XOR	A
	LDH	(rVBK),A
	EI
	ADD	HL,BC
	LD	A,(_zh_fa_row)
	DEC	A
	LD	(_zh_fa_row),A
	JR	NZ,25$
	POP	BC
	RET

; ============================================================================
;  _s4_copy_vram_bank1: Copy (_s4_cnt * 16) bytes from (_s4_src) to (_s4_dst)
; ============================================================================
_s4_copy_vram_bank1::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	A,(_s4_cnt)
	LD	B,A
30$:
	LD	C,#0x10
31$:
	LD	A,(DE)
	PUSH	AF
	LD	A,#0x01
	DI
	LDH	(rVBK),A
32$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,32$
	POP	AF
	LD	(HL+),A
	XOR	A
	LDH	(rVBK),A
	EI
	INC	DE
	DEC	C
	JR	NZ,31$
	DEC	B
	JR	NZ,30$
	POP	BC
	RET

; ============================================================================
;  _s4_clear_span_lines: Clear _s4_cnt scanlines starting at _zh_fa_y across
;  full Left Window interior x=2..125 (Col 0 bits 5..0, Cols 1..14, Col 15 bits 7..2)
; ============================================================================
_s4_clear_span_lines::
	PUSH	BC
	LD	A,(_s4_cnt)
	OR	A
	JR	Z,99$
	LD	(_zh_fa_row),A
95$:
	CALL	s4_row_hl_y
	CALL	s4_rmw_col0
	XOR	A
	LD	B,A
	LD	C,A
	LD	D,A
	LD	E,A
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_rmw_col15

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,95$
99$:
	POP	BC
	RET

; ============================================================================
;  _s4_clear_col0_rows: Clear Col 0 interior (x=2..7) across y=3..127
; ============================================================================
_s4_clear_col0_rows::
	PUSH	BC
	LD	A,#3
	LD	(_zh_fa_y),A
85$:
	CALL	s4_row_hl_y
	CALL	s4_rmw_col0
	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	A,(HL)
	CP	#128
	JR	C,85$
	POP	BC
	RET

; ============================================================================
;  _s4_clear_8row_gaps: Clear the 29 inter-row gap scanlines (x=2..125)
; ============================================================================
_s4_gap_tbl:
	.db	3, 1
	.db	16, 3
	.db	31, 3
	.db	46, 4
	.db	62, 3
	.db	77, 3
	.db	92, 4
	.db	108, 4
	.db	124, 4
	.db	0, 0

_s4_clear_8row_gaps::
	PUSH	BC
	LD	DE,#_s4_gap_tbl
88$:
	LD	A,(DE)
	INC	DE
	OR	A
	JR	Z,89$
	LD	(_zh_fa_y),A
	LD	A,(DE)
	INC	DE
	LD	(_s4_cnt),A
	PUSH	DE
	CALL	_s4_clear_span_lines
	POP	DE
	JR	88$
89$:
	POP	BC
	RET

; ============================================================================
;  _s4_fast_clear_panel: Clear Left Window interior (x=2..125, y=3..127)
; ============================================================================
_s4_fast_clear_panel::
	LD	A,#3
	LD	(_zh_fa_y),A
	LD	A,#125
	LD	(_s4_cnt),A
	JP	_s4_clear_span_lines

; ============================================================================
;  _s4_blast_icon12: Mode-0/1-safe 12-scanline 2bpp icon slice blaster (Cols 1..2)
; ============================================================================
_s4_blast_icon12::
	PUSH	BC
	LD	HL,#_s4_icon_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	A,#0x0C
	LD	(_zh_fa_row),A
201$:
	CALL	s4_row_hl_y
	HL_ADD_16
	LD	A,(DE)
	INC	DE
	LD	B,A
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	A,(DE)
	INC	DE
	LD	(_zh_fa_lc),A
	LD	A,(DE)
	INC	DE
	PUSH	DE
	LD	E,A
	LD	A,(_zh_fa_lc)
	LD	D,A
	CALL	s4_wr2_hl
	POP	DE

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,201$
	POP	BC
	RET

; ============================================================================
;  _s4_sub_hline15: Mode-0/1-safe capsule border/rule writer at _zh_fa_y (x=2..125)
;  _s4_p0 = mode:
;    0 -> outer capsule top/bot (x=9..118 ink col 3, x=2..8 & 119..125 col 0)
;    1 -> inner capsule pad line (x=8 & 119 ink col 3, x=2..7, 9..118, 120..125 col 0)
;    2 -> separator rule (x=8..119 gray col 2, x=2..7 & 120..125 col 0)
; ============================================================================
_s4_sub_hline15::
	PUSH	BC
	CALL	s4_row_hl_y
	CALL	s4_rmw_col0
	LD	A,(_s4_p0)
	OR	A
	JR	NZ,370$
	; mode 0: Col 1=(0x7F,0x7F), Cols 2..13=(0xFF,0xFF), Col 14=(0xFE,0xFE)
	LD	B,#0x7F
	LD	C,#0x7F
	LD	D,#0xFF
	LD	E,#0xFF
	CALL	s4_wr2_hl
	LD	B,#0xFF
	LD	C,#0xFF
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	LD	D,#0xFE
	LD	E,#0xFE
	CALL	s4_wr2_hl
	JR	385$
370$:
	CP	#0x01
	JR	NZ,380$
	; mode 1: Col 1=(0x80,0x80), Cols 2..13=(0,0), Col 14=(0x01,0x01)
	LD	B,#0x80
	LD	C,#0x80
	LD	D,#0x00
	LD	E,#0x00
	CALL	s4_wr2_hl
	XOR	A
	LD	B,A
	LD	C,A
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	LD	D,#0x01
	LD	E,#0x01
	CALL	s4_wr2_hl
	JR	385$
380$:
	; mode 2: Cols 1..14 = color 2 (p0=0x00, p1=0xFF)
	LD	B,#0x00
	LD	C,#0xFF
	LD	D,#0x00
	LD	E,#0xFF
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
	CALL	s4_wr2_hl
385$:
	XOR	A
	LD	B,A
	LD	C,A
	CALL	s4_rmw_col15
	POP	BC
	RET

; ============================================================================
;  _s4_blast_text12_cgb: Mode-0/1-safe 12-scanline x 13-tile text blaster
;  (Cols 3..15, x=24..125, advancing _s4_src by +156 bytes)
; ============================================================================
_s4_blast_text12_cgb::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	A,#0x0C
	LD	(_zh_fa_row),A
300$:
	CALL	s4_row_hl_y
	LD	BC,#0x0030
	ADD	HL,BC

	LD	A,#0x06
	LD	(_zh_fa_lc),A
302$:
	LD	A,(DE)
	INC	DE
	LD	B,A
	LD	C,A
	LD	A,(DE)
	INC	DE
	PUSH	DE
	LD	D,A
	LD	E,A
	CALL	s4_wr2_hl
	POP	DE
	LD	A,(_zh_fa_lc)
	DEC	A
	LD	(_zh_fa_lc),A
	JR	NZ,302$

	LD	A,(DE)
	INC	DE
	AND	#0xFC
	LD	B,A
	LD	C,A
	CALL	s4_rmw_col15

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,300$

	LD	A,E
	LD	(_s4_src),A
	LD	A,D
	LD	(_s4_src+1),A
	POP	BC
	RET

; ============================================================================
;  _s4_blast_row12: DMG combined icon + text 12-scanline blaster
; ============================================================================
_s4_blast_row12::
	CALL	_s4_blast_icon12
	LD	A,(_zh_fa_y)
	SUB	#0x0C
	LD	(_zh_fa_y),A
	JP	_s4_blast_text12_cgb

; ============================================================================
;  _s4_blast_wide15: Mode-0/1-safe 12-scanline full-width row blaster (x=2..125)
;  - Clears Col 0 interior (x=2..7)
;  - Writes Cols 1..7 in color _s4_p0 (3=ink, 2=gray)
;  - Writes Cols 8..15 in color _s4_p1 (3=ink, 2=gray), keeping Col 15 bits 1..0
; ============================================================================
s4_wide_pair_p0:
	LD	A,(_s4_p0)
	JR	s4_wide_pair_a
s4_wide_pair_p1:
	LD	A,(_s4_p1)
s4_wide_pair_a:
	CP	#0x02
	JR	Z,402$
	LD	A,(DE)
	INC	DE
	LD	B,A
	LD	C,A
	LD	A,(DE)
	INC	DE
	PUSH	DE
	LD	D,A
	LD	E,A
	CALL	s4_wr2_hl
	POP	DE
	RET
402$:
	LD	B,#0x00
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	A,(DE)
	INC	DE
	PUSH	DE
	LD	D,#0x00
	LD	E,A
	CALL	s4_wr2_hl
	POP	DE
	RET

_s4_blast_wide15::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	A,#0x0C
	LD	(_zh_fa_row),A
400$:
	CALL	s4_row_hl_y
	CALL	s4_rmw_col0

	CALL	s4_wide_pair_p0
	CALL	s4_wide_pair_p0
	CALL	s4_wide_pair_p0

	; Col 7 (_s4_p0) + Col 8 (_s4_p1)
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	B,A
	LD	A,(_s4_p0)
	CP	#0x02
	JR	NZ,412$
	LD	B,#0x00
412$:
	LD	A,(DE)
	INC	DE
	PUSH	DE
	LD	E,A
	LD	D,A
	LD	A,(_s4_p1)
	CP	#0x02
	JR	NZ,414$
	LD	D,#0x00
414$:
	CALL	s4_wr2_hl
	POP	DE

	CALL	s4_wide_pair_p1
	CALL	s4_wide_pair_p1
	CALL	s4_wide_pair_p1

	; Col 15 (_s4_p1, masked 0xFC)
	LD	A,(DE)
	INC	DE
	AND	#0xFC
	LD	C,A
	LD	B,A
	LD	A,(_s4_p1)
	CP	#0x02
	JR	NZ,416$
	LD	B,#0x00
416$:
	CALL	s4_rmw_col15

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,400$

	LD	A,E
	LD	(_s4_src),A
	LD	A,D
	LD	(_s4_src+1),A
	POP	BC
	RET

; ============================================================================
;  _s4_blast_tab26: Zero-flicker in-place 29-scanline right sidebar tab blaster!
;  (Variant 2: 27px tall tab + 2px bottom shadow = 29 scanlines)
; ============================================================================
_s4_blast_tab26::
	PUSH	BC
	LD	A,#29
	LD	(_zh_fa_row),A
500$:
	CALL	s4_row_hl_y
	LD	BC,#0x00F0
	ADD	HL,BC

	PUSH	HL
	LD	HL,#_s4_icon_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	A,(DE)
	INC	DE
	LD	B,A
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	A,E
	LD	(_s4_icon_src),A
	LD	A,D
	LD	(_s4_icon_src+1),A
	POP	HL

	DI
501$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,501$
	LD	A,(HL)
	AND	#0xFC
	OR	B
	LD	(HL+),A
	LD	A,(HL)
	AND	#0xFC
	OR	C
	LD	(HL),A
	EI

	LD	BC,#0x000F
	ADD	HL,BC

	PUSH	HL
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	POP	HL

	LD	B,#0x04
502$:
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	A,(DE)
	INC	DE
	PUSH	AF
	DI
503$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,503$
	LD	(HL),C
	INC	L
	POP	AF
	LD	(HL),A
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	JR	NC,504$
	INC	H
504$:
	DEC	B
	JR	NZ,502$

	LD	A,E
	LD	(_s4_src),A
	LD	A,D
	LD	(_s4_src+1),A

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JP	NZ,500$
	POP	BC
	RET

; ============================================================================
;  _s4_stage_glyph6: Composite 12-row x 1-byte ASCII/punct glyph (_s4_src)
; ============================================================================
_s4_stage_glyph6::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	A,#0x0C
	LD	(_zh_fa_row),A
60$:
	LD	A,(DE)
	INC	DE
	OR	A
	JR	Z,64$
	LD	B,A
	LD	C,#0x00
	LD	A,(_zh_fa_sh)
	OR	A
	JR	Z,62$
61$:	SRL	B
	RR	C
	DEC	A
	JR	NZ,61$
62$:
	LD	A,(HL)
	OR	B
	LD	(HL),A
	LD	A,C
	OR	A
	JR	Z,64$
	LD	A,(_s4_cnt)
	CP	#0x0C
	JR	NC,64$
	INC	HL
	LD	A,(HL)
	OR	C
	LD	(HL),A
	DEC	HL
64$:
	LD	BC,#0x000D
	ADD	HL,BC
	LD	A,(_zh_fa_row)
	DEC	A
	LD	(_zh_fa_row),A
	JR	NZ,60$
	POP	BC
	RET

; ============================================================================
;  _s4_stage_glyph12: Composite 12-row x 2-byte 12px CJK glyph (_s4_src)
; ============================================================================
_s4_stage_glyph12::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	HL,#_s4_dst
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A

	LD	A,(_zh_fa_sh)
	OR	A
	JR	Z,70$
	CP	#0x04
	JR	Z,75$
	JP	80$

70$:
	LD	B,#0x0C
71$:
	LD	A,(DE)
	INC	DE
	OR	(HL)
	LD	(HL+),A
	LD	A,(_s4_cnt)
	CP	#0x0C
	JR	NC,72$
	LD	A,(DE)
	OR	(HL)
	LD	(HL),A
72$:
	INC	DE
	LD	A,L
	ADD	#0x0C
	LD	L,A
	JR	NC,73$
	INC	H
73$:
	DEC	B
	JR	NZ,71$
	POP	BC
	RET

75$:
	LD	A,#0x0C
	LD	(_zh_fa_row),A
76$:
	LD	A,(DE)
	INC	DE
	SWAP	A
	LD	B,A
	AND	#0x0F
	OR	(HL)
	LD	(HL+),A
	LD	A,B
	AND	#0xF0
	LD	B,A
	LD	A,(DE)
	INC	DE
	SWAP	A
	LD	C,A
	AND	#0x0F
	OR	B
	LD	B,A

	LD	A,(_s4_cnt)
	CP	#0x0C
	JR	NC,78$
	LD	A,(HL)
	OR	B
	LD	(HL+),A
	LD	A,(_s4_cnt)
	CP	#0x0B
	JR	NC,77$
	LD	A,C
	AND	#0xF0
	OR	(HL)
	LD	(HL),A
77$:
	DEC	HL
78$:
	LD	BC,#0x000C
	ADD	HL,BC
	LD	A,(_zh_fa_row)
	DEC	A
	LD	(_zh_fa_row),A
	JR	NZ,76$
	POP	BC
	RET

80$:
	LD	A,#0x0C
	LD	(_zh_fa_row),A
81$:
	LD	A,(DE)
	INC	DE
	LD	B,A
	LD	A,(DE)
	INC	DE
	LD	C,A
	OR	B
	JR	Z,86$
	XOR	A
	LD	(_zh_fa_lc),A
	LD	A,(_zh_fa_sh)
82$:
	SRL	B
	RR	C
	PUSH	AF
	LD	A,(_zh_fa_lc)
	RRA
	LD	(_zh_fa_lc),A
	POP	AF
	DEC	A
	JR	NZ,82$

	LD	A,(HL)
	OR	B
	LD	(HL+),A
	LD	A,(_s4_cnt)
	CP	#0x0C
	JR	NC,85$
	LD	A,(HL)
	OR	C
	LD	(HL+),A
	LD	A,(_s4_cnt)
	CP	#0x0B
	JR	NC,84$
	LD	A,(_zh_fa_lc)
	OR	(HL)
	LD	(HL),A
84$:
	DEC	HL
85$:
	LD	BC,#0x000C
	ADD	HL,BC
	JR	87$
86$:
	LD	BC,#0x000D
	ADD	HL,BC
87$:
	LD	A,(_zh_fa_row)
	DEC	A
	LD	(_zh_fa_row),A
	JR	NZ,81$
	POP	BC
	RET

; ============================================================================
;  _s4_blast_pill9: Burst-write 9 scanlines x 4 tile columns (Cols 16..19)
; ============================================================================
_s4_blast_pill9::
	PUSH	BC
	LD	HL,#_s4_src
	LD	A,(HL+)
	LD	D,(HL)
	LD	E,A
	LD	A,#0x09
	LD	(_zh_fa_row),A
50$:
	CALL	s4_row_hl_y
	INC	H
	LD	B,#0x04
51$:
	LD	A,(DE)
	INC	DE
	LD	C,A
	LD	A,(DE)
	INC	DE
	PUSH	AF
	DI
52$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,52$
	LD	(HL),C
	INC	HL
	POP	AF
	LD	(HL),A
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	JR	NC,53$
	INC	H
53$:
	DEC	B
	JR	NZ,51$

	LD	HL,#_zh_fa_y
	INC	(HL)
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,50$
	POP	BC
	RET

; ============================================================================
;  Fast full-row fill (width 0..159)
; ============================================================================
_zh_fast_fill::
	PUSH	BC
	LD	A,(_zh_ff_p0)
	LD	D,A
	LD	A,(_zh_ff_p1)
	LD	E,A
	LD	A,(_zh_ff_y0)
	LD	C,A
ff_row:
	LD	B,#0x00
	LD	HL,#_zh_ytab2
	ADD	HL,BC
	ADD	HL,BC
	LD	A,(HL+)
	LD	H,(HL)
	LD	L,A
	LD	B,#0x14
ff_tile:
	DI
1$:	LDH	A,(rSTAT)
	AND	#0x02
	JR	NZ,1$
	LD	(HL),D
	INC	HL
	LD	(HL),E
	EI
	LD	A,L
	ADD	#0x0F
	LD	L,A
	JR	NC,2$
	INC	H
2$:
	DEC	B
	JR	NZ,ff_tile
	INC	C
	LD	A,(_zh_ff_y1)
	CP	C
	JR	NC,ff_row
	POP	BC
	RET

_zh_fast_hz::
	PUSH	BC
	LD	A,#0x01
	LD	(_zh_fa_hz),A
	LD	HL,#_zh_gbuf
	LD	D,H
	LD	E,L
	JR	zh_init

_zh_fast_ascii::
	PUSH	BC
	XOR	A
	LD	(_zh_fa_hz),A
	LD	A,(_zh_fa_off)
	LD	E,A
	LD	A,(_zh_fa_off+1)
	LD	D,A
	LD	HL,#_ASC_DATA
	ADD	HL,DE
	LD	D,H
	LD	E,L

zh_init:
	LD	A,(_zh_fa_x)
	AND	#0x07
	LD	(_zh_fa_sh),A
	LD	A,#0x0C
	LD	(_zh_fa_row),A
zh_loop:
	CALL	zh_one_row
	LD	HL,#_zh_fa_row
	DEC	(HL)
	JR	NZ,zh_loop
	POP	BC
	RET

zh_one_row:
	CALL	s4_row_hl_y
	LD	A,(_zh_fa_x)
	AND	#0xF8
	LD	C,A
	LD	B,#0x00
	ADD	HL,BC
	ADD	HL,BC
	PUSH	HL

	LD	A,(DE)
	LD	B,A
	LD	C,#0x00
	LD	A,(_zh_fa_sh)
	OR	A
	JR	Z,30$
31$:	SRL	B
	RR	C
	DEC	A
	JR	NZ,31$
30$:
	WR_OR_B
	DEC	HL
	LD	A,C
	LD	(_zh_fa_lc),A

	LD	A,(_zh_fa_hz)
	OR	A
	JR	Z,32$
	INC	DE
	LD	A,(DE)
	LD	B,A
	LD	C,#0x00
	LD	A,(_zh_fa_sh)
	OR	A
	JR	Z,33$
34$:	SRL	B
	RR	C
	DEC	A
	JR	NZ,34$
33$:
	JR	35$
32$:	XOR	A
	LD	B,A
	LD	C,A
35$:
	LD	A,(_zh_fa_lc)
	OR	B
	LD	B,A

	POP	HL
	LD	A,B
	OR	C
	JR	Z,38$
	HL_ADD_16
	WR_OR_B
	DEC	HL
	HL_ADD_16
	WR_OR_C
38$:
	INC	DE
	LD	HL,#_zh_fa_y
	INC	(HL)
	RET
