#include "terminal.h"

#include <stdio.h>
#include <stdlib.h>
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
        /* Show cursor and leave alternate screen */
        printf("\033[?25h\033[?1049l");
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

    /* Enter alternate screen and hide cursor */
    printf("\033[?1049h\033[?25l");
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

void terminal_clear(void) {
    printf("\033[2J\033[H");
}

void terminal_move_to(int row, int col) {
    printf("\033[%d;%dH", row, col);
}

void terminal_set_fg(ColorRgb color) {
    printf("\033[38;2;%u;%u;%um", color.r, color.g, color.b);
}

void terminal_set_bg(ColorRgb color) {
    printf("\033[48;2;%u;%u;%um", color.r, color.g, color.b);
}

void terminal_reset_style(void) {
    printf("\033[0m");
}

void terminal_set_bold(bool enable) {
    if (enable) {
        printf("\033[1m");
    } else {
        printf("\033[22m");
    }
}

void terminal_set_italic(bool enable) {
    if (enable) {
        printf("\033[3m");
    } else {
        printf("\033[23m");
    }
}

void terminal_write(const char *text) {
    if (text) {
        fputs(text, stdout);
    }
}

void terminal_write_n(const char *text, int n) {
    if (text && n > 0) {
        fwrite(text, 1, n, stdout);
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
            return (int)c;
        }
    } else if (ret < 0 && s_resized) {
        s_resized = 0;
        return ECLOCK_KEY_RESIZE;
    }

    return ECLOCK_KEY_TIMEOUT;
}
