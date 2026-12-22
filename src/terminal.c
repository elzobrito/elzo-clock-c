#include "terminal.h"

#include <stdio.h>
#include <locale.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <poll.h>
#include <sys/ioctl.h>

static struct termios s_orig_termios;
static bool s_is_raw = false;
static volatile sig_atomic_t s_resized = 0;
static volatile sig_atomic_t s_interrupted = 0;

static void sigwinch_handler(int sig) {
    (void)sig;
    s_resized = 1;
}

static void sigint_handler(int sig) {
    (void)sig;
    s_interrupted = 1;
}

static void release_screens(void);

void terminal_restore(void) {
    release_screens();
    if (s_is_raw) {
        /* Show cursor, leave alternate screen, disable mouse reporting */
        printf("\033[?1000l\033[?1002l\033[?1003l\033[?1006l\033[?25h\033[?1049l");
        fflush(stdout);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &s_orig_termios);
        s_is_raw = false;
    }
}

int terminal_init(void) {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        return -1;
    }

    if (tcgetattr(STDIN_FILENO, &s_orig_termios) == -1) {
        return -1;
    }

    /* Only character widths depend on the locale. Keep date formatting stable. */
    setlocale(LC_CTYPE, "");
    if (MB_CUR_MAX == 1) setlocale(LC_CTYPE, "C.UTF-8");
    atexit(terminal_restore);

    struct termios raw = s_orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag |= OPOST; /* keep newline translation */
    raw.c_cflag |= CS8;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1; /* 100ms */

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        return -1;
    }
    s_is_raw = true;

    struct sigaction sa;
    sa.sa_handler = sigwinch_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGWINCH, &sa, NULL);

    sa.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* Enter alternate screen, hide cursor, disable mouse reporting modes */
    printf("\033[?1049h\033[?25l\033[?1000l\033[?1002l\033[?1003l\033[?1006l");
    fflush(stdout);

    return 0;
}

int terminal_get_size(int *rows, int *cols) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
        if (rows) *rows = 24;
        if (cols) *cols = 80;
        return -1;
    }
    if (rows) *rows = ws.ws_row;
    if (cols) *cols = ws.ws_col;
    return 0;
}

#define FRAME_BUF_CAP (128 * 1024)
static char s_frame_buf[FRAME_BUF_CAP];
static size_t s_frame_len = 0;
static bool s_in_frame = false;

/* A large, true-color frame may span several buffer loads. Never drop
 * the tail (especially the reset and synchronized-update terminator). */
static void buf_append_n(const char *str, size_t len) {
    if (!str || !len) return;
    if (s_in_frame && len > FRAME_BUF_CAP - s_frame_len) {
        fwrite(s_frame_buf, 1, s_frame_len, stdout);
        s_frame_len = 0;
    }
    if (s_in_frame && len <= FRAME_BUF_CAP) {
        memcpy(s_frame_buf + s_frame_len, str, len);
        s_frame_len += len;
    } else {
        fwrite(str, 1, len, stdout);
    }
}

static void buf_append(const char *str) {
    if (str) buf_append_n(str, strlen(str));
}

/* Compose the final image before emitting ANSI. Terminals without synchronized
 * updates must never see the background passes underneath text and digits. */
typedef struct {
    ColorRgb fg, bg;
    bool has_fg, has_bg, bold, italic;
} Style;

typedef struct {
    Style style;
    int width;                 /* zero for the trailing cell of a wide glyph */
    size_t offset, length;     /* UTF-8 including any combining characters */
} Cell;

typedef struct {
    Cell *cells;
    char *text;
    size_t used, capacity;
    int rows, cols;
} Screen;

static Screen current, previous;
static Style pen;
static int cursor_row, cursor_col;
static bool composing, invalidated, failed;

static void release_screens(void) {
    free(previous.cells);
    free(previous.text);
    free(current.cells);
    free(current.text);
    previous = current = (Screen){0};
}

static bool prepare_screen(void) {
    int rows, cols;
    terminal_get_size(&rows, &cols);
    if (rows <= 0 || cols <= 0) return false;
    size_t count = (size_t)rows * cols;
    /* Bound allocation for extreme window sizes reported by the PTY. */
    if (count > 1024 * 1024) return false;
    if (current.rows != rows || current.cols != cols) {
        Cell *cells = calloc(count, sizeof(Cell));
        if (!cells) return false;
        free(current.cells);
        current.cells = cells;
        current.rows = rows;
        current.cols = cols;
    } else {
        memset(current.cells, 0, count * sizeof(Cell));
    }
    current.used = 0;
    pen = (Style){0};
    cursor_row = cursor_col = 0;
    invalidated = previous.rows != rows || previous.cols != cols;
    failed = false;
    return true;
}

static void compose_text(const char *s, size_t len) {
    if (!len || failed || cursor_row < 0 || cursor_row >= current.rows ||
        cursor_col < 0 || cursor_col > current.cols) return;

    /* Offsets survive realloc; no per-cell allocations or fixed glyph limit. */
    if (len > current.capacity - current.used) {
        size_t cap = 2 * (current.used + len) + 4096;
        char *text = realloc(current.text, cap);
        if (!text) {
            failed = true;
            return;
        }
        current.text = text;
        current.capacity = cap;
    }
    Cell *line = current.cells + (size_t)cursor_row * current.cols;
    while (len) {
        size_t n = 1;
        int width = 1;
        if ((unsigned char)*s >= 128) {
            mbstate_t state = {0};
            wchar_t ch;
            n = mbrtowc(&ch, s, len, &state);
            if (!n || n > len) n = 1;
            else width = wcwidth(ch);
        }
        if (width < 0) width = 1;
        if (width > current.cols - cursor_col) break;
        Cell *cell = line + cursor_col;
        if (width) {
            *cell = (Cell){pen, width, current.used, 0};
            if (width == 2) cell[1] = (Cell){0};
            cursor_col += width;
        } else {
            if (cell > line) cell--;
            if (!cell->width && cell > line) cell--;
            if (cursor_col == 0 || !cell->width || cell->offset + cell->length != current.used) {
                /* A detached combining mark must not discard the rest of a label. */
                s += n;
                len -= n;
                continue;
            }
        }
        memcpy(current.text + current.used, s, n);
        current.used += n;
        cell->length += n;
        s += n;
        len -= n;
    }
}

static bool unchanged(size_t i) {
    if (invalidated) return false;
    const Cell *a = &current.cells[i], *b = &previous.cells[i];
    return a->length == b->length && a->width == b->width &&
           !memcmp(&a->style, &b->style, sizeof(Style)) &&
           !memcmp(current.text + a->offset, previous.text + b->offset, a->length);
}

static void apply_style(Style old, Style next) {
    if ((old.has_fg && !next.has_fg) || (old.has_bg && !next.has_bg)) {
        terminal_reset_style();
        old = (Style){0};
    }
    if (next.has_fg && (!old.has_fg || memcmp(&old.fg, &next.fg, sizeof(ColorRgb))))
        terminal_set_fg(next.fg);
    if (next.has_bg && (!old.has_bg || memcmp(&old.bg, &next.bg, sizeof(ColorRgb))))
        terminal_set_bg(next.bg);
    if (next.bold != old.bold) terminal_set_bold(next.bold);
    if (next.italic != old.italic) terminal_set_italic(next.italic);
}

/* Emit contiguous changes at their final coordinates. A repeated frame
 * (for example, polling a widget with the same result) writes zero bytes. */
static void present_screen(void) {
    Style active = {0};
    for (int r = 0; r < current.rows; r++) {
        int next_col = -1;
        for (int c = 0; c < current.cols; c++) {
            size_t i = (size_t)r * current.cols + c;
            const Cell *cell = &current.cells[i];
            if (!cell->width || unchanged(i)) continue;
            if (!s_frame_len) buf_append("\033[?2026h");
            if (c != next_col) terminal_move_to(r + 1, c + 1);
            apply_style(active, cell->style);
            active = cell->style;
            buf_append_n(current.text + cell->offset, cell->length);
            next_col = c + cell->width;
        }
    }
    Screen swap = previous;
    previous = current;
    current = swap;
}

void terminal_begin_frame(void) {
    s_frame_len = 0;
    s_in_frame = true;
    composing = prepare_screen();
    if (!composing) {
        /* Low memory: fall back to the original buffered writer. */
        release_screens();
        buf_append("\033[?2026h\033[H");
    }
}

void terminal_end_frame(void) {
    if (!s_in_frame) return;
    if (composing) {
        composing = false;
        if (!failed) present_screen();
    }
    if (s_frame_len) {
        buf_append("\033[0m\033[?2026l");
        fwrite(s_frame_buf, 1, s_frame_len, stdout);
        fflush(stdout);
    }
    s_in_frame = false;
    s_frame_len = 0;
}

void terminal_clear_to_eol(void) {
    if (composing) {
        int from = cursor_col;
        for (int i = from; i >= 0 && i < current.cols; i++) compose_text(" ", 1);
        cursor_col = from;
        return;
    }
    buf_append("\033[K");
}

void terminal_clear(void) {
    if (composing) {
        invalidated = true;
        cursor_row = cursor_col = 0;
        return;
    }
    if (s_in_frame) {
        buf_append("\033[2J\033[H");
    } else {
        printf("\033[2J\033[H");
        fflush(stdout);
    }
}

void terminal_move_to(int row, int col) {
    if (composing) {
        cursor_row = row - 1;
        cursor_col = col - 1;
        return;
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "\033[%d;%dH", row, col);
    buf_append(buf);
}

void terminal_set_fg(ColorRgb color) {
    if (composing) {
        pen.fg = color;
        pen.has_fg = true;
        return;
    }
    char buf[48];
    snprintf(buf, sizeof(buf), "\033[38;2;%u;%u;%um", color.r, color.g, color.b);
    buf_append(buf);
}

void terminal_set_bg(ColorRgb color) {
    if (composing) {
        pen.bg = color;
        pen.has_bg = true;
        return;
    }
    char buf[48];
    snprintf(buf, sizeof(buf), "\033[48;2;%u;%u;%um", color.r, color.g, color.b);
    buf_append(buf);
}

void terminal_reset_style(void) {
    if (composing) {
        pen = (Style){0};
        return;
    }
    buf_append("\033[0m");
}

void terminal_set_bold(bool enable) {
    if (composing) {
        pen.bold = enable;
        return;
    }
    buf_append(enable ? "\033[1m" : "\033[22m");
}

void terminal_set_italic(bool enable) {
    if (composing) {
        pen.italic = enable;
        return;
    }
    buf_append(enable ? "\033[3m" : "\033[23m");
}

void terminal_write(const char *text) {
    if (composing) {
        if (text) compose_text(text, strlen(text));
        return;
    }
    buf_append(text);
}

void terminal_write_n(const char *text, int n) {
    if (composing) {
        if (text && n > 0) compose_text(text, (size_t)n);
        return;
    }
    if (n > 0) {
        buf_append_n(text, (size_t)n);
    }
}

void terminal_flush(void) {
    fflush(stdout);
}

bool terminal_was_resized(void) {
    return s_resized != 0;
}

void terminal_clear_resized(void) {
    s_resized = 0;
}

static int read_next_byte_timeout(int timeout_ms) {
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    pfd.revents = 0;
    int ret = poll(&pfd, 1, timeout_ms);
    if (ret > 0 && (pfd.revents & POLLIN)) {
        unsigned char c = 0;
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) return (int)c;
    }
    return -1;
}

int terminal_poll_key(int timeout_ms) {
    if (s_interrupted) {
        return 'q';
    }
    if (s_resized) {
        s_resized = 0;
        return ECLOCK_KEY_RESIZE;
    }

    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    pfd.revents = 0;

    int ret = poll(&pfd, 1, timeout_ms);
    if (ret > 0 && (pfd.revents & POLLIN)) {
        unsigned char c = 0;
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) {
            if (c == 27) {
                /* Check if this is an escape sequence or standalone ESC key */
                int c2 = read_next_byte_timeout(35);
                if (c2 == -1) {
                    return ECLOCK_KEY_ESC;
                }

                if (c2 == '[') {
                    int c3 = read_next_byte_timeout(35);
                    if (c3 == -1) {
                        return ECLOCK_KEY_IGNORE;
                    }

                    if (c3 == 'A') return ECLOCK_KEY_UP;
                    if (c3 == 'B') return ECLOCK_KEY_DOWN;

                    if (c3 == 'M') {
                        /* X10 / normal mouse mode: consume 3 following data bytes */
                        read_next_byte_timeout(35);
                        read_next_byte_timeout(35);
                        read_next_byte_timeout(35);
                        return ECLOCK_KEY_IGNORE;
                    }

                    /* Parameterized CSI sequence: e.g. SGR mouse \033[<64;X;YM or \033[5~ */
                    int cur = c3;
                    while (cur != -1 && (cur < 0x40 || cur > 0x7E)) {
                        cur = read_next_byte_timeout(35);
                    }
                    return ECLOCK_KEY_IGNORE;
                } else if (c2 == 'O') {
                    /* SS3 application keypad / cursor: \033OA, \033OB, etc. */
                    int c3 = read_next_byte_timeout(35);
                    if (c3 == 'A') return ECLOCK_KEY_UP;
                    if (c3 == 'B') return ECLOCK_KEY_DOWN;
                    return ECLOCK_KEY_IGNORE;
                } else {
                    /* Alt + character: already consumed c2 */
                    return ECLOCK_KEY_IGNORE;
                }
            }
            return (int)c;
        }
    } else if (ret < 0 && s_resized) {
        s_resized = 0;
        return ECLOCK_KEY_RESIZE;
    }

    return ECLOCK_KEY_TIMEOUT;
}
