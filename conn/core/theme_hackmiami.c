// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// HackMiami: the HackMiami boot look. Black ground, steel-grey frame and
// the HackMiami orange, on a CRT pass. The header carries the official
// HackMiami wordmark image (hackmiami-wordmark.png from the HackMiami brand
// assets in cloudbsd-desktop profiles/hackmiami/branding/boot, baked by
// tools/bake_image.py into hackmiami_wordmark.c), followed by the year mark
// printed literally as "%27" (brand rule 1: never 'NN, never a bare 27).
// Roles (design: agy, 2026-12-08):
//   bg #000000   frame #808080 steel ring   text #D8D8D8   dim #8E8E8E
//   hi #FF7A00 orange   sel_bg #331900 burnt brown   index #8E8E8E
//   alert #FF7A00 (the palette has no red)

#include "conn_core.h"

extern const ConnImage hackmiami_wordmark;

// 145 px of image is 11 cells wide; one more blank cell before the title.
#define HACKMIAMI_WORDMARK_COLS 12

const ConnTextTheme CONN_TXT_HACKMIAMI = {
    CONN_THEME_COLOURS(CONN_HEX(0x000000),
                       CONN_HEX(0x808080),
                       CONN_HEX(0xD8D8D8),
                       CONN_HEX(0x8E8E8E),
                       CONN_HEX(0xFF7A00),
                       CONN_HEX(0x331900),
                       CONN_HEX(0x8E8E8E),
                       CONN_HEX(0xFF7A00)),
    .name = "HackMiami",
    .accents = FALSE,
    .crt = TRUE,
    .wordmark_art = &hackmiami_wordmark,
    .wordmark_art_cols = HACKMIAMI_WORDMARK_COLS,
    .tagline = "%27",
};
