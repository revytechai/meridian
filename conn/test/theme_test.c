// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// Themes: the eight role colours, the header wordmark, the art slot, and the
// 16-colour text-mode table every theme colour has to land in.

#include "conn_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "conn_test_helpers.h"

static int fails = 0;
#define CHECK(c, msg)                                                                      \
    do {                                                                                   \
        if (!(c)) {                                                                        \
            printf("  FAIL: %s\n", msg);                                                   \
            fails++;                                                                       \
        }                                                                                  \
    } while (0)

static BOOLEAN rgb_is(ConnColor c, UINT32 r, UINT32 g, UINT32 b)
{
    return CONN_R(c) == r && CONN_G(c) == g && CONN_B(c) == b;
}

static UINTN count_rgb_in_rect(const ConnSurface *s, INTN x, INTN y, INTN w, INTN h,
                               UINT32 r, UINT32 g, UINT32 b)
{
    UINTN n = 0;
    for (INTN yy = y; yy < y + h && yy < (INTN)s->h; yy++) {
        for (INTN xx = x; xx < x + w && xx < (INTN)s->w; xx++) {
            const EFI_GRAPHICS_OUTPUT_BLT_PIXEL *p = &s->px[(UINTN)yy * s->w + (UINTN)xx];
            if (p->Red == r && p->Green == g && p->Blue == b) n++;
        }
    }
    return n;
}

// The upstream three must not move: NVRAM keeps a theme index, so their ids
// stay 0..2, and their new roles repeat the colours they already drew with.
static void test_registration(void)
{
    CHECK(CONN_THEME_ATARI == 0 && CONN_THEME_PDP == 1 && CONN_THEME_C64 == 2,
          "upstream theme ids stay 0,1,2");
    CHECK(CONN_THEME_CLOUDBSD == 3, "CloudBSD is appended after the upstream three");
#ifndef CONN_TEST_EXPECT_CLOUDBSD
    CHECK(CONN_DEFAULT_THEME_ID == CONN_THEME_ATARI,
          "the build-time default stays the upstream default");
#endif
    // gmake themetest builds this file a second time with
    // -DCONN_DEFAULT_THEME=CLOUDBSD -DCONN_TEST_EXPECT_CLOUDBSD to prove the
    // release-build option moves the default.
#ifdef CONN_TEST_EXPECT_CLOUDBSD
    CHECK(CONN_DEFAULT_THEME_ID == CONN_THEME_CLOUDBSD,
          "CONN_DEFAULT_THEME=CLOUDBSD makes CloudBSD the build default");
#endif
    CHECK(conn_themes[CONN_THEME_ATARI] == &CONN_TXT_ATARI, "index 0 is ATARI");
    CHECK(conn_themes[CONN_THEME_PDP] == &CONN_TXT_PDP, "index 1 is PDP");
    CHECK(conn_themes[CONN_THEME_C64] == &CONN_TXT_C64, "index 2 is C64");
    CHECK(conn_themes[CONN_THEME_CLOUDBSD] != NULL &&
              strcmp(conn_themes[CONN_THEME_CLOUDBSD]->name, "CloudBSD") == 0,
          "index 3 is CloudBSD");
}

static void test_upstream_roles(void)
{
    const ConnTextTheme *up[3] = {&CONN_TXT_ATARI, &CONN_TXT_PDP, &CONN_TXT_C64};
    for (int i = 0; i < 3; i++) {
        const ConnTextTheme *th = up[i];
        CHECK((th->sel_bg & 0x00FFFFFFu) == (th->frame & 0x00FFFFFFu),
              "upstream sel_bg repeats the frame colour it used to fill with");
        CHECK((th->index & 0x00FFFFFFu) == (th->frame & 0x00FFFFFFu),
              "upstream index repeats the frame colour it used to number with");
        CHECK((th->alert & 0x00FFFFFFu) == (th->hi & 0x00FFFFFFu),
              "upstream alert repeats the hi colour it used to warn with");
        CHECK(th->wordmark_art == NULL && th->wordmark[0].text == NULL && th->tagline == NULL,
              "upstream themes print no wordmark");
        CHECK(th->splash == NULL, "upstream themes carry no art");
    }
    CHECK(rgb_is(CONN_TXT_ATARI.bg, 0x02, 0x12, 0x0A) && rgb_is(CONN_TXT_ATARI.hi, 0xA8, 0xFF, 0xC6),
          "ATARI palette is untouched");
    CHECK(rgb_is(CONN_TXT_PDP.text, 0xFF, 0xA5, 0x00), "PDP palette is untouched");
    CHECK(rgb_is(CONN_TXT_C64.bg, 0x00, 0x00, 0xAA), "C64 palette is untouched");
}

static void test_cloudbsd_palette(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL) {
        CHECK(0, "CloudBSD theme exists");
        return;
    }
    CHECK(rgb_is(th->bg, 0x0F, 0x17, 0x2A), "CloudBSD bg #0f172a");
    CHECK(rgb_is(th->frame, 0x00, 0x52, 0x9B), "CloudBSD frame #00529B");
    CHECK(rgb_is(th->text, 0xFF, 0xFF, 0xFF), "CloudBSD text #FFFFFF");
    CHECK(rgb_is(th->dim, 0x9C, 0xA3, 0xAF), "CloudBSD dim #9ca3af");
    CHECK(rgb_is(th->hi, 0x22, 0xD3, 0xEE), "CloudBSD hi #22d3ee");
    CHECK(rgb_is(th->sel_bg, 0x1E, 0x29, 0x3B), "CloudBSD sel_bg #1e293b");
    CHECK(rgb_is(th->index, 0x22, 0xD3, 0xEE), "CloudBSD index #22d3ee");
    CHECK(rgb_is(th->alert, 0xD3, 0x2F, 0x2F), "CloudBSD alert #D32F2F");
    CHECK(th->accents == FALSE, "CloudBSD does not use per-entry OS accents");
    CHECK(th->crt == FALSE, "CloudBSD is flat: no scanlines, no vignette");
}

static void test_cloudbsd_wordmark(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL) {
        CHECK(0, "CloudBSD theme exists");
        return;
    }
    CHECK(th->wordmark_art == NULL, "CloudBSD wordmark is text, not an image");
    CHECK(th->wordmark[0].text != NULL && strcmp(th->wordmark[0].text, "Cloud") == 0,
          "wordmark part 1 is \"Cloud\"");
    CHECK((th->wordmark[0].ink & 0x00FFFFFFu) == (th->text & 0x00FFFFFFu),
          "\"Cloud\" prints in the text colour");
    CHECK(th->wordmark[1].text != NULL && strcmp(th->wordmark[1].text, "BSD") == 0,
          "wordmark part 2 is \"BSD\"");
    CHECK((th->wordmark[1].ink & 0x00FFFFFFu) == (th->hi & 0x00FFFFFFu),
          "\"BSD\" prints in the hi colour");
    CHECK(th->wordmark[2].text == NULL, "CloudBSD wordmark has two parts");
    CHECK(th->tagline == NULL, "CloudBSD prints no tagline");
}

// Every art grid has to be a rectangle of palette keys: a row of the wrong
// width or a key with no ink would silently draw nothing.
static void test_cloudbsd_art(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL || th->splash == NULL) {
        CHECK(0, "CloudBSD carries a splash mark");
        return;
    }
    const ConnArt *art = th->splash;
    CHECK(art->cols == 32 && art->rows == 32, "splash grid is 32x32");
    CHECK(art->scale == 3 && art->col == 50 && art->row == 18,
          "splash sits bottom right of the menu pane at 3x");
    CHECK(strlen(art->keys) <= CONN_ART_INKS, "palette fits the ink table");
    BOOLEAN widths_ok = TRUE, keys_ok = TRUE, inks_ok = TRUE;
    for (UINTN r = 0; r < art->rows; r++) {
        if (art->grid[r] == NULL || strlen(art->grid[r]) != art->cols) widths_ok = FALSE;
        if (art->grid[r] == NULL) continue;
        for (UINTN c = 0; c < art->cols; c++) {
            char k = art->grid[r][c];
            if (k == '.') continue;
            if (strchr(art->keys, k) == NULL) keys_ok = FALSE;
        }
    }
    for (UINTN i = 0; i < strlen(art->keys); i++) {
        if (CONN_A(art->ink[i]) != 0xFF) inks_ok = FALSE;
    }
    CHECK(widths_ok, "every splash row is exactly 32 wide");
    CHECK(keys_ok, "every splash key has an ink");
    CHECK(inks_ok, "every splash ink is opaque");
    CHECK(rgb_is(art->ink[0], 0x1E, 0x29, 0x3B), "splash ink 0 is slate #1e293b");
    CHECK(rgb_is(art->ink[1], 0x33, 0x41, 0x55), "splash ink 1 is the bevel #334155");
    CHECK(rgb_is(art->ink[2], 0x00, 0x52, 0x9B), "splash ink 2 is brand blue #00529B");
    CHECK(rgb_is(art->ink[3], 0x22, 0xD3, 0xEE), "splash ink 3 is cyan #22d3ee");
    CHECK(rgb_is(art->ink[4], 0xFF, 0xFF, 0xFF), "splash ink 4 is white #FFFFFF");
}

static void test_header(void)
{
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);

    CHECK(g.cell[1][3].ch == 'C' && g.cell[1][3].bold &&
              (g.cell[1][3].fg & 0x00FFFFFFu) == (th->text & 0x00FFFFFFu),
          "CloudBSD wordmark starts at col 3 in the text colour");
    CHECK(g.cell[1][8].ch == 'B' && (g.cell[1][8].fg & 0x00FFFFFFu) == (th->hi & 0x00FFFFFFu),
          "\"BSD\" follows in the hi colour");
    CHECK(g.cell[1][12].ch == 'B' && !g.cell[1][12].bold,
          "BOOT MANAGER follows the wordmark");
    CHECK(g.cell[1][33].ch == 0x20, "a themed header drops the theme-name label");

    conn_build_text_grid(&g, &l, &model, &CONN_TXT_ATARI);
    CHECK(g.cell[1][3].ch == 'M', "an unbranded header still says MERIDIAN");
    CHECK(g.cell[1][12].ch == 'B', "and BOOT MANAGER still starts at col 12");
    CHECK(g.cell[1][33].ch == 'A', "and the theme name still sits at col 33");
}

static void test_entry_roles(void)
{
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);

    CHECK((g.cell[4][10].bg & 0x00FFFFFFu) == (th->sel_bg & 0x00FFFFFFu),
          "the selected row is filled with sel_bg");
    CHECK((g.cell[4][10].fg & 0x00FFFFFFu) == (conn_contrast(th->sel_bg) & 0x00FFFFFFu),
          "selected-row text takes the contrasting ink");
    CHECK((g.cell[5][2].fg & 0x00FFFFFFu) == (th->index & 0x00FFFFFFu),
          "unselected menu numbers use the index colour");
    CHECK((g.cell[5][5].fg & 0x00FFFFFFu) == (th->text & 0x00FFFFFFu),
          "unselected labels use the text colour");

    model.ui.status = CONN_UI_LAUNCH_FAILED;
    conn_build_text_grid(&g, &l, &model, th);
    CHECK((g.cell[CONN_ROWS - 2][CONN_COLS - 16].fg & 0x00FFFFFFu) ==
              (th->alert & 0x00FFFFFFu),
          "a launch failure prints in the alert colour");

    conn_build_text_grid(&g, &l, &model, &CONN_TXT_ATARI);
    CHECK((g.cell[CONN_ROWS - 2][CONN_COLS - 16].fg & 0x00FFFFFFu) ==
              (CONN_TXT_ATARI.hi & 0x00FFFFFFu),
          "ATARI still warns in its hi colour");
}

static void test_art_gate(void)
{
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);
    CHECK(g.draw_art, "the menu grid may draw art");

    model.ui.saver_active = TRUE;
    conn_build_text_grid(&g, &l, &model, th);
    CHECK(!g.draw_art, "the screensaver never draws art");

    conn_grid_clear(&g, th);
    CHECK(!g.draw_art, "a widget grid never draws art");
}

// Art draws only where the grid is empty, so a full menu hides the splash and
// a short one shows it. The bevel ink #334155 is used by nothing else on the
// CloudBSD screen, which makes it a clean witness.
static void test_art_pixels(void)
{
    ConnEntryList l;
    ConnModel model;
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL || th->splash == NULL) {
        CHECK(0, "CloudBSD carries a splash mark");
        return;
    }

    UINTN w = conn_text_width(), h = conn_text_height();
    ConnSurface s = {calloc(w * h, sizeof(EFI_GRAPHICS_OUTPUT_BLT_PIXEL)), w, h};
    if (s.px == NULL) {
        CHECK(0, "surface allocation");
        return;
    }

    const ConnArt *art = th->splash;
    INTN x0 = conn_col_x(art->col), y0 = conn_row_y(art->row);
    INTN side = (INTN)(art->cols * art->scale);

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_render_to_surface(&s, &l, &model, th);
    CHECK(count_rgb_in_rect(&s, x0, y0, side, side, 0x33, 0x41, 0x55) > 0,
          "a short menu shows the splash mark");

    mklist(&l, 18);
    conn_model_init(&model, &l);
    conn_render_to_surface(&s, &l, &model, th);
    CHECK(count_rgb_in_rect(&s, x0, y0, side, side, 0x33, 0x41, 0x55) == 0,
          "a full menu hides the splash mark instead of drawing over entries");

    free(s.px);
}

static void test_efi_table(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL) {
        CHECK(0, "CloudBSD theme exists");
        return;
    }
    CHECK(conn_efi_fg(th->bg) == CONN_EFI_BLACK && conn_efi_bg(th->bg) == CONN_EFI_BLACK,
          "#0f172a maps to black");
    CHECK(conn_efi_fg(th->frame) == CONN_EFI_LBLUE && conn_efi_bg(th->frame) == CONN_EFI_BLUE,
          "#00529B maps to the blue pair");
    CHECK(conn_efi_fg(th->text) == CONN_EFI_WHITE && conn_efi_bg(th->text) == CONN_EFI_LGRAY,
          "#FFFFFF maps to white text on light gray");
    CHECK(conn_efi_fg(th->dim) == CONN_EFI_LGRAY && conn_efi_bg(th->dim) == CONN_EFI_LGRAY,
          "#9ca3af maps to light gray (a console background is 0..7)");
    CHECK(conn_efi_fg(th->hi) == CONN_EFI_LCYAN && conn_efi_bg(th->hi) == CONN_EFI_CYAN,
          "#22d3ee maps to the cyan pair");
    CHECK(conn_efi_fg(th->sel_bg) == CONN_EFI_LGRAY && conn_efi_bg(th->sel_bg) == CONN_EFI_LGRAY,
          "#1e293b maps to light gray (a console background is 0..7)");
    CHECK(conn_efi_fg(th->alert) == CONN_EFI_LRED && conn_efi_bg(th->alert) == CONN_EFI_RED,
          "#D32F2F maps to the red pair");
    CHECK(conn_efi_inverse_fg(conn_efi_bg(th->sel_bg)) == CONN_EFI_BLACK,
          "the selection bar is black on light gray in text mode");
    CHECK(conn_efi_bg(th->sel_bg) <= CONN_EFI_LGRAY && conn_efi_bg(th->alert) <= CONN_EFI_LGRAY,
          "no theme colour asks for a console background above 7");
}

// HackMiami: the official wordmark image and the year mark printed
// literally as "%27" (brand rule 1): percent sign, then 27.
static void test_hackmiami(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_HACKMIAMI];
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;

    CHECK(strcmp(th->name, "HackMiami") == 0, "index 4 is HackMiami");
    CHECK(rgb_is(th->bg, 0x00, 0x00, 0x00) && rgb_is(th->frame, 0x80, 0x80, 0x80) &&
              rgb_is(th->text, 0xD8, 0xD8, 0xD8) && rgb_is(th->dim, 0x8E, 0x8E, 0x8E) &&
              rgb_is(th->hi, 0xFF, 0x7A, 0x00) && rgb_is(th->sel_bg, 0x33, 0x19, 0x00),
          "HackMiami palette is black, steel grey and orange");
    CHECK(th->crt == TRUE && th->accents == FALSE, "HackMiami keeps the CRT pass, no OS accents");
    CHECK(th->splash == NULL, "HackMiami draws no hand-made mark, only the official wordmark");

    const ConnImage *img = th->wordmark_art;
    CHECK(img != NULL && img->w == 145 && img->h == 24, "the wordmark image is 145x24");
    if (img == NULL) return;
    UINTN px = 0, records = 0;
    for (UINTN i = 0; i + CONN_IMAGE_RECORD <= img->rle_len; i += CONN_IMAGE_RECORD) {
        CHECK(img->rle[i] > 0, "every run is at least one pixel");
        px += img->rle[i];
        records++;
    }
    CHECK(px == img->w * img->h, "the runs cover the image exactly");
    CHECK(img->rle_len == records * CONN_IMAGE_RECORD, "no partial record at the end");

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);
    UINTN title = 3 + th->wordmark_art_cols + 1;
    CHECK(th->wordmark[0].text == NULL, "the image is the wordmark: no text stands in for it");
    CHECK(g.cell[1][3].ch == 0x20 && g.cell[1][3 + th->wordmark_art_cols - 1].ch == 0x20,
          "the cells under the image are left blank for it");
    CHECK(g.cell[1][title].ch == 'B', "BOOT MANAGER follows the image");
    CHECK(th->tagline != NULL && strcmp(th->tagline, "%27") == 0, "the tagline is %27 literally");
    CHECK(g.cell[1][title + 21].ch == '%' && g.cell[1][title + 22].ch == '2' &&
              g.cell[1][title + 23].ch == '7',
          "the year mark is printed as %27 in the header");

    UINTN w = conn_text_width(), h = conn_text_height();
    ConnSurface s = {calloc(w * h, sizeof(EFI_GRAPHICS_OUTPUT_BLT_PIXEL)), w, h};
    if (s.px == NULL) {
        CHECK(0, "surface allocation");
        return;
    }
    // The CRT pass would dim the corner this image sits in; the image itself is
    // what is under test, so draw it with the pass off.
    ConnTextTheme flat = *th;
    flat.crt = FALSE;
    conn_render_to_surface(&s, &l, &model, &flat);
    INTN x0 = conn_col_x(3), y0 = conn_row_y(1);
    INTN wide = (INTN)img->w;
    // The ring and the "Miami" letters are orange; the "Hack" letters are white.
    // Anything not black on the black ground is image.
    UINTN lit = (UINTN)wide * 27 - count_rgb_in_rect(&s, x0, y0, wide, 27, 0x00, 0x00, 0x00);
    UINTN white = count_rgb_in_rect(&s, x0, y0, wide, 27, 0xFF, 0xFF, 0xFF);
    CHECK(lit > 200, "the wordmark image draws its ring and letters");
    CHECK(white > 20, "the wordmark image draws its white letters");
    free(s.px);
}

int main(void)
{
    test_registration();
    test_upstream_roles();
    test_cloudbsd_palette();
    test_cloudbsd_wordmark();
    test_cloudbsd_art();
    test_header();
    test_entry_roles();
    test_art_gate();
    test_art_pixels();
    test_efi_table();
    test_hackmiami();

    if (fails == 0)
        printf("PASS  theme_test (roles, wordmark, art, text-mode table, HackMiami)\n");
    else
        printf("FAIL  theme_test: %d assertion(s)\n", fails);
    return fails == 0 ? 0 : 1;
}
