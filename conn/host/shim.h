// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>

#ifndef CONN_HOST_SHIM_H
#define CONN_HOST_SHIM_H

#include "efi_env.h"

typedef struct ConnHost ConnHost;

// Which mock scan conn_scan() returns: upstream's sample menu, or the entries a
// CloudBSD release really lists.
enum { CONN_MOCK_UPSTREAM = 0, CONN_MOCK_CLOUDBSD };
extern int conn_mock_profile;

ConnFw *conn_host_init(UINTN w, UINTN h);
void    conn_host_free(ConnFw *fw);

EFI_GRAPHICS_OUTPUT_BLT_PIXEL *conn_host_framebuffer(ConnFw *fw, UINTN *w, UINTN *h);

#endif
