#ifndef ECLOCK_DISPLAY_H
#define ECLOCK_DISPLAY_H

#include "clock_digits.h"
#include "theme.h"
#include "sun.h"
#include "sanitize.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <wchar.h>
#include <limits.h>

/* Measure terminal cells, keeping byte offsets for the actual writes.
 * Invalid bytes and control characters are displayed as single spaces. */
static inline int next_cell(const char **p, bool *printable) {
    wchar_t ch;
    mbstate_t state = {0};
    size_t n = mbrtowc(&ch, *p, MB_LEN_MAX, &state);
    int width = n > 0 && n <= MB_LEN_MAX ? wcwidth(ch) : -1;
    *p += n > 0 && n <= MB_LEN_MAX ? n : 1;
    *printable = width >= 0;
    return width >= 0 ? width : 1;
}

static inline const char *fit_cells(const char *s, int limit, int *width) {
    *width = 0;
    while (*s) {
        const char *next = s;
        bool valid;
        int n = next_cell(&next, &valid);
        if (n > limit - *width) break;
        *width += n;
        s = next;
    }
    return s;
}

static inline int cells(const char *s) {
    int width;
    fit_cells(s, INT_MAX, &width);
    return width;
}

/* The sanitizer may pass through a whole date-prefixed line. gcalcli can
 * put the event title on that same line. Keep only a recognized date. */
static inline char *private_agenda_text(const char *line) {
    char *masked = sanitize_mask_agenda_line(line);
    if (!masked || strcmp(masked, line) != 0) return masked;
    const char *s = line + strspn(line, " \t");
    int len = 0;
    char month[4];
    if (sscanf(s, "%*4[0-9]-%*2[0-9]-%*2[0-9]%n", &len) != 0 || len != 10) {
        len = 0;
        int day = !strncasecmp(s, "sáb", 4) ? 4 : 3;
        if (strlen(s) > (size_t)day && s[day] == ' ' &&
            sscanf(s + day, " %3[a-zA-Z] %*2[0-9]%n", month, &len) == 1 && len) {
            const char *names[] = {"jan","feb","fev","mar","apr","abr","may","mai","jun",
                                   "jul","aug","ago","sep","set","oct","out","nov","dec","dez"};
            bool known = false;
            for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); i++)
                if (!strcasecmp(month, names[i])) known = true;
            len = known ? day + len : 0;
        }
    }
    if (!len || (s[len] && s[len] != ' ' && s[len] != '\t')) len = 0;
    const char *rest = s + len;
    if (len && !rest[strspn(rest, " \t")]) return masked;
    free(masked);
    char *out = malloc((size_t)len + sizeof(" •••"));
    if (out) snprintf(out, (size_t)len + sizeof(" •••"), "%.*s%s•••", len, s, len ? " " : "");
    return out;
}

/* Start from the configured theme on every frame so midnight restores
 * the original colors and explicitly selected themes stay unchanged. */
static inline Theme phase_palette(Theme t, SkyPhase phase) {
    if (strcmp(t.name, "Travessia") || phase == NIGHT) return t;
    if (phase == DAY) {
        t.clock = (ColorRgb){12, 52, 86};
        t.clock_border = (ColorRgb){42, 100, 133};
        t.widget_title = (ColorRgb){162, 61, 10};
        t.brand_fg = (ColorRgb){216, 233, 240};
        t.header_border = (ColorRgb){248, 252, 253};
        t.widget_border = (ColorRgb){189, 213, 224};
        t.widget_body = (ColorRgb){22, 49, 70};
        t.subtitle = (ColorRgb){68, 94, 113};
        t.accent_a = (ColorRgb){9, 91, 163};
        t.accent_b = (ColorRgb){104, 61, 152};
        t.accent_ok = (ColorRgb){0, 106, 85};
        t.accent_today = (ColorRgb){180, 34, 51};
    } else if (phase == DAWN) {
        t.clock = (ColorRgb){67, 41, 78};
        t.clock_border = (ColorRgb){113, 70, 99};
        t.widget_title = (ColorRgb){153, 52, 37};
        t.brand_fg = (ColorRgb){242, 217, 206};
        t.header_border = (ColorRgb){255, 246, 237};
        t.widget_border = (ColorRgb){228, 195, 183};
        t.widget_body = (ColorRgb){63, 40, 59};
        t.subtitle = (ColorRgb){108, 78, 83};
        t.accent_a = (ColorRgb){53, 85, 133};
        t.accent_b = (ColorRgb){121, 56, 126};
        t.accent_ok = (ColorRgb){15, 100, 89};
        t.accent_today = (ColorRgb){169, 24, 65};
    } else {
        t.clock = (ColorRgb){255, 241, 202};
        t.clock_border = (ColorRgb){255, 181, 169};
        t.widget_title = (ColorRgb){255, 205, 103};
        t.brand_fg = (ColorRgb){46, 23, 44};
        t.header_border = (ColorRgb){72, 37, 60};
        t.widget_border = (ColorRgb){111, 62, 81};
        t.widget_body = (ColorRgb){255, 238, 226};
        t.subtitle = (ColorRgb){229, 188, 193};
        t.accent_a = (ColorRgb){255, 178, 147};
        t.accent_b = (ColorRgb){244, 186, 243};
    }
    t.footer = t.widget_body;
    t.date = t.brand_bg = t.footer_key = t.clock;
    return t;
}

/* Position of the sun or moon after part of its time above the horizon.
 * Half of an ellipse, in cells horizontally and half cells vertically:
 * fast near the horizon and slow overhead. y counts up from the bottom. */
static inline void sky_path(int elapsed, int length, int cols, int margin,
                            int low, int high, int *x, int *y) {
    const long long half = length, p = elapsed;
    long long u = 2 * p - half, square = half * half - u * u;
    long long lo = 0, hi = half;
    while (lo < hi) {
        long long mid = (lo + hi + 1) / 2;
        if (mid * mid <= square) lo = mid;
        else hi = mid - 1;
    }
    *x = margin + (int)(p * (cols - 1 - 2 * margin) / half);
    *y = low + (int)((high - low) * lo / half);
}

typedef struct {
    int scale, clock_width, sky, footer, gap;
    bool stacked, date;
    int zoom;             /* cells per pixel of the sky */
} Layout;

/* Rows are budgeted from the outside in. A scale of zero means plain text. */
static inline Layout layout_for(int rows, int cols, int count, int size,
                                bool seconds, bool date) {
    Layout l = {.zoom = 1};
    l.footer = rows >= 28 ? 3 : rows >= 4 ? 1 : 0;
    l.stacked = count > 1 && cols < count * 26;
    l.gap = rows >= 28 && count ? 1 : 0;
    int groups = l.stacked ? count : 1;
    int reserve = count ? groups * (l.stacked ? 3 : 7) : 0;
    int room = rows - l.footer - l.gap - reserve;
    int digits = seconds ? 8 : 5;
    int width = digits * ECLOCK_GLYPH_COLS + (digits - 1) * ECLOCK_CHAR_SPACING;
    l.date = date && rows - l.footer >= 2 && (room >= 2 || !count);
    int extra = l.date ? 1 : 0;
    for (int s = size; s >= 1; s--) {
        if (width * s <= cols - 2 && clock_digits_height(s) + extra <= room) {
            l.scale = s;
            break;
        }
    }
    l.clock_width = l.scale ? width * l.scale : digits;
    int content = (l.scale ? clock_digits_height(l.scale) : 1) + extra;
    int padding = rows >= 42 ? 9 : rows >= 34 ? 7 : rows >= 28 ? 5 : 3;
    l.sky = content + padding;
    if (l.sky > room) l.sky = room;
    if (l.sky < content) l.sky = content;
    if (!count) l.sky = rows - l.footer;
    return l;
}

/* The whole window for the sky, with the largest digits that fit. */
static inline Layout rest_layout(int rows, int cols, bool seconds, bool date) {
    Layout l = layout_for(rows, cols, 0, 3, seconds, date);
    if (cols >= 184 && rows >= 42) {
        /* Larger pixels for the landscape too, or it would look lost under
         * an empty sky. The mountains need some room beside the digits. */
        if ((cols - l.clock_width) / 4 < 16) l = layout_for(rows, cols, 0, 2, seconds, date);
        l.zoom = 2;
    }
    l.sky = rows;
    l.footer = 0;
    return l;
}

#endif
