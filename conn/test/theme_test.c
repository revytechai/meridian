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

// The header is the second grid row. Cols are CONN_HEADER_BRAND_COL, the
// wordmark, one blank cell, the title, CONN_HEADER_LABEL_GAP cells, the tagline.
#define HEADER_ROW 1
// Where a menu row keeps its parts: any cell of the row, the number, the label.
#define ENTRY_ANY_COL 10
#define ENTRY_INDEX_COL 2
#define ENTRY_LABEL_COL 5
#define MERIDIAN_NAME "MERIDIAN"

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
    const ConnTextTheme *up[] = {&CONN_TXT_ATARI, &CONN_TXT_PDP, &CONN_TXT_C64};
    for (UINTN i = 0; i < ARRAY_SIZE(up); i++) {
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

// The eight colour roles, as 0xRRGGBB in struct order: bg frame text dim hi
// sel_bg index alert.
static void check_roles(const ConnTextTheme *th, const UINT32 want[CONN_ROLE_COUNT], const char *who)
{
    const ConnColor got[CONN_ROLE_COUNT] = {th->bg,     th->frame,  th->text,  th->dim,
                              th->hi,     th->sel_bg, th->index, th->alert};
    BOOLEAN ok = TRUE;
    for (UINTN i = 0; i < CONN_ROLE_COUNT; i++)
        if ((got[i] & 0x00FFFFFFu) != want[i]) ok = FALSE;
    CHECK(ok, who);
}

// A baked image has to be a whole number of records whose runs cover exactly
// w*h pixels, or it would silently draw a torn picture.
static void check_image(const ConnImage *img, UINTN w, UINTN h, const char *who)
{
    UINTN px = 0;
    BOOLEAN runs_ok = TRUE;
    CHECK(img->w == w && img->h == h, who);
    CHECK(img->rle_len % CONN_IMAGE_RECORD == 0, "the image has no partial record");
    for (UINTN i = 0; i + CONN_IMAGE_RECORD <= img->rle_len; i += CONN_IMAGE_RECORD) {
        if (img->rle[i] == 0) runs_ok = FALSE;
        px += img->rle[i];
    }
    CHECK(runs_ok, "every run is at least one pixel");
    CHECK(px == img->w * img->h, "the runs cover the image exactly");
}

// A splash mark is 96 pixels high: 32x32 art drawn at 3x, or the orb head baked to fit.
#define MARK_SIDE 96
#define ORB_WIDTH 103

static void test_cloudbsd_art(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_CLOUDBSD];
    if (th == NULL || th->splash == NULL) {
        CHECK(0, "CloudBSD carries a splash mark");
        return;
    }
    check_image(th->splash, ORB_WIDTH, MARK_SIDE, "the CloudBSD orb head is 103x96");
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

    const INTN brand = CONN_HEADER_BRAND_COL;
    const INTN bsd = brand + (INTN)strlen("Cloud");
    const INTN title = bsd + (INTN)strlen("BSD") + 1;
    const ConnCell *row = g.cell[HEADER_ROW];
    CHECK(row[brand].ch == 'C' && row[brand].bold &&
              (row[brand].fg & 0x00FFFFFFu) == (th->text & 0x00FFFFFFu),
          "CloudBSD wordmark starts at the brand col in the text colour");
    CHECK(row[bsd].ch == 'B' && (row[bsd].fg & 0x00FFFFFFu) == (th->hi & 0x00FFFFFFu),
          "\"BSD\" follows in the hi colour");
    CHECK(row[title].ch == 'B' && !row[title].bold, "BOOT MANAGER follows the wordmark");
    CHECK(row[title + CONN_HEADER_LABEL_GAP].ch == 0x20,
          "a themed header drops the theme-name label");

    conn_build_text_grid(&g, &l, &model, &CONN_TXT_ATARI);
    const INTN plain_title = brand + (INTN)strlen(MERIDIAN_NAME) + 1;
    CHECK(row[brand].ch == 'M', "an unbranded header still says MERIDIAN");
    CHECK(row[plain_title].ch == 'B', "and BOOT MANAGER still follows it");
    CHECK(row[plain_title + CONN_HEADER_LABEL_GAP].ch == 'A',
          "and the theme name still sits a label gap after it");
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

    const ConnCell *selected = g.cell[CONN_MENU_FIRST_ROW];
    const ConnCell *next = g.cell[CONN_MENU_FIRST_ROW + 1];
    CHECK((selected[ENTRY_ANY_COL].bg & 0x00FFFFFFu) == (th->sel_bg & 0x00FFFFFFu),
          "the selected row is filled with sel_bg");
    CHECK((selected[ENTRY_ANY_COL].fg & 0x00FFFFFFu) == (conn_contrast(th->sel_bg) & 0x00FFFFFFu),
          "selected-row text takes the contrasting ink");
    CHECK((next[ENTRY_INDEX_COL].fg & 0x00FFFFFFu) == (th->index & 0x00FFFFFFu),
          "unselected menu numbers use the index colour");
    CHECK((next[ENTRY_LABEL_COL].fg & 0x00FFFFFFu) == (th->text & 0x00FFFFFFu),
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
// a short one shows it. Anything that is not the ground colour inside the
// splash rectangle is the mark, because nothing else sits there.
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

    INTN x0 = conn_col_x(CONN_SPLASH_COL), y0 = conn_row_y(CONN_SPLASH_ROW);
    INTN side = (INTN)th->splash->w;
    UINTN area = th->splash->w * th->splash->h;
    UINT32 bg_r = CONN_R(th->bg), bg_g = CONN_G(th->bg), bg_b = CONN_B(th->bg);

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_render_to_surface(&s, &l, &model, th);
    CHECK(area - count_rgb_in_rect(&s, x0, y0, side, (INTN)th->splash->h, bg_r, bg_g, bg_b) > 0,
          "a short menu shows the splash mark");

    mklist(&l, 18);
    conn_model_init(&model, &l);
    conn_render_to_surface(&s, &l, &model, th);
    CHECK(count_rgb_in_rect(&s, x0, y0, side, (INTN)th->splash->h, bg_r, bg_g, bg_b) == area,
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
    CHECK(conn_efi_fg(th, th->bg) == CONN_EFI_BLACK && conn_efi_bg(th, th->bg) == CONN_EFI_BLACK,
          "#0f172a maps to black");
    CHECK(conn_efi_fg(th, th->frame) == CONN_EFI_LBLUE && conn_efi_bg(th, th->frame) == CONN_EFI_BLUE,
          "#00529B maps to the blue pair");
    CHECK(conn_efi_fg(th, th->text) == CONN_EFI_WHITE && conn_efi_bg(th, th->text) == CONN_EFI_LGRAY,
          "#FFFFFF maps to white text on light gray");
    CHECK(conn_efi_fg(th, th->dim) == CONN_EFI_LGRAY && conn_efi_bg(th, th->dim) == CONN_EFI_LGRAY,
          "#9ca3af maps to light gray (a console background is 0..7)");
    CHECK(conn_efi_fg(th, th->hi) == CONN_EFI_LCYAN && conn_efi_bg(th, th->hi) == CONN_EFI_CYAN,
          "#22d3ee maps to the cyan pair");
    CHECK(conn_efi_fg(th, th->sel_bg) == CONN_EFI_LGRAY && conn_efi_bg(th, th->sel_bg) == CONN_EFI_LGRAY,
          "#1e293b maps to light gray (a console background is 0..7)");
    CHECK(conn_efi_fg(th, th->alert) == CONN_EFI_LRED && conn_efi_bg(th, th->alert) == CONN_EFI_RED,
          "#D32F2F maps to the red pair");
    CHECK(conn_efi_inverse_fg(conn_efi_bg(th, th->sel_bg)) == CONN_EFI_BLACK,
          "the selection bar is black on light gray in text mode");
    CHECK(conn_efi_bg(th, th->sel_bg) <= CONN_EFI_LGRAY && conn_efi_bg(th, th->alert) <= CONN_EFI_LGRAY,
          "no theme colour asks for a console background above 7");
}

// A console background is 0..7; every colour of every theme must land on one.
static void test_efi_all_themes(void)
{
    for (UINTN i = 0; i < CONN_THEME_COUNT; i++) {
        const ConnTextTheme *th = conn_themes[i];
        const ConnColor role[] = {th->bg, th->frame, th->text, th->dim, th->hi,
                                  th->sel_bg, th->index, th->alert};
        BOOLEAN ok = TRUE;
        for (UINTN r = 0; r < sizeof role / sizeof role[0]; r++)
            if (conn_efi_bg(th, role[r]) > CONN_EFI_LGRAY) ok = FALSE;
        CHECK(ok, th->name);
    }
}

// Name, the eight roles and the CRT flag of a release theme; none uses OS accents.
static void check_theme(const ConnTextTheme *th, const char *name, const UINT32 want[CONN_ROLE_COUNT],
                        BOOLEAN crt)
{
    CHECK(strcmp(th->name, name) == 0, name);
    check_roles(th, want, name);
    CHECK(th->crt == crt && th->accents == FALSE, "CRT flag set as designed, no OS accents");
}

// BenderBSD: brushed steel, parchment eyes, green felt; visor-eyes mark.
static void test_benderbsd(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_BENDERBSD];
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;

    static const UINT32 roles[CONN_ROLE_COUNT] = {0x0B1212, 0xA6C1D6, 0xC8DEEC, 0x7CA4BD,
                                    0xFFFBC7, 0x12472D, 0xFF4500, 0xF5A623};
    check_theme(th, "BenderBSD", roles, TRUE);
    CHECK(th->wordmark_art == NULL && th->wordmark[2].text == NULL, "BenderBSD wordmark is text, two parts");
    CHECK(th->wordmark[0].text != NULL && strcmp(th->wordmark[0].text, "Bender") == 0 &&
              th->wordmark[1].text != NULL && strcmp(th->wordmark[1].text, "BSD") == 0,
          "the wordmark reads BenderBSD");
    if (th->splash == NULL) {
        CHECK(0, "BenderBSD carries a splash mark");
        return;
    }
    check_image(th->splash, MARK_SIDE, MARK_SIDE, "the BenderBSD mark is 96x96");

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);
    const INTN bsd = CONN_HEADER_BRAND_COL + (INTN)strlen("Bender");
    const INTN title = bsd + (INTN)strlen("BSD") + 1;
    const ConnCell *row = g.cell[HEADER_ROW];
    CHECK(row[CONN_HEADER_BRAND_COL].ch == 'B' && row[bsd].ch == 'B' && row[title].ch == 'B',
          "the wordmark starts at the brand col and BOOT MANAGER follows it");
    CHECK(row[title + CONN_HEADER_LABEL_GAP].ch == 'U', "the tagline UNIT 22 sits after the title");
}

// Wickvale: an original game theme, a lantern-lit pixel-quest realm.
static void test_wickvale(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_WICKVALE];
    static const UINT32 roles[CONN_ROLE_COUNT] = {0x121024, 0x6C8AE0, 0xF4EFE2, 0x9DA5C9,
                                    0xFFC845, 0x2B2552, 0x6C8AE0, 0xFFC845};
    check_theme(th, "Wickvale", roles, TRUE);
    CHECK(th->wordmark[0].text != NULL && strcmp(th->wordmark[0].text, "WICKVALE") == 0 &&
              th->wordmark[1].text == NULL,
          "the wordmark reads WICKVALE");
    CHECK(th->tagline != NULL && strcmp(th->tagline, "REALM") == 0, "the tagline is REALM");
    CHECK(th->splash != NULL, "Wickvale carries a splash mark");
    if (th->splash != NULL)
        check_image(th->splash, MARK_SIDE, MARK_SIDE, "the Wickvale mark is 96x96");
}

// The wordmark image is 145x24 pixels. Drawn in a header row, at least this
// many of its pixels are not the black ground (the ring and the letters), and
// at least this many are the white of the "Hack" letters.
#define WORDMARK_WIDTH 145
#define WORDMARK_HEIGHT 24
#define MIN_WORDMARK_INK_PIXELS 200
#define MIN_WORDMARK_WHITE_PIXELS 20
#define YEAR_MARK "%27"

// HackMiami: the official wordmark image and the year mark printed
// literally as "%27" (brand rule 1): percent sign, then 27.
static void test_hackmiami(void)
{
    const ConnTextTheme *th = conn_themes[CONN_THEME_HACKMIAMI];
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;

    static const UINT32 roles[CONN_ROLE_COUNT] = {0x000000, 0x808080, 0xD8D8D8, 0x8E8E8E,
                                    0xFF7A00, 0x331900, 0x8E8E8E, 0xFF7A00};
    check_theme(th, "HackMiami", roles, TRUE);
    CHECK(th->splash == NULL, "HackMiami draws no hand-made mark, only the official wordmark");

    const ConnImage *img = th->wordmark_art;
    CHECK(img != NULL, "HackMiami carries the wordmark image");
    if (img == NULL) return;
    check_image(img, WORDMARK_WIDTH, WORDMARK_HEIGHT, "the wordmark image is 145x24");

    mklist(&l, 3);
    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, th);
    const ConnCell *row = g.cell[HEADER_ROW];
    const UINTN last_under = CONN_HEADER_BRAND_COL + th->wordmark_art_cols - 1;
    const UINTN title = last_under + 2;
    CHECK(th->wordmark[0].text == NULL, "the image is the wordmark: no text stands in for it");
    CHECK(row[CONN_HEADER_BRAND_COL].ch == 0x20 && row[last_under].ch == 0x20,
          "the cells under the image are left blank for it");
    CHECK(row[title].ch == 'B', "BOOT MANAGER follows the image");
    CHECK(th->tagline != NULL && strcmp(th->tagline, YEAR_MARK) == 0, "the tagline is %27 literally");
    BOOLEAN printed = TRUE;
    for (UINTN i = 0; i < strlen(YEAR_MARK); i++)
        if (row[title + CONN_HEADER_LABEL_GAP + i].ch != (UINT32)YEAR_MARK[i]) printed = FALSE;
    CHECK(printed, "the year mark is printed as %27 in the header");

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
    INTN x0 = conn_col_x(CONN_HEADER_BRAND_COL), y0 = conn_row_y(HEADER_ROW);
    INTN wide = (INTN)img->w;
    INTN tall = conn_row_y(HEADER_ROW + 1) - y0;
    // The ring and the "Miami" letters are orange; the "Hack" letters are white.
    // Anything not black on the black ground is image.
    UINTN lit = (UINTN)(wide * tall) - count_rgb_in_rect(&s, x0, y0, wide, tall, 0x00, 0x00, 0x00);
    UINTN white = count_rgb_in_rect(&s, x0, y0, wide, tall, 0xFF, 0xFF, 0xFF);
    CHECK(lit > MIN_WORDMARK_INK_PIXELS, "the wordmark image draws its ring and letters");
    CHECK(white > MIN_WORDMARK_WHITE_PIXELS, "the wordmark image draws its white letters");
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
    test_benderbsd();
    test_wickvale();
    test_efi_all_themes();

    if (fails == 0)
        printf("PASS  theme_test (roles, wordmark, art, text-mode table, HackMiami, BenderBSD, Wickvale)\n");
    else
        printf("FAIL  theme_test: %d assertion(s)\n", fails);
    return fails == 0 ? 0 : 1;
}
