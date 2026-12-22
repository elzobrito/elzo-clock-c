#include "widgets.h"
#include "sanitize.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>

#define MAX_WIDGET_OUTPUT_BYTES (64 * 1024)

typedef struct {
    WidgetRuntime *w;
    WidgetConfig cfg;
    SecurityConfig sec;
} WorkerArgs;

static bool check_allowlist(const char *cmd_or_bin, const SecurityConfig *sec) {
    if (sec->allowlist_count == 0) {
        return true;
    }
    const char *base = strrchr(cmd_or_bin, '/');
    base = base ? base + 1 : cmd_or_bin;

    for (int i = 0; i < sec->allowlist_count; i++) {
        const char *allowed = sec->allowlist[i];
        const char *allowed_base = strrchr(allowed, '/');
        allowed_base = allowed_base ? allowed_base + 1 : allowed_base;
        if (strcmp(base, allowed_base) == 0) {
            return true;
        }
    }
    return false;
}

static void fix_utf8_truncation(char *buf, size_t *len) {
    if (*len == 0) return;
    size_t i = *len;
    /* Backtrack continuation bytes (10xxxxxx) */
    while (i > 0 && ((unsigned char)buf[i - 1] & 0xC0) == 0x80) {
        i--;
    }
    if (i > 0) {
        unsigned char lead = (unsigned char)buf[i - 1];
        size_t needed = 0;
        if ((lead & 0xE0) == 0xC0) needed = 2;
        else if ((lead & 0xF0) == 0xE0) needed = 3;
        else if ((lead & 0xF8) == 0xF0) needed = 4;

        if (needed > 0 && (*len - (i - 1)) < needed) {
            *len = i - 1;
            buf[*len] = '\0';
        }
    }
}

static char *widget_execute_command_internal(const WidgetConfig *cfg, const SecurityConfig *sec, WidgetRuntime *w) {
    bool is_argv = (cfg->argc > 0 && cfg->argv[0] != NULL);
    if (!is_argv && (!cfg->command || cfg->command[0] == '\0')) {
        return strdup("erro: nenhum comando configurado no widget\n");
    }

    if (w) {
        pthread_mutex_lock(&w->lock);
        if (w->cancel_requested) {
            pthread_mutex_unlock(&w->lock);
            return strdup("cancelado\n");
        }
        pthread_mutex_unlock(&w->lock);
    }

    if (is_argv) {
        if (!check_allowlist(cfg->argv[0], sec)) {
            char msg[256];
            snprintf(msg, sizeof(msg), "erro: comando '%s' não autorizado na allowlist\n", cfg->argv[0]);
            return strdup(msg);
        }
    } else {
        if (!sec->allow_shell_command) {
            return strdup("erro: shell command desabilitado por política de segurança\n");
        }
        /* Parse first word of shell command to check allowlist */
        char first_word[64] = {0};
        sscanf(cfg->command, "%63s", first_word);
        if (first_word[0] != '\0' && !check_allowlist(first_word, sec)) {
            char msg[256];
            snprintf(msg, sizeof(msg), "erro: comando '%s' não autorizado na allowlist\n", first_word);
            return strdup(msg);
        }
    }

    int pfd[2];
    if (pipe(pfd) == -1) {
        return strdup("erro: falha ao criar pipe\n");
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return strdup("erro: falha ao criar processo (fork)\n");
    }

    if (pid == 0) {
        /* Child */
        setpgid(0, 0);
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        dup2(pfd[1], STDERR_FILENO);
        close(pfd[1]);

        if (is_argv) {
            char *exec_args[ECLOCK_MAX_WIDGET_ARGV + 1];
            for (int i = 0; i < cfg->argc; i++) {
                exec_args[i] = cfg->argv[i];
            }
            exec_args[cfg->argc] = NULL;
            execvp(exec_args[0], exec_args);
        } else {
            execl("/bin/sh", "sh", "-c", cfg->command, (char *)NULL);
        }
        _exit(127);
    }

    /* Parent */
    close(pfd[1]);

    if (w) {
        pthread_mutex_lock(&w->lock);
        w->child_pid = pid;
        if (w->cancel_requested) {
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
        }
        pthread_mutex_unlock(&w->lock);
    }

    char *buf = malloc(MAX_WIDGET_OUTPUT_BYTES + 1);
    if (!buf) {
        close(pfd[0]);
        kill(-pid, SIGKILL);
        kill(pid, SIGKILL);
        waitpid(pid, NULL, 0);
        if (w) {
            pthread_mutex_lock(&w->lock);
            w->child_pid = 0;
            pthread_mutex_unlock(&w->lock);
        }
        return strdup("erro: memória insuficiente\n");
    }

    size_t total_read = 0;
    int timeout_ms = (int)(cfg->timeout_secs > 0 ? cfg->timeout_secs * 1000 : 15000);
    int remaining_ms = timeout_ms;
    struct pollfd fds;
    fds.fd = pfd[0];
    fds.events = POLLIN;

    while (total_read < MAX_WIDGET_OUTPUT_BYTES) {
        struct timespec start_ts, end_ts;
        clock_gettime(CLOCK_MONOTONIC, &start_ts);

        int pret = poll(&fds, 1, remaining_ms);
        clock_gettime(CLOCK_MONOTONIC, &end_ts);
        int elapsed_ms = (int)((end_ts.tv_sec - start_ts.tv_sec) * 1000 +
                               (end_ts.tv_nsec - start_ts.tv_nsec) / 1000000);
        remaining_ms -= elapsed_ms;
        if (remaining_ms < 0) remaining_ms = 0;

        if (pret == 0) {
            /* Timeout! */
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
            close(pfd[0]);
            waitpid(pid, NULL, 0);
            if (w) {
                pthread_mutex_lock(&w->lock);
                w->child_pid = 0;
                pthread_mutex_unlock(&w->lock);
            }
            free(buf);
            return strdup("erro: timeout de execução do widget excedido\n");
        }
        if (pret < 0) {
            if (errno == EINTR) continue;
            break;
        }

        if (fds.revents & (POLLIN | POLLHUP)) {
            ssize_t n = read(pfd[0], buf + total_read, MAX_WIDGET_OUTPUT_BYTES - total_read);
            if (n <= 0) {
                break;
            }
            total_read += (size_t)n;
        }
    }

    close(pfd[0]);
    buf[total_read] = '\0';
    fix_utf8_truncation(buf, &total_read);

    int status = 0;
    waitpid(pid, &status, 0);

    if (w) {
        pthread_mutex_lock(&w->lock);
        w->child_pid = 0;
        pthread_mutex_unlock(&w->lock);
    }

    /* Post-processing: secrets redaction and ANSI/C0 strip */
    char *processed = buf;
    if (sec->redact_widget_output) {
        char *redacted = sanitize_redact_secrets(processed);
        free(processed);
        processed = redacted;
    }

    char *cleaned = sanitize_strip_control_chars(processed);
    free(processed);

    return cleaned;
}

char *widget_execute_command(const WidgetConfig *cfg, const SecurityConfig *sec) {
    return widget_execute_command_internal(cfg, sec, NULL);
}

static void *widget_worker_thread(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    char *result = widget_execute_command_internal(&args->cfg, &args->sec, args->w);

    pthread_mutex_lock(&args->w->lock);
    free(args->w->pending_output);
    args->w->pending_output = result;
    args->w->has_pending = true;
    pthread_mutex_unlock(&args->w->lock);

    for (int i = 0; i < args->cfg.argc; i++) {
        free(args->cfg.argv[i]);
    }
    free(args->cfg.command);
    free(args);
    return NULL;
}

void widget_runtime_init(WidgetRuntime *w, const WidgetConfig *cfg) {
    if (!w || !cfg) return;
    memset(w, 0, sizeof(*w));

    snprintf(w->title, sizeof(w->title), "%s", cfg->title);
    w->argc = cfg->argc;
    for (int i = 0; i < cfg->argc; i++) {
        w->argv[i] = strdup(cfg->argv[i]);
    }
    if (cfg->command) {
        w->command = strdup(cfg->command);
    }
    w->refresh_secs = cfg->refresh_secs > 0 ? cfg->refresh_secs : 1;
    w->timeout_secs = cfg->timeout_secs > 0 ? cfg->timeout_secs : 1;
    w->output = strdup("carregando…\n");
    w->running_hint[0] = '\0';
    w->is_running = false;
    w->child_pid = 0;
    w->cancel_requested = false;
    w->last_run = 0;
    w->has_pending = false;
    w->pending_output = NULL;
    pthread_mutex_init(&w->lock, NULL);
}

void widget_runtime_free(WidgetRuntime *w) {
    if (!w) return;
    if (w->is_running) {
        pthread_mutex_lock(&w->lock);
        w->cancel_requested = true;
        pid_t pid = w->child_pid;
        if (pid > 0) {
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
        }
        pthread_mutex_unlock(&w->lock);

        pthread_join(w->worker_thread, NULL);
        w->is_running = false;
    }
    for (int i = 0; i < w->argc; i++) {
        free(w->argv[i]);
        w->argv[i] = NULL;
    }
    w->argc = 0;
    free(w->command);
    w->command = NULL;
    free(w->output);
    w->output = NULL;
    free(w->pending_output);
    w->pending_output = NULL;
    pthread_mutex_destroy(&w->lock);
}

bool widget_runtime_needs_refresh(const WidgetRuntime *w) {
    if (!w || w->is_running) return false;
    if (w->last_run == 0) return true;
    time_t now = time(NULL);
    return (uint64_t)(now - w->last_run) >= w->refresh_secs;
}

void widget_runtime_refresh(WidgetRuntime *w, const SecurityConfig *sec) {
    if (!w || w->is_running) return;

    WorkerArgs *args = malloc(sizeof(WorkerArgs));
    if (!args) return;
    args->w = w;
    args->sec = *sec;

    memset(&args->cfg, 0, sizeof(args->cfg));
    snprintf(args->cfg.title, sizeof(args->cfg.title), "%s", w->title);
    args->cfg.argc = w->argc;
    for (int i = 0; i < w->argc; i++) {
        args->cfg.argv[i] = strdup(w->argv[i]);
    }
    if (w->command) {
        args->cfg.command = strdup(w->command);
    }
    args->cfg.refresh_secs = w->refresh_secs;
    args->cfg.timeout_secs = w->timeout_secs;

    w->is_running = true;
    /* Keep the interval visible during routine one-second refreshes. */
    if (!w->last_run || w->refresh_secs > 1)
        strncpy(w->running_hint, "executando…", sizeof(w->running_hint) - 1);

    if (pthread_create(&w->worker_thread, NULL, widget_worker_thread, args) != 0) {
        w->is_running = false;
        for (int i = 0; i < args->cfg.argc; i++) free(args->cfg.argv[i]);
        free(args->cfg.command);
        free(args);
    }
}

bool widget_runtime_poll(WidgetRuntime *w) {
    if (!w) return false;
    bool updated = false;
    pthread_mutex_lock(&w->lock);
    if (w->has_pending) {
        free(w->output);
        w->output = w->pending_output;
        w->pending_output = NULL;
        w->has_pending = false;
        pthread_join(w->worker_thread, NULL);
        w->is_running = false;
        w->last_run = time(NULL);
        snprintf(w->running_hint, sizeof(w->running_hint), "↻ %lus", (unsigned long)w->refresh_secs);
        updated = true;
    }
    pthread_mutex_unlock(&w->lock);
    return updated;
}
