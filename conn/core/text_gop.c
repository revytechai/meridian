// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>

#include "conn_core.h"

#define CH 27

// Menu pane columns run 1..58; col 59 is the rail.
#define CONN_ART_PANE_END 59

static const char *strchr_key(const char *keys, char k) {
    for (; *keys != '\0'; keys++)
        if (*keys == k) return keys;
    return NULL;
}

// Alpha-blends an RGBA image with its top-left corner at (x,y).
static VOID draw_image(ConnSurface *s, INTN x, INTN y, const ConnImage *img) {
    UINTN px = 0, total = img->w * img->h;
    for (UINTN i = 0; i + CONN_IMAGE_RECORD <= img->rle_len && px < total;
         i += CONN_IMAGE_RECORD) {
        const UINT8 *rec = img->rle + i;
        UINTN run = rec[0];
        for (; run > 0 && px < total; run--, px++) {
            if (rec[4] == 0) continue;
            conn_fill_rect(s, x + (INTN)(px % img->w), y + (INTN)(px / img->w), 1, 1,
                           CONN_RGBA(rec[1], rec[2], rec[3], rec[4]));
        }
    }
}

// Art is decoration: it draws only when the menu pane rows it covers hold no
// entry, so a long list is never overdrawn.
static BOOLEAN art_rows_free(const ConnGrid *g, const ConnArt *art) {
    INTN rows = ((INTN)(art->rows * art->scale) + CH - 1) / CH;
    for (INTN row = art->row; row < art->row + rows; row++) {
        if (row < 0 || row >= CONN_ROWS) return FALSE;
        for (INTN col = 1; col < CONN_ART_PANE_END; col++) {
            const ConnCell *c = &g->cell[row][col];
            if (c->ch != 0x20 || CONN_A(c->bg) != 0) return FALSE;
        }
    }
    return TRUE;
}

static VOID draw_art(ConnSurface *s, const ConnArt *art) {
    INTN x0 = conn_col_x(art->col), y0 = conn_row_y(art->row);
    INTN sc = (INTN)art->scale;
    for (UINTN r = 0; r < art->rows; r++) {
        for (UINTN c = 0; c < art->cols; c++) {
            const char *hit;
            char k = art->grid[r][c];
            if (k == CONN_ART_NO_INK || (hit = strchr_key(art->keys, k)) == NULL) continue;
            conn_fill_rect(s, x0 + (INTN)c * sc, y0 + (INTN)r * sc, sc, sc,
                           art->ink[hit - art->keys]);
        }
    }
}

VOID conn_text_to_gop(ConnSurface *s, const ConnGrid *g, const ConnTextTheme *th) {
    conn_clear(s, th->bg);

    for (INTN row = 0; row < CONN_ROWS; row++) {
        INTN y = conn_row_y(row);
        for (INTN col = 0; col < CONN_COLS; col++) {
            const ConnCell *c = &g->cell[row][col];
            INTN x  = conn_col_x(col);
            INTN xw = conn_col_x(col + 1) - x;
            if (CONN_A(c->bg) != 0)
                conn_fill_rect(s, x, y, xw, CH, c->bg);
            if (c->ch != 0x20)
                conn_draw_glyph(s, x, y, c->ch, c->bold, c->fg);
        }
    }

    if (th->wordmark_art != NULL)
        draw_image(s, conn_col_x(CONN_HEADER_BRAND_COL),
                   conn_row_y(1) + ((INTN)CH - (INTN)th->wordmark_art->h) / 2, th->wordmark_art);
    if (g->draw_art && th->splash != NULL && art_rows_free(g, th->splash))
        draw_art(s, th->splash);

    if (th->crt) {
        conn_scanlines(s, 76);
        conn_vignette(s, 153);
    }
}

VOID conn_render_to_surface(ConnSurface *s, const ConnEntryList *list,
                            const ConnModel *model, const ConnTextTheme *th) {
    ConnGrid grid;
    conn_build_text_grid(&grid, list, model, th);
    conn_text_to_gop(s, &grid, th);
}
