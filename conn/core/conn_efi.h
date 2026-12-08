// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
//
// Text mode (the EFI console): the 16 colours, and the pair of them each
// theme colour role is shown with. A theme declares its own pairs, so adding
// a theme never edits the framework.

#ifndef CONN_EFI_H
#define CONN_EFI_H

// The 16 EFI text-mode colours, in console attribute order.
enum
{
    CONN_EFI_BLACK = 0,
    CONN_EFI_BLUE,
    CONN_EFI_GREEN,
    CONN_EFI_CYAN,
    CONN_EFI_RED,
    CONN_EFI_MAGENTA,
    CONN_EFI_BROWN,
    CONN_EFI_LGRAY,
    CONN_EFI_DGRAY,
    CONN_EFI_LBLUE,
    CONN_EFI_LGREEN,
    CONN_EFI_LCYAN,
    CONN_EFI_LRED,
    CONN_EFI_LMAGENTA,
    CONN_EFI_YELLOW,
    CONN_EFI_WHITE
};

// How a colour is drawn on the console: its text colour, and the fill colour
// it takes when it fills a cell. A console fill is 0..7 only.
typedef struct
{
    UINT8 fg, bg;
} ConnEfiPair;

// The pairs themes use, named for how they look. A theme names one per role.
#define CONN_PAIR_BLACK {.fg = CONN_EFI_BLACK, .bg = CONN_EFI_BLACK}
#define CONN_PAIR_BLUE {.fg = CONN_EFI_LBLUE, .bg = CONN_EFI_BLUE}
#define CONN_PAIR_CYAN {.fg = CONN_EFI_LCYAN, .bg = CONN_EFI_CYAN}
#define CONN_PAIR_RED {.fg = CONN_EFI_LRED, .bg = CONN_EFI_RED}
#define CONN_PAIR_BROWN {.fg = CONN_EFI_YELLOW, .bg = CONN_EFI_BROWN}
#define CONN_PAIR_GRAY {.fg = CONN_EFI_LGRAY, .bg = CONN_EFI_LGRAY}
#define CONN_PAIR_WHITE {.fg = CONN_EFI_WHITE, .bg = CONN_EFI_LGRAY}
#define CONN_PAIR_STEEL {.fg = CONN_EFI_DGRAY, .bg = CONN_EFI_LGRAY}
#define CONN_PAIR_GREEN {.fg = CONN_EFI_GREEN, .bg = CONN_EFI_GREEN}
#define CONN_PAIR_DEEPBLUE {.fg = CONN_EFI_BLUE, .bg = CONN_EFI_BLUE}
#define CONN_PAIR_DEEPBROWN {.fg = CONN_EFI_BROWN, .bg = CONN_EFI_BROWN}
// What a colour no theme and no framework table names is shown as.
#define CONN_PAIR_PLAIN {.fg = CONN_EFI_LGRAY, .bg = CONN_EFI_BLACK}
#define CONN_PAIR_DIM {.fg = CONN_EFI_DGRAY, .bg = CONN_EFI_BLACK}

// The colour roles of a theme, in the order of CONN_THEME_COLOURS.
enum
{
    CONN_ROLE_BG = 0,
    CONN_ROLE_FRAME,
    CONN_ROLE_TEXT,
    CONN_ROLE_DIM,
    CONN_ROLE_HI,
    CONN_ROLE_SEL_BG,
    CONN_ROLE_INDEX,
    CONN_ROLE_ALERT,
    CONN_ROLE_COUNT
};

// The console pair of each role, in the order of CONN_THEME_COLOURS, each named by
// the suffix of a CONN_PAIR_ constant: CONN_THEME_CONSOLE(BLACK, BLUE, ...).
#define CONN_THEME_CONSOLE(bg_, frame_, text_, dim_, hi_, sel_, index_, alert_) \
    .console = {[CONN_ROLE_BG] = CONN_PAIR_##bg_, [CONN_ROLE_FRAME] = CONN_PAIR_##frame_, \
                [CONN_ROLE_TEXT] = CONN_PAIR_##text_, [CONN_ROLE_DIM] = CONN_PAIR_##dim_, \
                [CONN_ROLE_HI] = CONN_PAIR_##hi_, [CONN_ROLE_SEL_BG] = CONN_PAIR_##sel_, \
                [CONN_ROLE_INDEX] = CONN_PAIR_##index_, [CONN_ROLE_ALERT] = CONN_PAIR_##alert_}

// Every role plain: light gray on black, as upstream's themes always were.
#define CONN_THEME_CONSOLE_PLAIN \
    CONN_THEME_CONSOLE(PLAIN, PLAIN, PLAIN, PLAIN, PLAIN, PLAIN, PLAIN, PLAIN)

#endif
