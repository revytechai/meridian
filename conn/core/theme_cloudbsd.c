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
// The mark is the CloudBSD orb head, the CloudBSD mascot: a round white cloud
// orb with two horn points. Source: cloudbsd-head.png from the CloudBSD brand
// assets (cloudbsd-desktop, customizations/branding/boot), cropped to the
// head (its soft shadow halo cleared) and baked by tools/bake_image.py into
// mark_cloudbsd.c; the exact command is in that file's header.

#include "conn_core.h"

extern const ConnImage cloudbsd_mark;

const ConnTextTheme CONN_TXT_CLOUDBSD = {
    CONN_THEME_HEX(0x0F172A, 0x00529B, 0xFFFFFF, 0x9CA3AF, 0x22D3EE, 0x1E293B, 0x22D3EE, 0xD32F2F),
    CONN_THEME_CONSOLE(BLACK, BLUE, WHITE, GRAY, CYAN, GRAY, CYAN, RED),
    .name = "CloudBSD",
    .preview = CONN_PREVIEW_CLOUDBSD,
    .accents = FALSE,
    .crt = FALSE,
    .wordmark = {
        {"Cloud", CONN_HEX(0xFFFFFF)},
        {"BSD", CONN_HEX(0x22D3EE)},
    },
    .splash = &cloudbsd_mark,
};
