// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>

#ifndef CONN_TEST_HELPERS_H
#define CONN_TEST_HELPERS_H

static __attribute__((unused)) ConnEvent ev_key(ConnKey k)
{
    ConnEvent e;
    memset(&e, 0, sizeof e);
    e.type = CONN_EVENT_KEY;
    e.key = k;
    return e;
}
static __attribute__((unused)) ConnEvent ev_digit(INTN d)
{
    ConnEvent e;
    memset(&e, 0, sizeof e);
    e.type = CONN_EVENT_KEY;
    e.key = CONN_KEY_DIGIT;
    e.digit = d;
    return e;
}

// An entry list of n entries named "OS 1".."OS n", with nothing else filled in.
static __attribute__((unused)) void mklist(ConnEntryList *l, UINTN n)
{
    memset(l, 0, sizeof *l);
    l->count = n;
    l->default_index = 0;
    l->allow_autoboot = (n > 0);
    for (UINTN i = 0; i < n; i++) {
        snprintf(l->entry[i].name, sizeof l->entry[i].name, "OS %lu", (unsigned long)(i + 1));
        l->entry[i].accent = CONN_ICE;
    }
}

#endif
