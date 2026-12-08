// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// The theme table: the three upstream themes (ids 0..2, kept in NVRAM) and the
// registration of the themes that live in their own theme_*.c files.

#include "conn_core.h"

const ConnTextTheme CONN_TXT_EFI = {
    CONN_THEME_COLOURS(CONN_HEX(0x000000),
                       CONN_AMBER,
                       CONN_HEX(0xB9C0CC),
                       CONN_HEX(0x6B7280),
                       CONN_AMBER,
                       CONN_AMBER,
                       CONN_AMBER,
                       CONN_AMBER),
    .name = "EFI",
    .accents = TRUE,
    .crt = FALSE,
};

const ConnTextTheme CONN_TXT_ATARI = {
    CONN_THEME_COLOURS(CONN_HEX(0x02120A),
                       CONN_HEX(0x33E06B),
                       CONN_HEX(0x46FF80),
                       CONN_HEX(0x1E9A50),
                       CONN_HEX(0xA8FFC6),
                       CONN_HEX(0x33E06B),
                       CONN_HEX(0x33E06B),
                       CONN_HEX(0xA8FFC6)),
    .name = "ATARI",
    .accents = FALSE,
    .crt = TRUE,
};

const ConnTextTheme CONN_TXT_PDP = {
    CONN_THEME_COLOURS(CONN_HEX(0x070400),
                       CONN_HEX(0xCC7700),
                       CONN_HEX(0xFFA500),
                       CONN_HEX(0x885000),
                       CONN_HEX(0xFFDD88),
                       CONN_HEX(0xCC7700),
                       CONN_HEX(0xCC7700),
                       CONN_HEX(0xFFDD88)),
    .name = "PDP",
    .accents = FALSE,
    .crt = TRUE,
};

const ConnTextTheme CONN_TXT_C64 = {
    CONN_THEME_COLOURS(CONN_HEX(0x0000AA),
                       CONN_HEX(0x5555FF),
                       CONN_HEX(0x7777FF),
                       CONN_HEX(0x3333CC),
                       CONN_HEX(0xAAAAFF),
                       CONN_HEX(0x5555FF),
                       CONN_HEX(0x5555FF),
                       CONN_HEX(0xAAAAFF)),
    .name = "C64",
    .accents = FALSE,
    .crt = FALSE,
};

const ConnTextTheme *const conn_themes[CONN_THEME_COUNT] = {
    [CONN_THEME_ATARI] = &CONN_TXT_ATARI,
    [CONN_THEME_PDP] = &CONN_TXT_PDP,
    [CONN_THEME_C64] = &CONN_TXT_C64,
    [CONN_THEME_CLOUDBSD] = &CONN_TXT_CLOUDBSD,
    [CONN_THEME_HACKMIAMI] = &CONN_TXT_HACKMIAMI,
    [CONN_THEME_BENDERBSD] = &CONN_TXT_BENDERBSD,
    [CONN_THEME_WICKVALE] = &CONN_TXT_WICKVALE,
};

