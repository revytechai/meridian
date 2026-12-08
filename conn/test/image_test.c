// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// Every baked picture of every theme is a whole picture: its run-length
// records are a whole number, the runs add up to exactly width x height pixels,
// and the data ends where the record length says it does.

#include "conn_core.h"
#include <stdio.h>

static int fails = 0;
#define CHECK(c, msg)                                                                      \
    do {                                                                                   \
        if (!(c)) {                                                                        \
            printf("  FAIL: %s\n", msg);                                                   \
            fails++;                                                                       \
        }                                                                                  \
    } while (0)

#define STRING_END 0

static void check_picture(const ConnImage *img, const char *what)
{
    if (img == NULL) return;
    CHECK(img->w > 0 && img->h > 0, what);
    CHECK(img->rle_len % CONN_IMAGE_RECORD == 0, what);
    CHECK(img->rle[img->rle_len] == STRING_END, what);
    UINTN pixels = 0;
    for (UINTN i = 0; i < img->rle_len; i += CONN_IMAGE_RECORD) {
        CHECK(img->rle[i] > 0, what);
        pixels += img->rle[i];
    }
    CHECK(pixels == img->w * img->h, what);
}

int main(void)
{
    for (UINTN i = 0; i < CONN_THEME_COUNT; i++) {
        check_picture(conn_themes[i]->splash, conn_themes[i]->name);
        check_picture(conn_themes[i]->wordmark_art, conn_themes[i]->name);
    }
    if (fails) {
        printf("FAIL  image_test: %d failure(s)\n", fails);
        return 1;
    }
    printf("PASS  image_test (every baked picture adds up to width x height pixels)\n");
    return 0;
}
