#ifndef ECLOCK_DISPLAY_H
#define ECLOCK_DISPLAY_H

#include "clock_digits.h"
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

typedef struct {
    int scale, clock_width, sky, footer, gap;
    bool stacked, date;
} Layout;

/* Rows are budgeted from the outside in. A scale of zero means plain text. */
static inline Layout layout_for(int rows, int cols, int count, int size,
                                bool seconds, bool date) {
    Layout l = {0};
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

#endif
