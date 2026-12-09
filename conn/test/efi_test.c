// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// The 16-colour text-mode (EFI console) mapping. Each theme declares the
// console pair of each of its colour roles, so a new theme never edits the
// framework. This proves the three upstream themes (and the EFI theme) still
// get exactly the pairs the old framework colour switch gave them.

#include "conn_core.h"
#include <stdio.h>
#include <string.h>

static int fails = 0;
#define CHECK(c, msg)                                                                      \
    do {                                                                                   \
        if (!(c)) {                                                                        \
            printf("  FAIL: %s\n", msg);                                                   \
            fails++;                                                                       \
        }                                                                                  \
    } while (0)

#define UPSTREAM_THEMES 4
#define RGB_MASK 0x00FFFFFFu

// The framework switch as upstream shipped it (conn_efi_fg and conn_efi_bg):
// the colours it listed with their text and fill, light gray on black for the
// rest. The reference every upstream theme is held to.
typedef struct
{
    ConnColor colour;
    UINT8 fg, bg;
} OldCase;

#define OLD_BLACK CONN_HEX(0x000000)
#define OLD_INK CONN_HEX(0x0A0A0A)
#define OLD_WHITE CONN_HEX(0xFFFFFF)
#define OLD_LGRAY CONN_HEX(0xB9C0CC)
#define OLD_DGRAY CONN_HEX(0x6B7280)
#define OLD_FILL_NONE CONN_EFI_BLACK

static const OldCase old_table[] = {
    {OLD_BLACK, CONN_EFI_BLACK, CONN_EFI_BLACK},
    {OLD_INK, CONN_EFI_BLACK, OLD_FILL_NONE},
    {OLD_WHITE, CONN_EFI_WHITE, OLD_FILL_NONE},
    {CONN_AMBER, CONN_EFI_YELLOW, CONN_EFI_BROWN},
    {OLD_LGRAY, CONN_EFI_LGRAY, OLD_FILL_NONE},
    {OLD_DGRAY, CONN_EFI_DGRAY, OLD_FILL_NONE},
    {CONN_ICE, CONN_EFI_LCYAN, CONN_EFI_CYAN},
    {CONN_SKY, CONN_EFI_LBLUE, CONN_EFI_BLUE},
    {CONN_LAV, CONN_EFI_LMAGENTA, CONN_EFI_MAGENTA},
    {CONN_SALMON, CONN_EFI_LRED, CONN_EFI_RED},
    {CONN_GOLD, CONN_EFI_YELLOW, CONN_EFI_BROWN},
    {CONN_PEACH, CONN_EFI_YELLOW, CONN_EFI_BROWN},
    {CONN_CORAL, CONN_EFI_LRED, CONN_EFI_RED},
    {CONN_MINT, CONN_EFI_LGREEN, CONN_EFI_GREEN},
    {CONN_ROSE, CONN_EFI_LMAGENTA, CONN_EFI_MAGENTA},
    {CONN_TEAL, CONN_EFI_LCYAN, CONN_EFI_CYAN},
    {CONN_RED, CONN_EFI_LRED, CONN_EFI_RED},
    {CONN_COBALT, CONN_EFI_LBLUE, CONN_EFI_BLUE},
    {CONN_HONEY, CONN_EFI_YELLOW, CONN_EFI_BROWN},
};

static UINT8 old_fg(ConnColor c)
{
    for (UINTN i = 0; i < sizeof old_table / sizeof old_table[0]; i++)
        if ((old_table[i].colour & RGB_MASK) == (c & RGB_MASK)) return old_table[i].fg;
    return CONN_EFI_LGRAY;
}

static UINT8 old_bg(ConnColor c)
{
    for (UINTN i = 0; i < sizeof old_table / sizeof old_table[0]; i++)
        if ((old_table[i].colour & RGB_MASK) == (c & RGB_MASK)) return old_table[i].bg;
    return CONN_EFI_BLACK;
}

static ConnColor role_colour(const ConnTextTheme *th, UINTN role)
{
    const ConnColor roles[CONN_ROLE_COUNT] = {th->bg,     th->frame, th->text,  th->dim,
                                              th->hi,     th->sel_bg, th->index, th->alert};
    return roles[role];
}

static const ConnTextTheme *const upstream[UPSTREAM_THEMES] = {&CONN_TXT_EFI, &CONN_TXT_ATARI,
                                                               &CONN_TXT_PDP, &CONN_TXT_C64};

// The two grays of the old switch were the EFI theme's own text colours: no
// other theme draws them, so only that theme answers for them.
static BOOLEAN is_efi_theme_ink(const ConnTextTheme *th, ConnColor c)
{
    return th != &CONN_TXT_EFI && (c == OLD_LGRAY || c == OLD_DGRAY);
}

// Every colour the old switch listed, and every role colour of every upstream
// theme, maps to the pair the old switch gave it, under every upstream theme.
static void test_upstream_results_unchanged(void)
{
    for (UINTN t = 0; t < UPSTREAM_THEMES; t++) {
        const ConnTextTheme *th = upstream[t];
        for (UINTN i = 0; i < sizeof old_table / sizeof old_table[0]; i++) {
            ConnColor c = old_table[i].colour;
            if (is_efi_theme_ink(th, c)) continue;
            CHECK(conn_efi_fg(th, c) == old_fg(c), "a listed colour keeps its text colour");
            CHECK(conn_efi_bg(th, c) == old_bg(c), "a listed colour keeps its fill colour");
        }
        for (UINTN r = 0; r < CONN_ROLE_COUNT; r++) {
            ConnColor c = role_colour(th, r);
            CHECK(conn_efi_fg(th, c) == old_fg(c), "an upstream role keeps its text colour");
            CHECK(conn_efi_bg(th, c) == old_bg(c), "an upstream role keeps its fill colour");
        }
    }
}

// Without a theme only the framework's own colours are known, as before.
static void test_framework_without_theme(void)
{
    for (UINTN i = 0; i < sizeof old_table / sizeof old_table[0]; i++) {
        ConnColor c = old_table[i].colour;
        if (is_efi_theme_ink(NULL, c)) continue;
        CHECK(conn_efi_fg(NULL, c) == old_fg(c), "the framework keeps its text colours");
        CHECK(conn_efi_bg(NULL, c) == old_bg(c), "the framework keeps its fill colours");
    }
    CHECK(conn_efi_bg(NULL, CONN_HEX(0xFFFFFF)) == CONN_EFI_BLACK,
          "white as a fill is black in text mode, as upstream had it");
}

// A theme the framework has never heard of declares its own pairs.
#define FIXTURE_COLOUR CONN_HEX(0x123456)
#define FIXTURE_OTHER CONN_HEX(0x654321)

static const ConnTextTheme fixture = {
    CONN_THEME_COLOURS(FIXTURE_COLOUR, FIXTURE_OTHER, FIXTURE_COLOUR, FIXTURE_COLOUR,
                       FIXTURE_OTHER, FIXTURE_COLOUR, FIXTURE_COLOUR, FIXTURE_OTHER),
    CONN_THEME_CONSOLE(BLACK, CYAN, BLACK, BLACK, CYAN, BLACK, BLACK, CYAN),
    .name = "Fixture",
};

static void test_new_theme_needs_no_framework_edit(void)
{
    CHECK(conn_efi_fg(&fixture, FIXTURE_OTHER) == CONN_EFI_LCYAN &&
              conn_efi_bg(&fixture, FIXTURE_OTHER) == CONN_EFI_CYAN,
          "a theme's declared pair is used for its colour");
    CHECK(conn_efi_fg(&CONN_TXT_ATARI, FIXTURE_OTHER) == CONN_EFI_LGRAY &&
              conn_efi_bg(&CONN_TXT_ATARI, FIXTURE_OTHER) == CONN_EFI_BLACK,
          "another theme still sees an unknown colour as light gray on black");

    ConnGrid g;
    memset(&g, 0, sizeof g);
    conn_grid_clear(&g, &fixture);
    conn_grid_set(&g, 1, 1, 'x', FIXTURE_COLOUR, FIXTURE_OTHER, FALSE);
    CHECK(g.cell[1][1].efi_bg == CONN_EFI_CYAN, "a grid cell takes its fill from the grid's theme");
    CHECK(g.cell[1][1].efi_fg == conn_efi_inverse_fg(CONN_EFI_CYAN),
          "text on a filled cell is the inverse colour");
}

// A console background is 0..7, and two roles of one colour agree.
static void test_every_theme_is_consistent(void)
{
    for (UINTN i = 0; i < CONN_THEME_COUNT; i++) {
        const ConnTextTheme *th = conn_themes[i];
        for (UINTN r = 0; r < CONN_ROLE_COUNT; r++) {
            CHECK(th->console[r].bg <= CONN_EFI_LGRAY, th->name);
            for (UINTN q = r + 1; q < CONN_ROLE_COUNT; q++) {
                if ((role_colour(th, r) & RGB_MASK) != (role_colour(th, q) & RGB_MASK)) continue;
                CHECK(th->console[r].fg == th->console[q].fg &&
                          th->console[r].bg == th->console[q].bg,
                      "roles of one colour declare one pair");
            }
        }
    }
}

int main(void)
{
    test_upstream_results_unchanged();
    test_framework_without_theme();
    test_new_theme_needs_no_framework_edit();
    test_every_theme_is_consistent();
    if (fails) {
        printf("FAIL  efi_test: %d failure(s)\n", fails);
        return 1;
    }
    printf("PASS  efi_test (upstream pairs unchanged, per-theme pairs, new theme without a framework edit)\n");
    return 0;
}
