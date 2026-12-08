// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>

#ifndef CONN_CORE_H
#define CONN_CORE_H

#include <Uefi.h>
#include <Protocol/GraphicsOutput.h>
#include "state_machine.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(Array) (sizeof(Array) / sizeof((Array)[0]))
#endif

// libstatemachines indexes these tables by ID. Keep each entry at its ID
// and derive table lengths from the arrays the dispatcher will actually read.
#define CONN_SM_STATE(id_, label)                                                                  \
    [id_] = STATE_MACHINE_STATE(id_, STATE_MACHINE_ID_NONE, STATE_MACHINE_ID_NONE, 0, label)
#define CONN_SM_EVENT(id_, label, edges)                                                           \
    [id_] = STATE_MACHINE_EVENT(id_, edges, ARRAY_SIZE(edges), label)
#define CONN_SM_TABLES(st, ev, gd, act)                                                            \
    .states = (st), .state_count = ARRAY_SIZE(st), .events = (ev), .event_count = ARRAY_SIZE(ev),  \
    .guards = (gd), .guard_count = ARRAY_SIZE(gd), .callbacks = (act),                             \
    .callback_count = ARRAY_SIZE(act)

// Handlers are plain void(m, event, payload); the library runs them as `after` callbacks.
#define CONN_SM_AFTER(fn)                                                                          \
    static int fn##_after(const state_machine_t *m, const state_machine_hook_ctx_t *hc)            \
    {                                                                                              \
        fn(m, hc->event, hc->payload);                                                             \
        return 0;                                                                                  \
    }
#define CONN_TRANSITION(src, scount, gds, gcount, tgt, refs, act, ord)                             \
    STATE_MACHINE_TRANSITION(src, scount, gds, gcount, tgt, &(refs)[(act)], 1, ord)
#define CONN_TRANSITION_NG(src, scount, tgt, refs, act, ord)                                       \
    STATE_MACHINE_TRANSITION(src, scount, NULL, 0, tgt, &(refs)[(act)], 1, ord)

typedef UINT32 ConnColor;
#define CONN_RGB(r, g, b)                                                                          \
    ((ConnColor)(0xFF000000u | ((UINT32)(r) << 16u) | ((UINT32)(g) << 8u) | (UINT32)(b)))
#define CONN_RGBA(r, g, b, a)                                                                      \
    ((ConnColor)(((UINT32)(a) << 24u) | ((UINT32)(r) << 16u) | ((UINT32)(g) << 8u) | (UINT32)(b)))
// A colour from a 0xRRGGBB literal.
#define CONN_HEX(rgb) CONN_RGB(((rgb) >> 16) & 0xFF, ((rgb) >> 8) & 0xFF, (rgb) & 0xFF)
#define CONN_A(c) (((c) >> 24) & 0xFF)
#define CONN_R(c) (((c) >> 16) & 0xFF)
#define CONN_G(c) (((c) >> 8) & 0xFF)
#define CONN_B(c) ((c) & 0xFF)

typedef struct
{
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *px;
    UINTN w;
    UINTN h;
} ConnSurface;

static inline UINTN conn_cp_bounded(char *dst, const char *src, UINTN cap)
{
    UINTN i = 0;
    if (cap == 0)
        return 0;
    if (src != NULL)
        for (; src[i] != '\0' && i + 1 < cap; i++)
            dst[i] = src[i];
    dst[i] = '\0';
    return i;
}

VOID conn_clear(ConnSurface *s, ConnColor c);
VOID conn_fill_rect(ConnSurface *s, INTN x, INTN y, INTN w, INTN h, ConnColor c);
VOID conn_draw_glyph(ConnSurface *s, INTN x, INTN y, UINT32 cp, BOOLEAN bold, ConnColor ink);
VOID conn_scanlines(ConnSurface *s, UINT32 opacity_255);
VOID conn_vignette(ConnSurface *s, UINT32 max_opacity_255);
ConnColor conn_contrast(ConnColor fill);

#include "conn_efi.h"

UINT8 conn_efi_inverse_fg(UINT8 bg_index);

// An RGBA picture drawn over the text grid. Pixels run row-major and are
// stored as run-length records of CONN_IMAGE_RECORD bytes: a run length
// (1..255 pixels) then the red, green, blue and alpha of every pixel in it.
// conn/tools/bake_image.py writes these.
#define CONN_IMAGE_RECORD 5
typedef struct
{
    UINTN w, h;
    const UINT8 *rle;
    UINTN rle_len;
} ConnImage;

// One run of the header wordmark: text in its own ink.
typedef struct
{
    const char *text;
    ConnColor ink;
} ConnWordPart;

#define CONN_WORDMARK_PARTS 3
#define CONN_HEADER_BRAND_COL 3
// The title and the tagline sit this many cells apart (21 cells of "BOOT MANAGER . CONN" plus a gap).
#define CONN_HEADER_LABEL_GAP 21
// The grid row of the first menu entry; the next entries follow row by row.
#define CONN_MENU_FIRST_ROW 4
#define CONN_SPLASH_COL 50
#define CONN_SPLASH_ROW 18

// The sample menu the host renderer shows a theme against (the firmware never
// reads it): upstream's, or what a CloudBSD release lists.
typedef enum
{
    CONN_PREVIEW_UPSTREAM = 0,
    CONN_PREVIEW_CLOUDBSD,
} ConnPreview;

// Colour roles. sel_bg fills the selected row, index numbers the unselected
// ones, alert marks a failure. The wordmark (an image, text parts, or both in
// that order) takes the top-left header slot and, when present, the theme-name
// label gives way to the tagline. splash is an optional
// image for the bottom right of the menu pane (CONN_SPLASH_COL/ROW).
typedef struct
{
    ConnColor bg, frame, text, dim, hi;
    ConnColor sel_bg, index, alert;
    ConnEfiPair console[CONN_ROLE_COUNT];
    const char *name;
    BOOLEAN accents;
    BOOLEAN crt;
    const ConnImage *wordmark_art;
    UINTN wordmark_art_cols;
    ConnWordPart wordmark[CONN_WORDMARK_PARTS];
    const char *tagline;
    const ConnImage *splash;
    ConnPreview preview;
} ConnTextTheme;

// The eight colour roles of a theme, in order: bg frame text dim hi sel_bg index alert.
#define CONN_THEME_COLOURS(bg_, frame_, text_, dim_, hi_, sel_, index_, alert_) \
    .bg = (bg_), .frame = (frame_), .text = (text_), .dim = (dim_), .hi = (hi_), \
    .sel_bg = (sel_), .index = (index_), .alert = (alert_)

// The same eight roles given as 0xRRGGBB literals.
#define CONN_THEME_HEX(bg_, frame_, text_, dim_, hi_, sel_, index_, alert_) \
    CONN_THEME_COLOURS(CONN_HEX(bg_), CONN_HEX(frame_), CONN_HEX(text_), CONN_HEX(dim_), \
                       CONN_HEX(hi_), CONN_HEX(sel_), CONN_HEX(index_), CONN_HEX(alert_))

// The text colour and fill colour (see ConnEfiPair) of a colour in a theme: its
// own role pair, else the framework's accent colours, else light gray on black.
// theme may be NULL: only the framework colours are known then.
UINT8 conn_efi_fg(const ConnTextTheme *theme, ConnColor c);
UINT8 conn_efi_bg(const ConnTextTheme *theme, ConnColor c);

extern const ConnTextTheme CONN_TXT_EFI;
extern const ConnTextTheme CONN_TXT_ATARI;
extern const ConnTextTheme CONN_TXT_PDP;
extern const ConnTextTheme CONN_TXT_C64;
extern const ConnTextTheme CONN_TXT_CLOUDBSD;
extern const ConnTextTheme CONN_TXT_HACKMIAMI;
extern const ConnTextTheme CONN_TXT_BENDERBSD;
extern const ConnTextTheme CONN_TXT_WICKVALE;

// Theme ids index conn_themes[] and are stored in NVRAM: never renumber.
enum
{
    CONN_THEME_ATARI = 0,
    CONN_THEME_PDP,
    CONN_THEME_C64,
    CONN_THEME_CLOUDBSD,
    CONN_THEME_HACKMIAMI,
    CONN_THEME_BENDERBSD,
    CONN_THEME_WICKVALE,
    CONN_THEME_COUNT
};
extern const ConnTextTheme *const conn_themes[CONN_THEME_COUNT];

// The theme a fresh install starts in. A release build names another one:
//   -DCONN_DEFAULT_THEME=CLOUDBSD   (EDK2: build -D CONN_DEFAULT_THEME=CLOUDBSD)
#ifndef CONN_DEFAULT_THEME
#define CONN_DEFAULT_THEME ATARI
#endif
#define CONN_THEME_ID_PASTE(n) CONN_THEME_##n
#define CONN_THEME_ID(n) CONN_THEME_ID_PASTE(n)
#define CONN_DEFAULT_THEME_ID CONN_THEME_ID(CONN_DEFAULT_THEME)

#define CONN_AMBER CONN_RGB(0xFF, 0x99, 0x33)
#define CONN_GOLD CONN_RGB(0xFF, 0xCC, 0x66)
#define CONN_SALMON CONN_RGB(0xCC, 0x66, 0x77)
#define CONN_LAV CONN_RGB(0xCC, 0x99, 0xCC)
#define CONN_SKY CONN_RGB(0x77, 0x88, 0xDD)
#define CONN_ICE CONN_RGB(0x99, 0xCC, 0xEE)
#define CONN_PEACH CONN_RGB(0xFF, 0xCC, 0x99)
#define CONN_CORAL CONN_RGB(0xFF, 0x88, 0x66)
#define CONN_MINT CONN_RGB(0x99, 0xDD, 0xBB)
#define CONN_ROSE CONN_RGB(0xDD, 0x88, 0x99)
#define CONN_TEAL CONN_RGB(0x66, 0xCC, 0xCC)
#define CONN_RED CONN_RGB(0xCC, 0x33, 0x33)
#define CONN_COBALT CONN_RGB(0x44, 0x88, 0xCC)
#define CONN_HONEY CONN_RGB(0xDD, 0xBB, 0x33)

#define CONN_OMA CONN_RGB(0x9E, 0xCE, 0x6A)

#define CONN_MAX_ENTRIES 24

typedef struct
{
    char name[32];
    char sub[48];
    char part[12];
    char loader[64];
    ConnColor accent;
    BOOLEAN locked;
} ConnEntry;

#define CONN_SYS_LINES 48
#define CONN_SYS_COLS 20
typedef struct
{
    char line[CONN_SYS_LINES][CONN_SYS_COLS];
    UINTN count;
} ConnSysInfo;

typedef struct
{
    ConnEntry entry[CONN_MAX_ENTRIES];
    UINTN count;
    UINTN default_index;
    BOOLEAN allow_autoboot;
    char clock[24];
    char res[12];
    char rng_nonce[9];
    char rng_source[6];
    ConnSysInfo sys;
} ConnEntryList;

#define CONN_AUTOBOOT_SECONDS 5

typedef enum
{
    CONN_UI_OK,
    CONN_UI_EMPTY,
    CONN_UI_LAUNCH_FAILED
} ConnUiStatus;

typedef enum
{
    CONN_WAKE_DISMISS = 0,
    CONN_WAKE_SELECT,
    CONN_WAKE_LAUNCH,
} ConnWakeIntent;

typedef struct
{
    state_machine_t machine;
    UINTN selected;
    UINT32 countdown_s;
    UINT32 idle_s;
    UINT32 saver_frame;
    UINT32 screensaver_s;
    BOOLEAN autoboot;
    BOOLEAN cancelled;
    BOOLEAN saver_active;
    ConnUiStatus status;
} ConnUiState;

typedef enum
{
    CONN_KEY_NONE,
    CONN_KEY_UP,
    CONN_KEY_DOWN,
    CONN_KEY_PAGE_UP,
    CONN_KEY_PAGE_DOWN,
    CONN_KEY_ENTER,
    CONN_KEY_DIGIT,
    CONN_KEY_OPTIONS,

    CONN_KEY_LEFT,
    CONN_KEY_RIGHT,
    CONN_KEY_HOME,
    CONN_KEY_END,
    CONN_KEY_BACKSPACE,
    CONN_KEY_DELETE,
    CONN_KEY_TEXT,
    CONN_KEY_ESCAPE,
    CONN_KEY_OTHER
} ConnKey;

typedef enum
{
    CONN_ACT_NONE,
    CONN_ACT_REDRAW,
    CONN_ACT_LAUNCH,
    CONN_ACT_OPTIONS,
} ConnAction;
typedef ConnAction ConnCommand;

VOID conn_ui_init(ConnUiState *st, const ConnEntryList *list);
ConnAction conn_ui_on_key(ConnUiState *st, ConnKey key, INTN digit, const ConnEntryList *list);
ConnAction conn_ui_on_tick(ConnUiState *st, const ConnEntryList *list);
ConnAction conn_ui_on_remote(ConnUiState *st, ConnWakeIntent wake, UINTN wake_index,
                             const ConnEntryList *list);
VOID conn_ui_set_screensaver(ConnUiState *st, UINT32 seconds);
static inline BOOLEAN conn_ui_in_saver(const ConnUiState *st)
{
    return st != NULL && st->saver_active;
}

typedef struct
{
    ConnUiState ui;
    UINTN rail_top;
    UINT32 globe_frame;

} ConnModel;

typedef enum
{
    CONN_EVENT_INIT = 0,
    CONN_EVENT_KEY,
    CONN_EVENT_TICK,
    CONN_EVENT_REMOTE,
    CONN_EVENT_LAUNCH_RETURNED,
    CONN_EVENT_POINT,
} ConnEventType;

typedef struct
{
    ConnEventType type;
    ConnKey key;
    INTN digit;
    UINT32 ch;
    ConnWakeIntent wake;
    UINTN wake_index;
    EFI_STATUS launch_status;
    UINTN selected_hint;
} ConnEvent;

ConnEvent conn_event_init(VOID);
ConnEvent conn_event_key(ConnKey key, INTN digit);
ConnEvent conn_event_tick(VOID);
ConnEvent conn_event_remote(ConnWakeIntent wake, UINTN wake_index);
ConnEvent conn_event_launch_returned(EFI_STATUS launch_status, UINTN selected_hint);

ConnEvent conn_event_point(UINTN row, BOOLEAN click);
VOID conn_model_init(ConnModel *model, const ConnEntryList *list);
ConnCommand conn_update(ConnModel *model, const ConnEntryList *list, ConnEvent event);

#define CONN_COLS 80
#define CONN_ROWS 25

#define CONN_MENU_PAGE_ROWS (CONN_ROWS - 7)

static inline UINTN conn_page_step(UINTN selected, UINTN count, UINTN page, BOOLEAN forward)
{
    if (count == 0) {
        return 0;
    }
    if (forward) {
        return (selected + page < count) ? selected + page : count - 1;
    }
    return (selected >= page) ? selected - page : 0;
}

typedef struct
{
    UINT32 ch;
    ConnColor fg;
    ConnColor bg;
    BOOLEAN bold;
    UINT8 efi_fg;
    UINT8 efi_bg;
} ConnCell;

typedef struct
{
    ConnCell cell[CONN_ROWS][CONN_COLS];
    // Set by the menu screen only: widget and screensaver grids never carry art.
    BOOLEAN draw_art;
    // The theme the grid was cleared with: its colours get their console pairs from it.
    const ConnTextTheme *theme;
} ConnGrid;

VOID conn_build_text_grid(ConnGrid *g, const ConnEntryList *list, const ConnModel *model,
                          const ConnTextTheme *theme);
VOID conn_text_to_gop(ConnSurface *s, const ConnGrid *g, const ConnTextTheme *theme);

INTN conn_menu_hit_index(const ConnEntryList *list, UINTN selected, INTN gcol, INTN grow);

VOID conn_render_to_surface(ConnSurface *s, const ConnEntryList *list, const ConnModel *model,
                            const ConnTextTheme *theme);

#define CONN_TRANSPARENT ((ConnColor)0u)

typedef struct
{
    INTN col, row, w, h;
} ConnRect;

VOID conn_grid_puts(ConnGrid *g, INTN col, INTN row, const char *s, ConnColor fg, ConnColor bg,
                    BOOLEAN bold);
VOID conn_grid_set(ConnGrid *g, INTN col, INTN row, UINT32 cp, ConnColor fg, ConnColor bg,
                   BOOLEAN bold);
VOID conn_grid_clear(ConnGrid *g, const ConnTextTheme *theme);
VOID conn_grid_frame(ConnGrid *g, const ConnTextTheme *theme);

VOID conn_widget_clock(ConnGrid *g, ConnRect area, const char *clock, const ConnTextTheme *theme);

#define CONN_EDIT_MAX 1024

typedef enum
{
    CONN_EDIT_ACTIVE = 0,
    CONN_EDIT_COMMITTED,
    CONN_EDIT_CANCELLED,
} ConnEditStatus;

typedef struct
{
    char title[32];
    char loader[64];
    char volume[48];
    char buf[CONN_EDIT_MAX];
    UINTN len;
    UINTN cursor;
    UINTN first;
    BOOLEAN cursor_on;
    ConnEditStatus status;
    state_machine_t machine;
} ConnLineEditModel;

VOID conn_line_edit_init(ConnLineEditModel *m, const char *initial, const char *title,
                         const char *loader, const char *volume);

ConnCommand conn_line_edit_update(ConnLineEditModel *m, ConnEvent ev);
VOID conn_line_edit_render(ConnGrid *g, const ConnLineEditModel *m, const ConnTextTheme *theme);

#define CONN_LIST_MAX 32
#define CONN_LIST_COLS 72
#define CONN_LIST_INFO 14

typedef enum
{
    CONN_LIST_ACTIVE = 0,
    CONN_LIST_CHOSEN,
    CONN_LIST_CANCELLED,
} ConnListStatus;

typedef struct
{
    char title[48];
    char info[CONN_LIST_INFO][CONN_LIST_COLS];
    UINTN info_count;
    char item[CONN_LIST_MAX][CONN_LIST_COLS];
    UINTN count;
    UINTN selected;
    UINTN first;
    ConnListStatus status;
    state_machine_t machine;
} ConnList;

VOID conn_list_init(ConnList *l, const char *title);
VOID conn_list_add_info(ConnList *l, const char *line);
BOOLEAN conn_list_add(ConnList *l, const char *item);
VOID conn_list_set_default(ConnList *l, UINTN idx);

ConnCommand conn_list_update(ConnList *l, ConnEvent ev);
VOID conn_list_render(ConnGrid *g, const ConnList *l, const ConnTextTheme *theme);

#define CONN_PANEL_BODY 64
#define CONN_PANEL_ACTS 6
#define CONN_PANEL_COLS 72
#define CONN_PANEL_ALBL 28

typedef enum
{
    CONN_PANEL_ACTIVE = 0,
    CONN_PANEL_CHOSEN,
    CONN_PANEL_CANCELLED,
} ConnPanelStatus;

typedef struct
{
    char title[48];
    char body[CONN_PANEL_BODY][CONN_PANEL_COLS];
    UINTN body_count;
    UINTN body_first;
    char act[CONN_PANEL_ACTS][CONN_PANEL_ALBL];
    UINTN act_count;
    UINTN selected;
    ConnPanelStatus status;
    state_machine_t machine;
} ConnPanel;

VOID conn_panel_init(ConnPanel *p, const char *title);
VOID conn_panel_add_body(ConnPanel *p, const char *line);
BOOLEAN conn_panel_add_action(ConnPanel *p, const char *label);
VOID conn_panel_set_default(ConnPanel *p, UINTN idx);
ConnCommand conn_panel_update(ConnPanel *p, ConnEvent ev);
VOID conn_panel_render(ConnGrid *g, const ConnPanel *p, const ConnTextTheme *theme);

UINTN conn_text_width(VOID);
UINTN conn_text_height(VOID);
INTN conn_col_x(INTN col);
INTN conn_row_y(INTN row);

#endif
