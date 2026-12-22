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

    if (opts.has_conv_root) {
        if (cli_apply_conv_root(&cfg, opts.conv_root, err_msg, sizeof(err_msg)) != 0) {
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
    config_free(&cfg);  /* app_init owns a separate copy. */

    bool running = true;
    bool needs_redraw = true;
    bool full_clear = true;
    time_t last_drawn_sec = 0;

    while (running) {
        bool widget_updated = app_tick(&app);
        if (widget_updated) {
            needs_redraw = true;
        }

        time_t now_sec = time(NULL);
        if (now_sec != last_drawn_sec || app_frame_due(&app)) {
            needs_redraw = true;
        }

        if (needs_redraw) {
            app_draw(&app, full_clear);
            last_drawn_sec = now_sec;
            needs_redraw = false;
            full_clear = false;
        }

        int key = terminal_poll_key(app_frame_wait(&app));
        if (key == ECLOCK_KEY_RESIZE) {
            needs_redraw = true;
            full_clear = true;
        } else if (key == ECLOCK_KEY_TIMEOUT || key == ECLOCK_KEY_IGNORE) {
            /* No key or ignored sequence (e.g. mouse scroll, unmapped escape) */
        } else if (app.prompt_active) {
            app_wake(&app, key);
            if (app_prompt_handle_key(&app, key)) {
                needs_redraw = true;
            }
        } else if (app_wake(&app, key)) {
            needs_redraw = true;
        } else {
            switch (key) {
                case 'q':
                case ECLOCK_KEY_ESC:
                    running = false;
                    break;
                case 'p':
                    app_prompt_start(&app);
                    needs_redraw = true;
                    break;
                case 'c':
                    app_prompt_start_conversation(&app);
                    needs_redraw = true;
                    break;
                case 'r':
                    app_refresh_widgets(&app, true);
                    needs_redraw = true;
                    break;
                case 't':
                    app_toggle_panels(&app);
                    needs_redraw = true;
                    break;
                case 'f':
                    app_rest(&app, !app.resting);
                    needs_redraw = true;
                    break;
                case 'v':
                    app_visit(&app);
                    needs_redraw = true;
                    break;
                case 's':
                    app_toggle_seconds(&app);
                    needs_redraw = true;
                    break;
                case 'd':
                    app_toggle_date(&app);
                    needs_redraw = true;
                    break;
                case '+':
                case '=':
                    app_grow(&app);
                    needs_redraw = true;
                    full_clear = true;
                    break;
                case '-':
                    app_shrink(&app);
                    needs_redraw = true;
                    full_clear = true;
                    break;
                default:
                    break;
            }
        }
    }

    app_free(&app);
    terminal_restore();
    return 0;
}
