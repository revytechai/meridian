// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// CloudBSD: the look of the CloudBSD release -- deep navy ground, brand blue
// structure, white text, cyan for the "BSD" half of the wordmark and for
// every live cue. Flat and calm: no scanlines, no vignette.
//
// Colour sources: the cloudbsd-brand skill palette table (ground #0f172a,
// brand blue #00529B, wordmark accent #22d3ee, brand red #D32F2F, slate ramp
// #334155 / #1e293b / #9ca3af). Roles:
//   bg #0f172a   frame #00529B   text #FFFFFF   dim #9ca3af
//   hi #22d3ee   sel_bg #1e293b  index #22d3ee  alert #D32F2F
// The cloud mark is an original pixel drawing (design: agy, 2026-12-08) in
// those same colours: brand-blue cloud, cyan rim, white prompt chevron, slate
// shadow. It is not the CloudBSD logo file.

#include "conn_core.h"

#define CLOUD_SIDE 32

static const char *const cloud_grid[CLOUD_SIDE] = {
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    ".............ccccccc............",
    "...........ccbbbbbbbcc..........",
    "..........cbbbbbbbbbbbc.........",
    ".........cbbbbbbbbbbbbbb........",
    "........bbbbbbbbbbbbbbbbb.......",
    "......ccbbbbbbbbbbbbbbbbb.......",
    ".....cbbbbbbbbbbbbbbbbbbbb......",
    "....cbbbbbbbbbbbbbbbbbbbbbbc....",
    "....bbbbbbbbbbbbbbbbbbbbbbbbc...",
    "...bbbbbbbwwbbbbbbbbbbbbbbbbbb..",
    "...bbbbbbbbbwwbbbbbbbbbbbbbbbb..",
    "...bbbbbbbbbbbwwbbbbbbbbbbbbbb..",
    "...bbbbbbbbbwwbbbccccccbbbbbbb..",
    "...bbbbbbbwwbbbbbccccccbbbbbbb..",
    "....bbbbbbbbbbbbbbbbbbbbbbbbb...",
    ".....bbbbbbbbbbbbbbbbbbbbbbb....",
    "......ddddddddddddddddddddd.....",
    "................................",
    "................................",
    "........sssssssssssssssss.......",
    "..........sssssssssssss.........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
};

static const ConnArt cloud_mark = {
    .cols = CLOUD_SIDE,
    .rows = CLOUD_SIDE,
    .scale = 3,
    .col = 50,
    .row = 18,
    .keys = "sdbcw",
    .grid = cloud_grid,
    .ink = {
        CONN_HEX(0x1E293B),
        CONN_HEX(0x334155),
        CONN_HEX(0x00529B),
        CONN_HEX(0x22D3EE),
        CONN_HEX(0xFFFFFF),
    },
};

const ConnTextTheme CONN_TXT_CLOUDBSD = {
    CONN_THEME_COLOURS(CONN_HEX(0x0F172A),
                       CONN_HEX(0x00529B),
                       CONN_HEX(0xFFFFFF),
                       CONN_HEX(0x9CA3AF),
                       CONN_HEX(0x22D3EE),
                       CONN_HEX(0x1E293B),
                       CONN_HEX(0x22D3EE),
                       CONN_HEX(0xD32F2F)),
    .name = "CloudBSD",
    .accents = FALSE,
    .crt = FALSE,
    .wordmark = {
        {"Cloud", CONN_HEX(0xFFFFFF)},
        {"BSD", CONN_HEX(0x22D3EE)},
    },
    .splash = &cloud_mark,
};
