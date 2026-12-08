// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// Wickvale: an original game theme -- a lantern-lit pixel-quest realm. The
// name, the colours and the 32x32 lantern-explorer sprite are invented for
// this theme (design: agy, 2026-12-08); it uses the art, names and characters
// of no existing game. Roles:
//   bg #121024 midnight indigo   frame #6C8AE0 arcade cobalt
//   text #F4EFE2 parchment   dim #9DA5C9 slate lavender
//   hi #FFC845 lantern gold   sel_bg #2B2552 twilight indigo
//   index #6C8AE0 cobalt   alert #FFC845 lantern gold (no red in the palette)

#include "conn_core.h"

extern const ConnImage wickvale_mark;

const ConnTextTheme CONN_TXT_WICKVALE = {
    CONN_THEME_COLOURS(CONN_HEX(0x121024),
                       CONN_HEX(0x6C8AE0),
                       CONN_HEX(0xF4EFE2),
                       CONN_HEX(0x9DA5C9),
                       CONN_HEX(0xFFC845),
                       CONN_HEX(0x2B2552),
                       CONN_HEX(0x6C8AE0),
                       CONN_HEX(0xFFC845)),
    .name = "Wickvale",
    .accents = FALSE,
    .crt = TRUE,
    .wordmark = {
        {"WICKVALE", CONN_HEX(0xFFC845)},
    },
    .tagline = "REALM",
    .splash = &wickvale_mark,
};
