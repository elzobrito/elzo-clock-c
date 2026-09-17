#ifndef ECLOCK_CLOCK_DIGITS_H
#define ECLOCK_CLOCK_DIGITS_H

#define ECLOCK_GLYPH_COLS 6
#define ECLOCK_GLYPH_ROWS 5
#define ECLOCK_CHAR_SPACING 1

int clock_digits_height(int scale);
int clock_digits_char_width(int scale);

/* Renders a time string (e.g. "16:20:00") into an array of allocated strings.
 * Returns the number of lines (GLYPH_ROWS * scale), or -1 on failure.
 */
int clock_digits_render_time(const char *time_str, int scale, char ***out_lines, int *out_count);
void clock_digits_free_lines(char **lines, int count);

/* Render a single character glyph lines */
int clock_digits_render_char(char c, int scale, char ***out_lines, int *out_count);

#endif /* ECLOCK_CLOCK_DIGITS_H */
