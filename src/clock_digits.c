#include "clock_digits.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

static const char *BLOCK = "█";

typedef struct {
    uint16_t segs[8];
    int count;
} RowDef;

typedef struct {
    RowDef rows[ECLOCK_GLYPH_ROWS];
} CharMatrix;

static int clamp_scale(int scale) {
    if (scale < 1) return 1;
    if (scale > 3) return 3;
    return scale;
}

int clock_digits_height(int scale) {
    return ECLOCK_GLYPH_ROWS * clamp_scale(scale);
}

int clock_digits_char_width(int scale) {
    return ECLOCK_GLYPH_COLS * clamp_scale(scale);
}

static bool get_char_matrix(char c, CharMatrix *out) {
    memset(out, 0, sizeof(*out));
    switch (c) {
        case '0':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[2] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[3] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '1':
            out->rows[0] = (RowDef){{0, 4}, 2};
            out->rows[1] = (RowDef){{2, 2}, 2};
            out->rows[2] = (RowDef){{2, 2}, 2};
            out->rows[3] = (RowDef){{2, 2}, 2};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '2':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{4, 2}, 2};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{0, 2}, 2};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '3':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{4, 2}, 2};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{4, 2}, 2};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '4':
            out->rows[0] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[1] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{4, 2}, 2};
            out->rows[4] = (RowDef){{4, 2}, 2};
            return true;
        case '5':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{0, 2}, 2};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{4, 2}, 2};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '6':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{0, 2}, 2};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '7':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{4, 2}, 2};
            out->rows[2] = (RowDef){{4, 2}, 2};
            out->rows[3] = (RowDef){{4, 2}, 2};
            out->rows[4] = (RowDef){{4, 2}, 2};
            return true;
        case '8':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case '9':
            out->rows[0] = (RowDef){{0, 6}, 2};
            out->rows[1] = (RowDef){{0, 2, 2, 2}, 4};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{4, 2}, 2};
            out->rows[4] = (RowDef){{0, 6}, 2};
            return true;
        case ':':
            out->rows[0] = (RowDef){{0, 0}, 0};
            out->rows[1] = (RowDef){{2, 2}, 2};
            out->rows[2] = (RowDef){{0, 0}, 0};
            out->rows[3] = (RowDef){{2, 2}, 2};
            out->rows[4] = (RowDef){{0, 0}, 0};
            return true;
        case '.':
            out->rows[0] = (RowDef){{0, 0}, 0};
            out->rows[1] = (RowDef){{0, 0}, 0};
            out->rows[2] = (RowDef){{0, 0}, 0};
            out->rows[3] = (RowDef){{0, 0}, 0};
            out->rows[4] = (RowDef){{2, 2}, 2};
            return true;
        case '-':
            out->rows[0] = (RowDef){{0, 0}, 0};
            out->rows[1] = (RowDef){{0, 0}, 0};
            out->rows[2] = (RowDef){{0, 6}, 2};
            out->rows[3] = (RowDef){{0, 0}, 0};
            out->rows[4] = (RowDef){{0, 0}, 0};
            return true;
        default:
            return false;
    }
}

static char *render_row_to_string(const RowDef *row, int scale) {
    int target_cols = ECLOCK_GLYPH_COLS * scale;
    /* allocate generous buffer: up to 3 bytes per utf-8 block + null */
    size_t buf_cap = (size_t)target_cols * 4 + 16;
    char *buf = malloc(buf_cap);
    if (!buf) return NULL;
    buf[0] = '\0';
    size_t len = 0;
    int col_count = 0;

    bool on = false;
    for (int i = 0; i < row->count; i++) {
        int n = (int)row->segs[i] * scale;
        if (on) {
            for (int k = 0; k < n; k++) {
                memcpy(buf + len, BLOCK, 3);
                len += 3;
                col_count++;
            }
        } else {
            for (int k = 0; k < n; k++) {
                buf[len++] = ' ';
                col_count++;
            }
        }
        on = !on;
    }

    while (col_count < target_cols) {
        buf[len++] = ' ';
        col_count++;
    }
    buf[len] = '\0';
    return buf;
}

int clock_digits_render_char(char c, int scale, char ***out_lines, int *out_count) {
    scale = clamp_scale(scale);
    int total_rows = ECLOCK_GLYPH_ROWS * scale;
    char **lines = calloc((size_t)total_rows, sizeof(char *));
    if (!lines) return -1;

    CharMatrix matrix;
    get_char_matrix(c, &matrix);

    int line_idx = 0;
    for (int r = 0; r < ECLOCK_GLYPH_ROWS; r++) {
        char *rendered_row = render_row_to_string(&matrix.rows[r], scale);
        if (!rendered_row) {
            clock_digits_free_lines(lines, line_idx);
            return -1;
        }
        for (int s = 0; s < scale; s++) {
            lines[line_idx++] = strdup(rendered_row);
        }
        free(rendered_row);
    }

    *out_lines = lines;
    *out_count = total_rows;
    return total_rows;
}

int clock_digits_render_time(const char *time_str, int scale, char ***out_lines, int *out_count) {
    if (!time_str) return -1;
    scale = clamp_scale(scale);
    int height = ECLOCK_GLYPH_ROWS * scale;
    size_t time_len = strlen(time_str);

    char **lines = calloc((size_t)height, sizeof(char *));
    if (!lines) return -1;

    for (int r = 0; r < height; r++) {
        lines[r] = calloc(1, sizeof(char));
    }

    int spacing = ECLOCK_CHAR_SPACING * scale;
    char space_buf[32];
    if (spacing > 31) spacing = 31;
    memset(space_buf, ' ', (size_t)spacing);
    space_buf[spacing] = '\0';

    for (size_t i = 0; i < time_len; i++) {
        char c = time_str[i];
        char **glyph_lines = NULL;
        int glyph_count = 0;
        if (clock_digits_render_char(c, scale, &glyph_lines, &glyph_count) < 0) {
            clock_digits_free_lines(lines, height);
            return -1;
        }

        for (int r = 0; r < height; r++) {
            size_t cur_len = strlen(lines[r]);
            size_t glyph_line_len = strlen(glyph_lines[r]);
            size_t add_space = (i > 0) ? (size_t)spacing : 0;
            size_t new_len = cur_len + add_space + glyph_line_len + 1;

            char *new_line = realloc(lines[r], new_len);
            if (!new_line) {
                clock_digits_free_lines(glyph_lines, glyph_count);
                clock_digits_free_lines(lines, height);
                return -1;
            }
            lines[r] = new_line;

            if (i > 0) {
                memcpy(lines[r] + cur_len, space_buf, add_space);
                cur_len += add_space;
            }
            memcpy(lines[r] + cur_len, glyph_lines[r], glyph_line_len);
            lines[r][cur_len + glyph_line_len] = '\0';
        }

        clock_digits_free_lines(glyph_lines, glyph_count);
    }

    *out_lines = lines;
    *out_count = height;
    return height;
}

void clock_digits_free_lines(char **lines, int count) {
    if (!lines) return;
    for (int i = 0; i < count; i++) {
        free(lines[i]);
    }
    free(lines);
}
