#include "terminal.h"

#include <stdio.h>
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

void terminal_restore(void) {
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

static void buf_append(const char *str) {
    if (!str) return;
    size_t len = strlen(str);
    if (s_in_frame) {
        if (s_frame_len + len < FRAME_BUF_CAP) {
            memcpy(s_frame_buf + s_frame_len, str, len);
            s_frame_len += len;
            s_frame_buf[s_frame_len] = '\0';
        }
    } else {
        fputs(str, stdout);
    }
}

static void buf_append_n(const char *str, size_t len) {
    if (!str || len == 0) return;
    if (s_in_frame) {
        if (s_frame_len + len < FRAME_BUF_CAP) {
            memcpy(s_frame_buf + s_frame_len, str, len);
            s_frame_len += len;
            s_frame_buf[s_frame_len] = '\0';
        }
    } else {
        fwrite(str, 1, len, stdout);
    }
}

void terminal_begin_frame(void) {
    s_frame_len = 0;
    s_in_frame = true;
    /* Begin synchronized update + home cursor */
    buf_append("\033[?2025h\033[H");
}

void terminal_end_frame(void) {
    if (!s_in_frame) return;
    /* End synchronized update */
    buf_append("\033[?2025l");
    if (s_frame_len > 0) {
        fwrite(s_frame_buf, 1, s_frame_len, stdout);
        fflush(stdout);
    }
    s_in_frame = false;
    s_frame_len = 0;
}

void terminal_clear_to_eol(void) {
    buf_append("\033[K");
}

void terminal_clear(void) {
    if (s_in_frame) {
        buf_append("\033[2J\033[H");
    } else {
        printf("\033[2J\033[H");
        fflush(stdout);
    }
}

void terminal_move_to(int row, int col) {
    char buf[32];
    snprintf(buf, sizeof(buf), "\033[%d;%dH", row, col);
    buf_append(buf);
}

void terminal_set_fg(ColorRgb color) {
    char buf[48];
    snprintf(buf, sizeof(buf), "\033[38;2;%u;%u;%um", color.r, color.g, color.b);
    buf_append(buf);
}

void terminal_set_bg(ColorRgb color) {
    char buf[48];
    snprintf(buf, sizeof(buf), "\033[48;2;%u;%u;%um", color.r, color.g, color.b);
    buf_append(buf);
}

void terminal_reset_style(void) {
    buf_append("\033[0m");
}

void terminal_set_bold(bool enable) {
    buf_append(enable ? "\033[1m" : "\033[22m");
}

void terminal_set_italic(bool enable) {
    buf_append(enable ? "\033[3m" : "\033[23m");
}

void terminal_write(const char *text) {
    buf_append(text);
}

void terminal_write_n(const char *text, int n) {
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
