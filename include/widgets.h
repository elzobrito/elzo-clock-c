#ifndef ECLOCK_WIDGETS_H
#define ECLOCK_WIDGETS_H

#include "config.h"
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <sys/types.h>

typedef struct {
    char title[64];
    char *argv[ECLOCK_MAX_WIDGET_ARGV];
    int argc;
    char *command;
    uint64_t refresh_secs;
    uint64_t timeout_secs;

    time_t last_run;
    char *output;
    char running_hint[32];
    bool is_running;

    pid_t child_pid;
    bool cancel_requested;

    pthread_t worker_thread;
    pthread_mutex_t lock;
    char *pending_output;
    bool has_pending;
} WidgetRuntime;

void widget_runtime_init(WidgetRuntime *w, const WidgetConfig *cfg);
void widget_runtime_free(WidgetRuntime *w);
bool widget_runtime_needs_refresh(const WidgetRuntime *w);
void widget_runtime_refresh(WidgetRuntime *w, const SecurityConfig *sec);
bool widget_runtime_poll(WidgetRuntime *w);

/* Standalone execution of widget command with timeout and security checks */
char *widget_execute_command(const WidgetConfig *cfg, const SecurityConfig *sec);

#endif /* ECLOCK_WIDGETS_H */
