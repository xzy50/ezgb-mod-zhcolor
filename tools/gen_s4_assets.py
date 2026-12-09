#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Generate Fusion Pixel Font (12px & 10px) and finalized Scheme 4 v5
graphics assets for EZ-Flash Junior mod-1.06 (LANG=zh):
- Variant 2 (改款二) elongated 27px right tabs (+1px wider: xr=156/154, +1px 3px gap,
  fixed bottom-left active seam at x=126 across 29 scanlines)
- Crisp 12x12 square tab icons (1px gap to top border & 1px gap to 10px label):
  * 12x12 Warm-Gold Folder
  * 12x12 True-Circle (正圆) Teal Clock
  * 12x12 True-Circle 8-Tooth 45-deg Equal-Spacing Violet Gear (齿轮款 B)
- Horizontal Standard SD Card (12x8 at y=131..138, 2px clear from top & bottom borders)
  + Redrawn linked bottom-bar mini icons (10x8 Folder, 9x9 True-Circle Clock,
    9x9 8-Tooth Equal-Spacing Mini Gear, 9x9 Mini Cart)
- 3D Golden Star list icon & SELECT/START colored keycap pills with darker body-color 3D bevels
"""
import os

FDIR = os.path.expanduser("~/tools/fusion-pixel-font")
BDF_12 = os.path.join(FDIR, "fusion-pixel-12px-monospaced-zh_hans.bdf")
BDF_10 = os.path.join(FDIR, "fusion-pixel-10px-monospaced-zh_hans.bdf")

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(HERE, "..", "source")
FONT_DIR = os.path.join(SRC_DIR, "font")


def load_bdf_all(path):
    ascent = 10
    glyphs = {}
    with open(path, "r", encoding="utf-8") as f:
        enc, dw, bbx, in_bmp, rows = None, 0, (0, 0, 0, 0), False, []
        for raw in f:
            line = raw.strip()
            if line.startswith("FONT_ASCENT "):
                ascent = int(line.split()[1])
            elif line.startswith("ENCODING "):
                enc = int(line.split()[1])
            elif line.startswith("DWIDTH "):
                dw = int(line.split()[1])
            elif line.startswith("BBX "):
                p = line.split()
                bbx = (int(p[1]), int(p[2]), int(p[3]), int(p[4]))
            elif line == "BITMAP":
                in_bmp, rows = True, []
            elif line == "ENDCHAR":
                if in_bmp and enc is not None and enc >= 0:
                    glyphs[enc] = (dw, bbx[0], bbx[1], bbx[2], bbx[3], rows)
                in_bmp, enc = False, None
            elif in_bmp:
                rows.append((int(line, 16), len(line) * 4))
    return ascent, glyphs


def render_1bit_box(ascent, g, w_box, h_box):
    out = [0] * h_box
    if not g:
        return out
    dw, bw, bh, bx, by, rows = g
    top_y = ascent - (by + bh)
    for r_idx, (val, bit_w) in enumerate(rows):
        py = top_y + r_idx
        if 0 <= py < h_box:
            for c_idx in range(bw):
                if (val >> (bit_w - 1 - c_idx)) & 1:
                    px = bx + c_idx
                    if 0 <= px < w_box:
                        out[py] |= (1 << (w_box - 1 - px))
    return out


def zh_glyph_sim(c1, c2):
    code = (c1 << 8) | c2
    table = [
        (0xF1BC, 21, 0xF1, 0xBC),
        (0xEAA4, 20, 0xEA, 0xA4),
        (0xE2EA, 19, 0xE2, 0xEA),
        (0xDBD2, 18, 0xDB, 0xD2),
        (0xD4BA, 17, 0xD4, 0xBA),
        (0xCDA2, 16, 0xCD, 0xA2),
        (0xC5E8, 15, 0xC5, 0xE8),
        (0xBED0, 14, 0xBE, 0xD0),
        (0xB7B8, 13, 0xB7, 0xB8),
        (0xB0A0, 12, 0xB0, 0xA0),
        (0xA8B9, 11, 0xA8, 0xB9),
        (0xA1A0, 10, 0xA1, 0xA1),
    ]
    for base, pg, b1, b2 in table:
        if code >= base:
            loc = ((c1 - b1) * 94 + (c2 - b2)) & 0xFFFF
            return pg, (loc * 24) & 0xFFFF
    return 0, 0xFFFF


def rgb555_word(r8, g8, b8):
    r = max(0, min(31, round(r8 * 31 / 255)))
    g = max(0, min(31, round(g8 * 31 / 255)))
    b = max(0, min(31, round(b8 * 31 / 255)))
    return r | (g << 5) | (b << 10)


MINI_GLYPHS = {
    "S": ["111", "100", "111", "001", "111"],
    "E": ["111", "100", "110", "100", "111"],
    "L": ["100", "100", "100", "100", "111"],
    "C": ["111", "100", "100", "100", "111"],
    "T": ["111", "010", "010", "010", "010"],
    "A": ["0110", "1001", "1111", "1001", "1001"],
    "R": ["1110", "1001", "1110", "1001", "1001"],
    "B": ["1110", "1001", "1110", "1001", "1110"],
}


def make_pill_codes(label, min_width=0):
    cols = []
    for idx, ch in enumerate(label):
        g = MINI_GLYPHS[ch]
        gw = len(g[0])
        for c in range(gw):
            cols.append([g[r][c] for r in range(5)])
        if idx + 1 < len(label):
            cols.append(["0"] * 5)
    text_w = len(cols)
    total_w = max(min_width, text_w + 4)
    left_pad = (total_w - text_w) // 2

    rows = []
    rows.append("." + "F" * (total_w - 2) + ".")
    for r in range(5):
        line = ["F"] * total_w
        for cx in range(text_w):
            if cols[cx][r] == "1":
                line[left_pad + cx] = "W"
        rows.append("".join(line))
    rows.append("F" * total_w)
    rows.append("D" * total_w)
    rows.append("." + "D" * (total_w - 2) + ".")
    return rows


def make_hint_text_spr24(asc10, g10, label_str):
    """Render 2-char 10px Fusion Pixel string (20x10) into 24x10 OAM Color-3 bitmap."""
    grid = [["."] * 24 for _ in range(10)]
    tx = 0
    for ch in label_str:
        rows16 = render_1bit_box(asc10, g10.get(ord(ch)), 16, 10)
        for r in range(10):
            bits = rows16[r]
            for c in range(10):
                if (bits >> (15 - c)) & 1 and tx + c < 24:
                    grid[r][tx + c] = "3"
        tx += 10
    return ["".join(row) for row in grid]


def pack_8x16_sprites(rows_2bit, force_cols=0):
    h = len(rows_2bit)
    w = max(force_cols, max(len(r) for r in rows_2bit))
    blobs = []
    for tcol in range(0, w, 8):
        tile_bytes = []
        non_empty = False
        for r in range(16):
            p0, p1 = 0, 0
            if r < h:
                row_s = rows_2bit[r]
                for c in range(8):
                    sc = tcol + c
                    if sc < len(row_s) and row_s[sc] in "123":
                        v = int(row_s[sc])
                        non_empty = True
                        if v & 1:
                            p0 |= (0x80 >> c)
                        if v & 2:
                            p1 |= (0x80 >> c)
            tile_bytes.extend([p0, p1])
        if non_empty or force_cols:
            blobs.append(tile_bytes)
    return blobs


def pack_bg_icon(rows_2bit):
    """Pack <=16px wide 2bpp BG icon with transparency mask: 6 bytes/row."""
    out = []
    for row_s in rows_2bit:
        mask = 0
        p0 = 0
        p1 = 0
        for c, ch in enumerate(row_s):
            if ch in "0123":
                v = int(ch)
                bit = 1 << (15 - c)
                mask |= bit
                if v & 1:
                    p0 |= bit
                if v & 2:
                    p1 |= bit
        out.extend([
            (mask >> 8) & 0xFF, mask & 0xFF,
            (p0 >> 8) & 0xFF,   p0 & 0xFF,
            (p1 >> 8) & 0xFF,   p1 & 0xFF,
        ])
    return len(rows_2bit), out


def pack_col16_19_pill(pill_codes, x_in_128=2):
    cmap = {".": 1, "W": 0, "F": 2, "D": 3}
    out = []
    for r in range(9):
        full32 = ["."] * 32
        prow = pill_codes[r]
        for i, ch in enumerate(prow):
            if 0 <= x_in_128 + i < 32:
                full32[x_in_128 + i] = ch
        for t in range(4):
            p0, p1 = 0, 0
            for c in range(8):
                v = cmap[full32[t * 8 + c]]
                if v & 1:
                    p0 |= (0x80 >> c)
                if v & 2:
                    p1 |= (0x80 >> c)
            out.extend([p0, p1])
    assert len(out) == 72
    return out


def build_tab_slice_29(asc10, g10, label_str, is_act):
    """
    Pre-bake 29 scanlines (y = y0 .. y0+28, where y1 = y0+26, 27px tall tab + 2px shadow)
    across x = 128..159 (Cols 16..19 = 32px = 4 tiles * 2 planes = 8 bytes/scanline -> 232B)
    plus Col 15 RMW bits (x = 126..127 -> 58B), featuring:
      - +1px wider right edge (xr = 156 active, 154 inactive)
      - 12x12 square icon slot at y0+2..y0+13 (1px gap to top border & 1px gap to text)
      - 10px Fusion Pixel label at y0+15..y0+24
      - Fixed bottom-left seam at x=126: y1+1..y1+2 stay Color 3 (ink) even when active!
    """
    grid = [[1] * 34 for _ in range(29)]  # x_rel 0..33 corresponds to screen x = 126..159!

    def fill_rect(x0, y0, x1, y1, col):
        for yy in range(max(0, y0), min(29, y1 + 1)):
            for xx in range(max(0, x0 - 126), min(34, x1 - 126 + 1)):
                grid[yy][xx] = col

    def put_px(x, y, col):
        if 0 <= y < 29 and 126 <= x <= 159:
            grid[y][x - 126] = col

    y0 = 0
    y1 = 26
    xr = 156 if is_act else 154

    # 2px bottom & right drop shadow (Color 2, tucked to x=127 so x=126 stays solid ink!)
    fill_rect(127, y1 + 1, xr - 1, y1 + 1, 2)
    fill_rect(128, y1 + 2, xr - 2, y1 + 2, 2)
    put_px(xr, y1, 2)
    fill_rect(xr + 1, y0 + 2, xr + 1, y1 - 1, 2)

    # Interior fill (Color 0)
    fill_rect(127, y0 + 1, xr - 2, y1 - 1, 0)
    fill_rect(127, y0 + 2, xr - 1, y1 - 2, 0)

    # Rounded 1px ink border (Color 3)
    fill_rect(127, y0, xr - 2, y0, 3)
    fill_rect(127, y1, xr - 2, y1, 3)
    fill_rect(xr, y0 + 2, xr, y1 - 2, 3)
    put_px(xr - 1, y0 + 1, 3)
    put_px(xr - 1, y1 - 1, 3)

    # Seam at x=126 (Left Main Window right vertical border — NEVER broken below y1!)
    fill_rect(126, y0, 126, 28, 3)
    if is_act:
        fill_rect(126, y0 + 1, 126, y1 - 1, 0)
        put_px(126, y0, 3)
        put_px(126, y1, 3)

    # Composite 10px Fusion Pixel label at (cx - 10, y0 + 15) -> 1px below 12x12 icon!
    cx = 141 if is_act else 140
    tx = cx - 10
    ty = y0 + 15
    for ch in label_str:
        rows16 = render_1bit_box(asc10, g10.get(ord(ch)), 16, 10)
        for r in range(10):
            bits = rows16[r]
            for c in range(10):
                if (bits >> (15 - c)) & 1:
                    put_px(tx + c, ty + r, 3)
        tx += 10

    col16_19 = []
    col15_rmw = []
    for yy in range(29):
        p0_15, p1_15 = 0, 0
        for bit_idx, x_idx in ((1, 0), (0, 1)):
            v = grid[yy][x_idx]
            if v & 1:
                p0_15 |= (1 << bit_idx)
            if v & 2:
                p1_15 |= (1 << bit_idx)
        col15_rmw.extend([p0_15, p1_15])

        for t in range(4):
            p0, p1 = 0, 0
            for c in range(8):
                v = grid[yy][2 + t * 8 + c]
                if v & 1:
                    p0 |= (0x80 >> c)
                if v & 2:
                    p1 |= (0x80 >> c)
            col16_19.extend([p0, p1])

    assert len(col16_19) == 232 and len(col15_rmw) == 58
    return col16_19, col15_rmw


def main():
    print("Loading Fusion Pixel 12px & 10px BDFs...")
    asc12, g12 = load_bdf_all(BDF_12)
    asc10, g10 = load_bdf_all(BDF_10)

    # 1. Build hzk12_0.bin .. hzk12_11.bin
    banks = [bytearray(16384) for _ in range(12)]
    count_hz = 0
    for c1 in range(0xA1, 0xF8):
        for c2 in range(0xA1, 0xFF):
            pg, off = zh_glyph_sim(c1, c2)
            if pg < 10 or off + 24 > 16384:
                continue
            raw_gb = bytes([c1, c2])
            try:
                ch = raw_gb.decode("gbk")
            except UnicodeDecodeError:
                continue
            rows16 = render_1bit_box(asc12, g12.get(ord(ch)), 16, 12)
            b_idx = pg - 10
            for r in range(12):
                banks[b_idx][off + r * 2]     = (rows16[r] >> 8) & 0xFF
                banks[b_idx][off + r * 2 + 1] = rows16[r] & 0xFF
            count_hz += 1

    for i, data in enumerate(banks):
        with open(os.path.join(FONT_DIR, f"hzk12_{i}.bin"), "wb") as f:
            f.write(data)
    print(f"Wrote 12 hzk12_*.bin files ({count_hz} 12px glyphs).")

    # 2. Build source/asc12x6.c
    asc_lines = [
        "/* Generated from TakWolf/fusion-pixel-font (12px monospaced) */",
        "#include <gb/gb.h>",
        "",
        "const UINT8 ASC_DATA[1536] = {",
    ]
    for code in range(128):
        rows8 = render_1bit_box(asc12, g12.get(code) if 0x20 <= code <= 0x7E else None, 8, 12)
        hex_s = ",".join(f"0x{v:02X}" for v in rows8)
        asc_lines.append(f"  {hex_s}, /* {code:3d} */")
    asc_lines.append("};")
    with open(os.path.join(SRC_DIR, "asc12x6.c"), "w", encoding="utf-8") as f:
        f.write("\n".join(asc_lines) + "\n")

    # 3. Build 10px ASCII + 10px Chinese UI & Common Folder Name Glyphs
    asc10_bytes = []
    for code in range(0x20, 0x7F):
        rows8 = render_1bit_box(asc10, g10.get(code), 8, 10)
        asc10_bytes.extend(rows8)

    ui10_chars = set(
        "卡文件最近设置打开切换菜单确定返回选游戏阅读文档存档管理共项页空无记录目录状态系统版本保存取消星标快启时钟"
        "角色扮演动作冒险射击格斗体育益智策略音乐桌面赛车模拟合集汉化经典全集中文日版美版欧版口袋妖怪宝可梦马力欧塞尔达恶魔城卡比勇者"
    )
    hz10_raw = []
    for ch in ui10_chars:
        gb = ch.encode("gbk")
        if len(gb) == 2:
            rows16 = render_1bit_box(asc10, g10.get(ord(ch)), 16, 10)
            b20 = []
            for r in range(10):
                b20.append((rows16[r] >> 8) & 0xFF)
                b20.append(rows16[r] & 0xFF)
            hz10_raw.append(((gb[0] << 8) | gb[1], gb[0], gb[1], ch, b20))
    hz10_raw.sort(key=lambda t: t[0])

    # 4. Finalized v5 Palettes (Variant 2 + Gear Option B + Colored 3D Pill Shadows)
    outer_bg       = rgb555_word(232, 230, 224)
    shadow_g       = rgb555_word(192, 190, 182)
    panel_w        = rgb555_word(253, 251, 246)
    mist_teal      = rgb555_word(212, 232, 234)
    tab_sand       = rgb555_word(222, 215, 200)
    ink            = rgb555_word(36, 32, 28)
    white          = rgb555_word(255, 255, 255)
    sel_green      = rgb555_word(82, 148, 92)
    dark_sel_green = rgb555_word(44, 92, 52)
    st_amber       = rgb555_word(196, 124, 60)
    dark_st_amber  = rgb555_word(128, 72, 28)

    bgp = [
        # BGP 0: Left Main Window & Active Right Tab
        [panel_w, outer_bg, shadow_g, ink],
        # BGP 1: List Folder & 3D Star Icon (Warm Gold)
        [panel_w, rgb555_word(252, 230, 152), rgb555_word(222, 174, 84), ink],
        # BGP 2: List .gb / TXT Steel-Blue Cartridge
        [panel_w, rgb555_word(224, 240, 252), rgb555_word(128, 168, 208), ink],
        # BGP 3: List .gbc Berry-Purple Cartridge
        [panel_w, rgb555_word(240, 232, 252), rgb555_word(160, 136, 208), ink],
        # BGP 4: Bottom Mist-Teal Bar & Subpage Capsule Header
        [mist_teal, outer_bg, shadow_g, ink],
        # BGP 5: Inactive Right Sidebar Tabs
        [tab_sand, outer_bg, shadow_g, ink],
        # BGP 6: Bottom-Right Equal-Width SELECT Green Pill (with Darker Green 3D Bottom Shadow!)
        [white, outer_bg, sel_green, dark_sel_green],
        # BGP 7: Bottom-Right Equal-Width START Amber Pill (with Darker Amber 3D Bottom Shadow!)
        [white, outer_bg, st_amber, dark_st_amber],
    ]

    obp = [
        # OBP 0: Teal '>' Chevron Cursor
        [0, rgb555_word(88, 176, 184), rgb555_word(52, 136, 146), rgb555_word(28, 92, 104)],
        # OBP 1: 3D Warm-Gold Folder (12x12 Right Tab & 10x8 Subfolder Bottom Bar Icon)
        [0, rgb555_word(252, 236, 180), rgb555_word(224, 176, 92), rgb555_word(104, 72, 28)],
        # OBP 2: 3D True-Circle Teal Clock (12x12 Right Tab & 9x9 Recent/Clock Bottom Bar Icon)
        [0, rgb555_word(250, 253, 253), rgb555_word(92, 170, 188), rgb555_word(36, 92, 108)],
        # OBP 3: Crisp 8-Tooth Equal-Spacing Violet Gear B (12x12 Right Tab & 9x9 Settings Bar Icon)
        [0, rgb555_word(236, 220, 254), rgb555_word(156, 126, 200), rgb555_word(80, 54, 114)],
        # OBP 4: Coral-Red [A] Keycap Pill
        [0, white, rgb555_word(200, 76, 84), rgb555_word(132, 42, 48)],
        # OBP 5: Steel-Blue [B] Keycap Pill & Mini-Cart
        [0, white, rgb555_word(76, 132, 184), rgb555_word(42, 82, 124)],
        # OBP 6: Bottom-Right "切换" & "菜单" Crisp Ink Text Sprites (Color 3 = ink)
        [0, white, st_amber, ink],
        # OBP 7: Horizontal Gold-Pin Standard SD Card (12x8)
        [0, rgb555_word(252, 224, 112), rgb555_word(92, 146, 170), rgb555_word(36, 60, 76)],
    ]

    ICON_ARROW_2BPP = [
        "13....",
        "113...",
        ".113..",
        "..113.",
        "...123",
        "..223.",
        ".223..",
        "223...",
        "23....",
    ]

    # 12x12 Full Square Tab Icons (Variant 2 + Gear Option B!)
    ICON_TAB_FOLDER_2BPP = [
        ".33333......",
        "3111113.....",
        "31222213333.",
        "311111111113",
        "312222222223",
        "312222222223",
        "312222222223",
        "312222222223",
        "312222222223",
        "312222222223",
        "322222222223",
        ".3333333333.",
    ]

    # 12x12 True-Circle (正圆) Clock
    ICON_TAB_CLOCK_2BPP = [
        "....3333....",
        "..33111233..",
        ".3111311123.",
        ".3111311123.",
        "311113111123",
        "311113111123",
        "311113333123",
        "321111111223",
        ".3111111223.",
        ".3211112223.",
        "..33222233..",
        "....3333....",
    ]

    # 12x12 True-Circle 8-Tooth 45-deg Equal-Spacing Gear (齿轮款 B!)
    ICON_TAB_GEAR6_2BPP = [
        "....3333....",
        ".33.3113.33.",
        ".3131112323.",
        "..31111223..",
        "331133332233",
        "31113..32223",
        "31123..32223",
        "332233332233",
        "..31222223..",
        ".3232222323.",
        ".33.3223.33.",
        "....3333....",
    ]

    # 12x8 Horizontal Standard SD Card with top-right 45-deg chamfer & gold pins (Variant 2)
    SPR_SD_CARD = [
        ".333333333..",
        "32222222123.",
        "321112222223",
        "321112221223",
        "321112222223",
        "322222221223",
        "322222222223",
        ".3333333333.",
    ]

    # 10x8 Linked Mini Folder (2px clear from y=128 & y=141)
    SPR_MINI_DIR = [
        ".3333.....",
        "311113333.",
        "3111111113",
        "3122222223",
        "3122222223",
        "3122222223",
        "3222222223",
        ".33333333.",
    ]

    # 9x9 True-Circle Linked Mini Clock
    SPR_MINI_CLK = [
        "...333...",
        "..31123..",
        ".3113123.",
        "311131123",
        "311133323",
        "311111223",
        ".3211223.",
        "..32223..",
        "...333...",
    ]

    # 9x9 True-Circle 8-Tooth Equal-Spacing Linked Mini Gear (齿轮款 B!)
    SPR_MINI_GEAR = [
        "...333...",
        ".3.313.3.",
        "..31123..",
        "331132233",
        "3113.3223",
        "332232233",
        "..32223..",
        ".3.323.3.",
        "...333...",
    ]

    # 9x9 Linked Mini Game Cartridge
    SPR_MINI_CART = [
        ".333333..",
        "31111123.",
        "313232223",
        "311111223",
        "312111223",
        "312122223",
        "312111223",
        "322222223",
        ".3333333.",
    ]

    cmap_oam = {".": ".", "W": "1", "F": "2", "D": "3"}
    pill_a_codes = make_pill_codes("A", min_width=10)
    pill_b_codes = make_pill_codes("B", min_width=10)
    SPR_BADGE_A = ["".join(cmap_oam[c] for c in r) for r in pill_a_codes]
    SPR_BADGE_B = ["".join(cmap_oam[c] for c in r) for r in pill_b_codes]
    SPR_HINT_TAB  = make_hint_text_spr24(asc10, g10, "切换")
    SPR_HINT_MENU = make_hint_text_spr24(asc10, g10, "菜单")

    bg_pill_sel = pack_col16_19_pill(make_pill_codes("SELECT", min_width=27), x_in_128=2)
    bg_pill_st  = pack_col16_19_pill(make_pill_codes("START",  min_width=27), x_in_128=2)

    BG_LIST_FOLDER_2BPP = [
        ".3333......",
        "311113.....",
        "3122133333.",
        "31111111113",
        "31222222223",
        "31222222223",
        "31222222223",
        "31222222223",
        "32222222223",
        ".333333333.",
    ]
    BG_CART_2BPP = [
        ".33333333..",
        "3111111123.",
        "31232323223",
        "31111111223",
        "31211111223",
        "31213331223",
        "31212221223",
        "31211111223",
        "31222222223",
        "32222222223",
        ".333333333.",
    ]
    BG_STAR_2BPP = [
        ".....3.....",
        "....313....",
        "...31123...",
        "33331123333",
        ".311112223.",
        "..3111223..",
        "..3112223..",
        ".311232223.",
        ".3123.3223.",
        ".33.....33.",
    ]

    spr_defs = [
        ("ARROW",     ICON_ARROW_2BPP,      0),
        ("FOLDER",    ICON_TAB_FOLDER_2BPP, 0),
        ("CLOCK",     ICON_TAB_CLOCK_2BPP,  0),
        ("GEAR6",     ICON_TAB_GEAR6_2BPP,  0),
        ("BADGE_A",   SPR_BADGE_A,          0),
        ("BADGE_B",   SPR_BADGE_B,          0),
        ("SD_CARD",   SPR_SD_CARD,          0),
        ("MINI_DIR",  SPR_MINI_DIR,         0),
        ("MINI_CLK",  SPR_MINI_CLK,         0),
        ("MINI_GEAR", SPR_MINI_GEAR,        0),
        ("MINI_CART", SPR_MINI_CART,        0),
        ("HINT_TAB",  SPR_HINT_TAB,         24),
        ("HINT_MENU", SPR_HINT_MENU,        24),
    ]

    spr_flat = []
    spr_tile_idx = {}
    cur_tile = 0
    for name, bmp, fcols in spr_defs:
        blobs = pack_8x16_sprites(bmp, force_cols=fcols)
        if fcols == 24:
            assert len(blobs) == 3
        spr_tile_idx[name] = (cur_tile, len(blobs))
        for b in blobs:
            spr_flat.extend(b)
            cur_tile += 2

    _, bg_folder_data = pack_bg_icon(BG_LIST_FOLDER_2BPP)
    _, bg_cart_data   = pack_bg_icon(BG_CART_2BPP)
    _, bg_star_data   = pack_bg_icon(BG_STAR_2BPP)
    _, dmg_tab_folder = pack_bg_icon([r.replace("1", "0") for r in ICON_TAB_FOLDER_2BPP])
    _, dmg_tab_clock  = pack_bg_icon([r.replace("1", "0") for r in ICON_TAB_CLOCK_2BPP])
    _, dmg_tab_gear   = pack_bg_icon([r.replace("1", "0") for r in ICON_TAB_GEAR6_2BPP])
    _, dmg_badge_a    = pack_bg_icon([r.replace("1", "0") for r in SPR_BADGE_A])
    _, dmg_badge_b    = pack_bg_icon([r.replace("1", "0") for r in SPR_BADGE_B])
    _, dmg_sd_card    = pack_bg_icon([r.replace("1", "0") for r in SPR_SD_CARD])
    _, dmg_mini_dir   = pack_bg_icon([r.replace("1", "0") for r in SPR_MINI_DIR])
    _, dmg_mini_clk   = pack_bg_icon([r.replace("1", "0") for r in SPR_MINI_CLK])
    _, dmg_mini_gear  = pack_bg_icon([r.replace("1", "0") for r in SPR_MINI_GEAR])
    _, dmg_mini_cart  = pack_bg_icon([r.replace("1", "0") for r in SPR_MINI_CART])

    def make_row_icon_slice(packed_6, y_off, rows):
        out = [0] * 48
        for r in range(rows):
            p0_16 = ((packed_6[r * 6 + 2] << 8) | packed_6[r * 6 + 3]) >> 3
            p1_16 = ((packed_6[r * 6 + 4] << 8) | packed_6[r * 6 + 5]) >> 3
            dy = y_off + r
            if 0 <= dy < 12:
                out[dy * 4 + 0] = (p0_16 >> 8) & 0xFF
                out[dy * 4 + 1] = (p1_16 >> 8) & 0xFF
                out[dy * 4 + 2] = p0_16 & 0xFF
                out[dy * 4 + 3] = p1_16 & 0xFF
        return out

    row_slice_empty  = [0] * 48
    row_slice_folder = make_row_icon_slice(bg_folder_data, 1, 10)
    row_slice_cart   = make_row_icon_slice(bg_cart_data, 0, 11)
    row_slice_star   = make_row_icon_slice(bg_star_data, 1, 10)

    tab_slices_flat = []
    tab_col15_flat  = []
    for ti, lbl in enumerate(("文件", "最近", "设置")):
        for is_act in (0, 1):
            c16, c15 = build_tab_slice_29(asc10, g10, lbl, bool(is_act))
            tab_slices_flat.extend(c16)
            tab_col15_flat.extend(c15)
    assert len(tab_slices_flat) == 6 * 232 and len(tab_col15_flat) == 6 * 58

    bgp_bytes = []
    for pal in bgp:
        for w in pal:
            bgp_bytes.extend([w & 0xFF, (w >> 8) & 0xFF])
    obp_bytes = []
    for pal in obp:
        for w in pal:
            obp_bytes.extend([w & 0xFF, (w >> 8) & 0xFF])

    hdr = [
        "#ifndef S4_ASSETS_H",
        "#define S4_ASSETS_H",
        "#include <gb/gb.h>",
        "",
        f"#define S4_SPR_TILES_COUNT {cur_tile}U",
        f"#define S4_HZ10_COUNT      {len(hz10_raw)}U",
    ]
    for name, (t0, cnt) in spr_tile_idx.items():
        hdr.append(f"#define S4_TILE_{name:10s} 0x{t0:02X}U  /* {cnt} 8x16 sprite(s) */")
    hdr.extend([
        "",
        "typedef struct {",
        "    UINT8 c1;",
        "    UINT8 c2;",
        "    UINT8 rows[20];",
        "} s4_hz10_t;",
        "",
        "extern const UINT8 S4_BGP_DATA[64];",
        "extern const UINT8 S4_OBP_DATA[64];",
        f"extern const UINT8 S4_SPR_DATA[{len(spr_flat)}];",
        "extern const UINT8 S4_ASC10[950];",
        f"extern const s4_hz10_t S4_HZ10[{len(hz10_raw)}];",
        f"extern const UINT8 S4_BG_FOLDER[{len(bg_folder_data)}];",
        f"extern const UINT8 S4_BG_CART[{len(bg_cart_data)}];",
        f"extern const UINT8 S4_BG_STAR[{len(bg_star_data)}];",
        "extern const UINT8 S4_ROW_SLICE_EMPTY[48];",
        "extern const UINT8 S4_ROW_SLICE_FOLDER[48];",
        "extern const UINT8 S4_ROW_SLICE_CART[48];",
        "extern const UINT8 S4_ROW_SLICE_STAR[48];",
        "extern const UINT8 S4_BG_PILL_SEL[72];",
        "extern const UINT8 S4_BG_PILL_ST[72];",
        "extern const UINT8 S4_TAB_SLICES[1392];",
        "extern const UINT8 S4_TAB_COL15[348];",
        f"extern const UINT8 S4_DMG_TAB_FOLDER[{len(dmg_tab_folder)}];",
        f"extern const UINT8 S4_DMG_TAB_CLOCK[{len(dmg_tab_clock)}];",
        f"extern const UINT8 S4_DMG_TAB_GEAR[{len(dmg_tab_gear)}];",
        f"extern const UINT8 S4_DMG_BADGE_A[{len(dmg_badge_a)}];",
        f"extern const UINT8 S4_DMG_BADGE_B[{len(dmg_badge_b)}];",
        f"extern const UINT8 S4_DMG_SD_CARD[{len(dmg_sd_card)}];",
        f"extern const UINT8 S4_DMG_MINI_DIR[{len(dmg_mini_dir)}];",
        f"extern const UINT8 S4_DMG_MINI_CLK[{len(dmg_mini_clk)}];",
        f"extern const UINT8 S4_DMG_MINI_GEAR[{len(dmg_mini_gear)}];",
        f"extern const UINT8 S4_DMG_MINI_CART[{len(dmg_mini_cart)}];",
        "",
        "#endif",
    ])
    with open(os.path.join(SRC_DIR, "s4_assets.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(hdr) + "\n")

    def fmt_arr(name, arr):
        out = [f"const UINT8 {name}[{len(arr)}] = {{"]
        for i in range(0, len(arr), 16):
            chunk = ",".join(f"0x{b:02X}" for b in arr[i:i+16])
            out.append(f"  {chunk},")
        out.append("};")
        return "\n".join(out)

    c_lines = [
        "/* Generated assets for finalized Scheme 4 v5 (Bank 2, co-located with ui_zh.c!) */",
        "#include <gb/gb.h>",
        "#include \"s4_assets.h\"",
        "#pragma bank 2",
        "",
        fmt_arr("S4_SPR_DATA", spr_flat),
        "",
        fmt_arr("S4_ROW_SLICE_EMPTY", row_slice_empty),
        fmt_arr("S4_ROW_SLICE_FOLDER", row_slice_folder),
        fmt_arr("S4_ROW_SLICE_CART", row_slice_cart),
        fmt_arr("S4_ROW_SLICE_STAR", row_slice_star),
        fmt_arr("S4_BG_PILL_SEL", bg_pill_sel),
        fmt_arr("S4_BG_PILL_ST", bg_pill_st),
        fmt_arr("S4_DMG_TAB_FOLDER", dmg_tab_folder),
        fmt_arr("S4_DMG_TAB_CLOCK", dmg_tab_clock),
        fmt_arr("S4_DMG_TAB_GEAR", dmg_tab_gear),
        fmt_arr("S4_DMG_BADGE_A", dmg_badge_a),
        fmt_arr("S4_DMG_BADGE_B", dmg_badge_b),
        fmt_arr("S4_DMG_SD_CARD", dmg_sd_card),
        fmt_arr("S4_DMG_MINI_DIR", dmg_mini_dir),
        fmt_arr("S4_DMG_MINI_CLK", dmg_mini_clk),
        fmt_arr("S4_DMG_MINI_GEAR", dmg_mini_gear),
        fmt_arr("S4_DMG_MINI_CART", dmg_mini_cart),
    ]
    with open(os.path.join(SRC_DIR, "s4_assets.c"), "w", encoding="utf-8") as f:
        f.write("\n".join(c_lines) + "\n")

    b1_lines = [
        "/* Generated Bank-1 palettes & 10px CJK glyph table */",
        fmt_arr("S4_BGP_DATA", bgp_bytes),
        "",
        fmt_arr("S4_OBP_DATA", obp_bytes),
        "",
        f"const s4_hz10_t S4_HZ10[{len(hz10_raw)}] = {{",
    ]
    for _, c1, c2, ch, b20 in hz10_raw:
        bs = ",".join(f"0x{x:02X}" for x in b20)
        b1_lines.append(f"  {{ 0x{c1:02X}, 0x{c2:02X}, {{ {bs} }} }},")
    b1_lines.append("};")
    with open(os.path.join(SRC_DIR, "s4_assets_b1.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(b1_lines) + "\n")

    inc_lines = [
        "/* Generated Bank-0 zero-flicker 29-scanline sidebar tab slices & 10px ASCII font */",
        fmt_arr("S4_TAB_SLICES", tab_slices_flat),
        "",
        fmt_arr("S4_TAB_COL15", tab_col15_flat),
        "",
        fmt_arr("S4_ASC10", asc10_bytes),
    ]
    with open(os.path.join(SRC_DIR, "s4_tab_home.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(inc_lines) + "\n")
    print(f"Wrote source/s4_assets.h and source/s4_assets.c ({cur_tile} sprite tiles, {len(hz10_raw)} 10px CJK glyphs).")


if __name__ == "__main__":
    main()
