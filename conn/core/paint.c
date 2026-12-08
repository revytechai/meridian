// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>

#include "conn_core.h"
#include "font_atlas.h"

#define PAD 24
#define CH  27

#define CW_NUM 66
#define CW_DEN 5

INTN  conn_col_x(INTN col) { return (PAD * CW_DEN + col * CW_NUM + 2) / CW_DEN; }
INTN  conn_row_y(INTN row) { return PAD + row * CH; }
UINTN conn_text_width(VOID)  { return (UINTN)(conn_col_x(CONN_COLS) + PAD); }
UINTN conn_text_height(VOID) { return (UINTN)(PAD + CONN_ROWS * CH + PAD); }

static UINT32 isqrt32(UINT64 v) {
    UINT64 x = v, r = 0, b = (UINT64)1 << 62;
    while (b > x) b >>= 2;
    while (b) {
        if (x >= r + b) { x -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return (UINT32)r;
}

static inline VOID put_rgb(EFI_GRAPHICS_OUTPUT_BLT_PIXEL *p,
                           UINT32 r, UINT32 g, UINT32 b) {
    p->Red = (UINT8)r; p->Green = (UINT8)g; p->Blue = (UINT8)b; p->Reserved = 0;
}

static inline VOID blend_px(EFI_GRAPHICS_OUTPUT_BLT_PIXEL *d,
                            ConnColor src, UINT32 cov) {
    UINT32 a = (CONN_A(src) * cov) / 255u;
    if (a == 0) return;
    UINT32 ia = 255u - a;
    put_rgb(d,
            (CONN_R(src) * a + d->Red   * ia) / 255u,
            (CONN_G(src) * a + d->Green * ia) / 255u,
            (CONN_B(src) * a + d->Blue  * ia) / 255u);
}

VOID conn_clear(ConnSurface *s, ConnColor c) {
    UINTN n = s->w * s->h;
    for (UINTN i = 0; i < n; i++) put_rgb(&s->px[i], CONN_R(c), CONN_G(c), CONN_B(c));
}

VOID conn_fill_rect(ConnSurface *s, INTN x, INTN y, INTN w, INTN h, ConnColor c) {
    INTN x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    INTN x1 = x + w, y1 = y + h;
    if (x1 > (INTN)s->w) x1 = (INTN)s->w;
    if (y1 > (INTN)s->h) y1 = (INTN)s->h;
    UINT32 a = CONN_A(c);
    for (INTN yy = y0; yy < y1; yy++) {
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL *row = s->px + (UINTN)yy * s->w;
        for (INTN xx = x0; xx < x1; xx++) {
            if (a == 0xFF) put_rgb(&row[xx], CONN_R(c), CONN_G(c), CONN_B(c));
            else           blend_px(&row[xx], c, 255);
        }
    }
}

static INTN glyph_index(UINT32 cp) {
    if (cp == 0x20) return -1;
    for (INTN i = 0; i < CONN_GLYPH_COUNT; i++)
        if (conn_glyph_cp[i] == cp) return i;
    return -1;
}

VOID conn_draw_glyph(ConnSurface *s, INTN x, INTN y, UINT32 cp,
                     BOOLEAN bold, ConnColor ink) {
    INTN gi = glyph_index(cp);
    if (gi < 0) return;
    const unsigned char *cell = conn_glyph_alpha[bold ? 1 : 0][gi];
    for (INTN gy = 0; gy < CONN_CELL_H; gy++) {
        INTN py = y + gy;
        if (py < 0 || py >= (INTN)s->h) continue;
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL *row = s->px + (UINTN)py * s->w;
        const unsigned char *src = cell + (UINTN)gy * CONN_CELL_W;
        for (INTN gx = 0; gx < CONN_CELL_W; gx++) {
            UINT32 cov = src[gx];
            if (!cov) continue;
            INTN px = x + gx;
            if (px < 0 || px >= (INTN)s->w) continue;
            blend_px(&row[px], ink, cov);
        }
    }
}

VOID conn_scanlines(ConnSurface *s, UINT32 opacity_255) {
    ConnColor band = CONN_RGBA(0, 0, 0, opacity_255);
    for (INTN y = 0; y < (INTN)s->h; y += 4)
        conn_fill_rect(s, 0, y, (INTN)s->w, 2, band);
}

VOID conn_vignette(ConnSurface *s, UINT32 max_opacity_255) {
    INTN cx = (INTN)s->w / 2, cy = (INTN)s->h / 2;
    INTN rmax = cx > cy ? cx : cy;
    INTN r0 = (rmax * 58) / 100;
    INTN span = rmax - r0;
    if (span <= 0) return;
    for (INTN y = 0; y < (INTN)s->h; y++) {
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL *row = s->px + (UINTN)y * s->w;
        for (INTN x = 0; x < (INTN)s->w; x++) {
            INTN dx = x - cx, dy = y - cy;
            INTN r = (INTN)isqrt32((UINT64)(dx * dx) + (UINT64)(dy * dy));
            if (r <= r0) continue;
            INTN t = r - r0; if (t > span) t = span;
            UINT32 a = (UINT32)((t * (INTN)max_opacity_255) / span);
            blend_px(&row[x], CONN_RGBA(0, 0, 0, a), 255);
        }
    }
}


// Theme colours and the EFI console colours they land on, sorted by colour.
// Each entry is 0xRRGGBBPP: the colour, then PP = (text colour << 4) | fill
// colour, both CONN_EFI_* values (the comment names them). Console fills are
// 0..7 only, so the gray text colours use light gray as their fill. A colour
// not listed is light gray text on black. One literal per row, because the
// duplicate scanner counts every token of a table of structs.
#define EFI_MAP_PAIR_MASK 0xFFu
#define EFI_MAP_FG_SHIFT 4
#define EFI_MAP_FG_MASK 0xFu
#define EFI_MAP_BG_MASK 0x7u
#define EFI_MAP_RGB_SHIFT 8

static const UINT32 efi_map[] = {
    0x00000000, // 000000: black text, black fill
    0x00529B91, // 00529B: lblue text, blue fill
    0x0A0A0A00, // 0A0A0A: black text, black fill
    0x0B121200, // 0B1212: black text, black fill
    0x0F172A00, // 0F172A: black text, black fill
    0x12102400, // 121024: black text, black fill
    0x12472D22, // 12472D: green text, green fill
    0x1E293B77, // 1E293B: lgray text, lgray fill
    0x22D3EEB3, // 22D3EE: lcyan text, cyan fill
    0x2B255211, // 2B2552: blue text, blue fill
    0x33190066, // 331900: brown text, brown fill
    0x4488CC91, // 4488CC: lblue text, blue fill
    0x66CCCCB3, // 66CCCC: lcyan text, cyan fill
    0x6B728080, // 6B7280: dgray text, black fill
    0x6C8AE091, // 6C8AE0: lblue text, blue fill
    0x7788DD91, // 7788DD: lblue text, blue fill
    0x7CA4BDB3, // 7CA4BD: lcyan text, cyan fill
    0x80808087, // 808080: dgray text, lgray fill
    0x8E8E8E87, // 8E8E8E: dgray text, lgray fill
    0x99CCEEB3, // 99CCEE: lcyan text, cyan fill
    0x99DDBBA2, // 99DDBB: lgreen text, green fill
    0x9CA3AF77, // 9CA3AF: lgray text, lgray fill
    0x9DA5C977, // 9DA5C9: lgray text, lgray fill
    0xA6C1D6B3, // A6C1D6: lcyan text, cyan fill
    0xB9C0CC70, // B9C0CC: lgray text, black fill
    0xC8DEECF7, // C8DEEC: white text, lgray fill
    0xCC3333C4, // CC3333: lred text, red fill
    0xCC6677C4, // CC6677: lred text, red fill
    0xCC99CCD5, // CC99CC: lmagenta text, magenta fill
    0xD32F2FC4, // D32F2F: lred text, red fill
    0xD8D8D877, // D8D8D8: lgray text, lgray fill
    0xDD8899D5, // DD8899: lmagenta text, magenta fill
    0xDDBB33E6, // DDBB33: yellow text, brown fill
    0xF4EFE2F7, // F4EFE2: white text, lgray fill
    0xF5A623E6, // F5A623: yellow text, brown fill
    0xFF4500C4, // FF4500: lred text, red fill
    0xFF7A00E6, // FF7A00: yellow text, brown fill
    0xFF8866C4, // FF8866: lred text, red fill
    0xFF9933E6, // FF9933: yellow text, brown fill
    0xFFC845E6, // FFC845: yellow text, brown fill
    0xFFCC66E6, // FFCC66: yellow text, brown fill
    0xFFCC99E6, // FFCC99: yellow text, brown fill
    0xFFFBC7E6, // FFFBC7: yellow text, brown fill
    0xFFFFFFF7, // FFFFFF: white text, lgray fill
};

static UINT32 efi_lookup(ConnColor c, UINT8 *fg, UINT8 *bg) {
    UINT32 rgb = c & 0x00FFFFFFu;
    for (UINTN i = 0; i < sizeof efi_map / sizeof efi_map[0]; i++) {
        if ((efi_map[i] >> EFI_MAP_RGB_SHIFT) != rgb) continue;
        *fg = (UINT8)((efi_map[i] >> EFI_MAP_FG_SHIFT) & EFI_MAP_FG_MASK);
        *bg = (UINT8)(efi_map[i] & EFI_MAP_BG_MASK);
        return 1;
    }
    return 0;
}

UINT8 conn_efi_fg(ConnColor c) {
    UINT8 fg, bg;
    return efi_lookup(c, &fg, &bg) ? fg : CONN_EFI_LGRAY;
}

UINT8 conn_efi_bg(ConnColor c) {
    UINT8 fg, bg;
    return efi_lookup(c, &fg, &bg) ? bg : CONN_EFI_BLACK;
}

UINT8 conn_efi_inverse_fg(UINT8 bg_index) {
    return bg_index == CONN_EFI_LGRAY ? CONN_EFI_BLACK : CONN_EFI_WHITE;
}

ConnColor conn_contrast(ConnColor fill) {

    UINT32 lum = 299u * CONN_R(fill) + 587u * CONN_G(fill) + 114u * CONN_B(fill);
    return lum > 150000u ? CONN_RGB(0x0A, 0x0A, 0x0A) : CONN_RGB(0xFF, 0xFF, 0xFF);
}
