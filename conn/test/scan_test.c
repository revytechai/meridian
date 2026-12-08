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
    scan_with(CONN_MOCK_UPSTREAM, &l);
    CHECK(l.count == 10, "upstream's sample menu still has its ten entries");
    CHECK(strcmp(l.entry[0].name, "MACOS GOLDEN GATE") == 0, "and still starts with macOS");
}

static void test_cloudbsd_profile(void)
{
    ConnEntryList l;
    ConnModel model;
    ConnGrid g;
    char text[CONN_COLS + 1];

    scan_with(CONN_MOCK_CLOUDBSD, &l);
    CHECK(l.count == 3, "a CloudBSD release shows its two boot environments and one other system");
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
    row_text(&g, 4, 5, text, sizeof text);
    CHECK(strncmp(text, "CloudBSD", 8) == 0, "the menu spells the name CloudBSD");
    row_text(&g, 4, 23, text, sizeof text);
    CHECK(strstr(text, "cloudbsd-base") != NULL, "and keeps the boot environment name as it is");
    row_text(&g, 5, 23, text, sizeof text);
    CHECK(strstr(text, "uvm-test") != NULL, "including the test environment");
}

int main(void)
{
    test_upstream_profile();
    test_cloudbsd_profile();
    if (fails == 0)
        printf("PASS  scan_test (upstream sample menu, CloudBSD release menu)\n");
    else
        printf("FAIL  scan_test: %d assertion(s)\n", fails);
    return fails == 0 ? 0 : 1;
}
