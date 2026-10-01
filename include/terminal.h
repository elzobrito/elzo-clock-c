#ifndef ECLOCK_TERMINAL_H
#define ECLOCK_TERMINAL_H

#include "theme.h"
#include <stdbool.h>

#define ECLOCK_KEY_TIMEOUT (-1)
#define ECLOCK_KEY_RESIZE  (-2)
#define ECLOCK_KEY_IGNORE  (-3)
#define ECLOCK_KEY_UP      (-4)
#define ECLOCK_KEY_DOWN    (-5)
#define ECLOCK_KEY_ESC     (27)

int terminal_init(void);
void terminal_restore(void);
int terminal_get_size(int *rows, int *cols);

void terminal_clear(void);
void terminal_begin_frame(void);
void terminal_end_frame(void);
void terminal_clear_to_eol(void);
void terminal_move_to(int row, int col);
void terminal_set_fg(ColorRgb color);
void terminal_set_bg(ColorRgb color);
void terminal_reset_style(void);
void terminal_set_bold(bool enable);
void terminal_set_italic(bool enable);
void terminal_write(const char *text);
void terminal_write_n(const char *text, int n);
void terminal_flush(void);

int terminal_poll_key(int timeout_ms);
bool terminal_was_resized(void);
void terminal_clear_resized(void);

#endif /* ECLOCK_TERMINAL_H */
