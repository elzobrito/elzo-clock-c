#include "terminal.h"
#include "config.h"
#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

int main(int argc, char **argv) {
    CliOptions opts;
    char err_msg[256] = {0};

    if (cli_parse(argc, argv, &opts, err_msg, sizeof(err_msg)) != 0) {
        fprintf(stderr, "eclock: %s\n\n%s\n", err_msg, cli_usage());
        return 2;
    }

    if (opts.show_help) {
        printf("%s\n", cli_usage());
        return 0;
    }

    Config cfg;
    if (config_load(&cfg, NULL) != 0) {
        config_default(&cfg);
    }

    if (opts.has_esaa_root) {
        if (cli_apply_esaa_root(&cfg, opts.esaa_root, err_msg, sizeof(err_msg)) != 0) {
            fprintf(stderr, "eclock: %s\n", err_msg);
            config_free(&cfg);
            return 2;
        }
    }

    if (terminal_init() != 0) {
        fprintf(stderr, "eclock: erro ao inicializar terminal (requer uma TTY interativa)\n");
        config_free(&cfg);
        return 1;
    }

    App app;
    app_init(&app, &cfg);

    bool running = true;
    while (running) {
        app_tick(&app);
        app_draw(&app);

        int key = terminal_poll_key(100);
        switch (key) {
            case 'q':
            case ECLOCK_KEY_ESC:
                running = false;
                break;
            case 'r':
                app_refresh_widgets(&app, true);
                break;
            case 's':
                app_toggle_seconds(&app);
                break;
            case 'd':
                app_toggle_date(&app);
                break;
            case '+':
            case '=':
                app_grow(&app);
                break;
            case '-':
                app_shrink(&app);
                break;
            case ECLOCK_KEY_RESIZE:
                /* Redraw on next frame */
                break;
            default:
                break;
        }
    }

    app_free(&app);
    terminal_restore();
    return 0;
}
