// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// The mock scan behind the README screenshots: upstream's sample menu for
// upstream's themes, and what a CloudBSD release really lists for ours.

#include "conn_core.h"
#include "shim.h"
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

// The text of one menu row, read back from the grid starting at col.
static void row_text(const ConnGrid *g, INTN row, INTN col, char *out, UINTN cap)
{
    UINTN n = 0;
    for (INTN c = col; c < CONN_COLS && n + 1 < cap; c++)
        out[n++] = (char)g->cell[row][c].ch;
    out[n] = '\0';
}

// Where a menu row keeps its label and its detail line; the release menu is
// two boot environments and one other system.
#define ENTRY_NAME_COL 5
#define ENTRY_SUB_COL 23
#define RELEASE_ENTRIES 3
#define UPSTREAM_ENTRIES 10

static void scan_with(int profile, ConnEntryList *list)
{
    ConnBootTarget targets[CONN_MAX_ENTRIES];
    memset(list, 0, sizeof *list);
    conn_mock_profile = profile;
    conn_scan(NULL, list, targets);
}

static void test_upstream_profile(void)
{
    ConnEntryList l;
    scan_with(CONN_PREVIEW_UPSTREAM, &l);
    // The pin is upstream's sample menu (host/scan_mock.c, MOCK): ten systems.
    CHECK(l.count == UPSTREAM_ENTRIES, "upstream's sample menu still has its ten entries");
    CHECK(l.count == conn_mock_entry_count(CONN_PREVIEW_UPSTREAM), "and the mock reports the same count");
    CHECK(strcmp(l.entry[0].name, "MACOS GOLDEN GATE") == 0, "and still starts with macOS");
}

static void test_cloudbsd_profile(void)
{
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;
    char text[CONN_COLS + 1];

    scan_with(CONN_PREVIEW_CLOUDBSD, &l);
    CHECK(l.count == conn_mock_entry_count(CONN_PREVIEW_CLOUDBSD),
          "a CloudBSD release shows its boot environments and one other system");
    CHECK(l.count == RELEASE_ENTRIES, "two boot environments and one other system");
    CHECK(strcmp(l.entry[0].name, "CLOUDBSD") == 0 && strstr(l.entry[0].sub, "16.0-CURRENT") != NULL,
          "the first entry is CloudBSD 16.0-CURRENT");
    CHECK(strstr(l.entry[0].sub, "cloudbsd-base") != NULL, "the base boot environment is listed");
    CHECK(strstr(l.entry[1].sub, "uvm-test") != NULL, "a test boot environment is listed");
    BOOLEAN stock = FALSE;
    for (UINTN i = 0; i < l.count; i++)
        if (strstr(l.entry[i].sub, "14.") != NULL || strstr(l.entry[i].name, "FREEBSD") != NULL)
            stock = TRUE;
    CHECK(!stock, "no FreeBSD 14.x sample entry");

    conn_model_init(&model, &l);
    conn_build_text_grid(&g, &l, &model, &CONN_TXT_CLOUDBSD);
    row_text(&g, CONN_MENU_FIRST_ROW, ENTRY_NAME_COL, text, sizeof text);
    CHECK(strncmp(text, "CloudBSD", strlen("CloudBSD")) == 0, "the menu spells the name CloudBSD");
    row_text(&g, CONN_MENU_FIRST_ROW, ENTRY_SUB_COL, text, sizeof text);
    CHECK(strstr(text, "cloudbsd-base") != NULL, "and keeps the boot environment name as it is");
    row_text(&g, CONN_MENU_FIRST_ROW + 1, ENTRY_SUB_COL, text, sizeof text);
    CHECK(strstr(text, "uvm-test") != NULL, "including the test environment");
}

// Which sample menu a theme is shown against is the theme's own field, not its
// place in the theme table: a theme of ours added before id 3 would still get
// our menu, and an upstream-style theme added last would still get upstream's.
static const ConnTextTheme ours_first = {
    CONN_THEME_COLOURS(CONN_HEX(0x101010), CONN_HEX(0x202020), CONN_HEX(0x303030),
                       CONN_HEX(0x404040), CONN_HEX(0x505050), CONN_HEX(0x606060),
                       CONN_HEX(0x707070), CONN_HEX(0x808080)),
    .name = "Fixture",
    .preview = CONN_PREVIEW_CLOUDBSD,
};

static void test_theme_picks_its_menu(void)
{
    ConnEntryList l;
    const ConnTextTheme *upstream[] = {&CONN_TXT_ATARI, &CONN_TXT_PDP, &CONN_TXT_C64};
    const ConnTextTheme *release[] = {&CONN_TXT_CLOUDBSD, &CONN_TXT_HACKMIAMI, &CONN_TXT_BENDERBSD,
                                      &CONN_TXT_WICKVALE, &ours_first};

    for (UINTN i = 0; i < ARRAY_SIZE(upstream); i++) {
        conn_mock_use_theme(upstream[i]);
        scan_with(conn_mock_profile, &l);
        CHECK(strcmp(l.entry[0].name, "MACOS GOLDEN GATE") == 0, upstream[i]->name);
    }
    for (UINTN i = 0; i < ARRAY_SIZE(release); i++) {
        conn_mock_use_theme(release[i]);
        scan_with(conn_mock_profile, &l);
        CHECK(strcmp(l.entry[0].name, "CLOUDBSD") == 0, release[i]->name);
    }
    // Every theme in the table is listed once, under the menu it should get: a
    // theme added without stating its menu fails here, wherever it sits.
    for (UINTN i = 0; i < CONN_THEME_COUNT; i++) {
        UINTN listed = 0;
        for (UINTN j = 0; j < ARRAY_SIZE(upstream); j++)
            if (conn_themes[i] == upstream[j]) {
                listed++;
                CHECK(upstream[j]->preview == CONN_PREVIEW_UPSTREAM, upstream[j]->name);
            }
        for (UINTN j = 0; j < ARRAY_SIZE(release); j++)
            if (conn_themes[i] == release[j]) {
                listed++;
                CHECK(release[j]->preview == CONN_PREVIEW_CLOUDBSD, release[j]->name);
            }
        if (listed != 1)
            printf("  %s: list it once, in upstream[] or release[] of test_theme_picks_its_menu\n",
                   conn_themes[i]->name);
        CHECK(listed == 1, "every theme is listed exactly once");
    }
}

int main(void)
{
    test_upstream_profile();
    test_cloudbsd_profile();
    test_theme_picks_its_menu();
    if (fails == 0)
        printf("PASS  scan_test (upstream sample menu, CloudBSD release menu, each theme picks its own)\n");
    else
        printf("FAIL  scan_test: %d assertion(s)\n", fails);
    return fails == 0 ? 0 : 1;
}
