// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// BenderBSD: a back-room casino look in brushed robot steel, parchment eyes
// and green felt. The design (colours, layout, the 32x32 visor-eyes mark) is
// original, drawn for this theme by agy on 2026-12-08; it uses no artwork
// from any show. Roles:
//   bg #0b1212 visor interior   frame #a6c1d6 brushed metal
//   text #c8deec metal highlight   dim #7ca4bd metal shadow
//   hi #fffbc7 eye parchment   sel_bg #12472d felt
//   index #ff4500 cigar ember  alert #f5a623 neon amber

#include "conn_core.h"

extern const ConnImage benderbsd_mark;

const ConnTextTheme CONN_TXT_BENDERBSD = {
    CONN_THEME_COLOURS(CONN_HEX(0x0B1212),
                       CONN_HEX(0xA6C1D6),
                       CONN_HEX(0xC8DEEC),
                       CONN_HEX(0x7CA4BD),
                       CONN_HEX(0xFFFBC7),
                       CONN_HEX(0x12472D),
                       CONN_HEX(0xFF4500),
                       CONN_HEX(0xF5A623)),
    .name = "BenderBSD",
    .accents = FALSE,
    .crt = TRUE,
    .wordmark = {
        {"Bender", CONN_HEX(0xFFFBC7)},
        {"BSD", CONN_HEX(0xC8DEEC)},
    },
    .tagline = "UNIT 22",
    .splash = &benderbsd_mark,
};
