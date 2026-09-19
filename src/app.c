#include "app.h"
#include "terminal.h"
#include "clock_digits.h"
#include "sanitize.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>

void app_init(App *app, const Config *cfg) {
    if (!app || !cfg) return;
    memset(app, 0, sizeof(*app));
    app->config = *cfg;
    for (int i = 0; i < cfg->widget_count; i++) {
        for (int k = 0; k < cfg->widgets[i].argc; k++) {
            app->config.widgets[i].argv[k] = cfg->widgets[i].argv[k] ? strdup(cfg->widgets[i].argv[k]) : NULL;
        }
        app->config.widgets[i].command = cfg->widgets[i].command ? strdup(cfg->widgets[i].command) : NULL;
    }
    app->theme = theme_named(cfg->clock.color);
    app->show_seconds = cfg->clock.show_seconds;
    app->show_date = cfg->clock.show_date;
    app->size = cfg->clock.size;
    if (app->size < 1) app->size = 1;
    if (app->size > 3) app->size = 3;
    snprintf(app->language, sizeof(app->language), "%s", cfg->clock.language);
    app->privacy_mode = cfg->security.privacy_mode;

    app->widget_count = cfg->widget_count;
    for (int i = 0; i < cfg->widget_count; i++) {
        widget_runtime_init(&app->widgets[i], &cfg->widgets[i]);
    }
    app_refresh_widgets(app, true);
}

void app_free(App *app) {
    if (!app) return;
    for (int i = 0; i < app->widget_count; i++) {
        widget_runtime_free(&app->widgets[i]);
    }
    config_free(&app->config);
}

void app_toggle_seconds(App *app) {
    if (app) app->show_seconds = !app->show_seconds;
}

void app_toggle_date(App *app) {
    if (app) app->show_date = !app->show_date;
}

void app_grow(App *app) {
    if (app && app->size < 3) app->size++;
}

void app_shrink(App *app) {
    if (app && app->size > 1) app->size--;
}

void app_refresh_widgets(App *app, bool force) {
    if (!app) return;
    for (int i = 0; i < app->widget_count; i++) {
        if (force || widget_runtime_needs_refresh(&app->widgets[i])) {
            widget_runtime_refresh(&app->widgets[i], &app->config.security);
        }
    }
}

bool app_tick(App *app) {
    if (!app) return false;
    bool updated = false;
    for (int i = 0; i < app->widget_count; i++) {
        if (widget_runtime_poll(&app->widgets[i])) {
            updated = true;
        }
    }
    app_refresh_widgets(app, false);
    return updated;
}

static bool is_esaa_widget(const char *title) {
    if (!title) return false;
    while (*title == ' ' || *title == '\t') title++;
    return strncasecmp(title, "ESAA", 4) == 0;
}

static bool is_calendar_widget(const char *title) {
    if (!title) return false;
    char lower[128];
    size_t len = strlen(title);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++) {
        lower[i] = (char)tolower((unsigned char)title[i]);
    }
    lower[len] = '\0';
    return (strstr(lower, "agenda") != NULL ||
            strstr(lower, "calendar") != NULL ||
            strstr(lower, "calendário") != NULL);
}

void app_calculate_widget_widths(int total_width, int widget_count,
                                 const WidgetRuntime *widgets, int *out_widths) {
    if (widget_count <= 0 || !out_widths) return;

    bool has_esaa = false;
    for (int i = 0; i < widget_count; i++) {
        if (is_esaa_widget(widgets[i].title)) {
            has_esaa = true;
            break;
        }
    }

    if (widget_count == 3 && has_esaa) {
        int allocated = 0;
        for (int i = 0; i < 3; i++) {
            if (is_esaa_widget(widgets[i].title)) {
                out_widths[i] = (total_width * 2) / 4;
            } else {
                out_widths[i] = total_width / 4;
            }
            allocated += out_widths[i];
        }
        out_widths[2] += (total_width - allocated);
    } else {
        int base = total_width / widget_count;
        int rem = total_width % widget_count;
        for (int i = 0; i < widget_count; i++) {
            out_widths[i] = base + (i == widget_count - 1 ? rem : 0);
        }
    }
}

static void format_app_date(char *out, size_t max_len, const struct tm *tm_now, const char *lang) {
    if (!out || max_len == 0 || !tm_now) return;

    if (lang && (strcasecmp(lang, "en") == 0 || strcasecmp(lang, "en-us") == 0 || strcasecmp(lang, "en-gb") == 0)) {
        strftime(out, max_len, "%A, %d %B %Y", tm_now);
    } else {
        const char *weekdays[7] = {
            "domingo", "segunda-feira", "terça-feira", "quarta-feira",
            "quinta-feira", "sexta-feira", "sábado"
        };
        const char *months[12] = {
            "janeiro", "fevereiro", "março", "abril", "maio", "junho",
            "julho", "agosto", "setembro", "outubro", "novembro", "dezembro"
        };
        int wday = tm_now->tm_wday % 7;
        int mon = tm_now->tm_mon % 12;
        snprintf(out, max_len, "%s, %02d de %s de %04d",
                 weekdays[wday], tm_now->tm_mday, months[mon], tm_now->tm_year + 1900);
    }
}

static bool is_today_line(const char *line, const struct tm *tm_now) {
    if (!line || !tm_now) return false;
    char eng[32];
    strftime(eng, sizeof(eng), "%a %b %d", tm_now);
    char iso[32];
    strftime(iso, sizeof(iso), "%Y-%m-%d", tm_now);

    while (*line == ' ' || *line == '\t') line++;
    return (strncasecmp(line, eng, strlen(eng)) == 0 ||
            strncasecmp(line, iso, strlen(iso)) == 0);
}

static void draw_header(const App *app, int cols) {
    const Theme *t = &app->theme;
    terminal_move_to(1, 1);

    terminal_set_fg(t->brand_fg);
    terminal_set_bg(t->brand_bg);
    terminal_set_bold(true);
    terminal_write(" elzo-clock ");
    terminal_reset_style();

    terminal_write("  ");
    terminal_set_fg(t->subtitle);
    terminal_set_italic(true);
    terminal_write("eclock");
    terminal_set_italic(false);

    terminal_set_fg(t->widget_body);
    terminal_write("  ·  ");

    terminal_set_fg(t->widget_title);
    char theme_buf[64];
    snprintf(theme_buf, sizeof(theme_buf), "tema %s", t->name);
    terminal_write(theme_buf);
    terminal_reset_style();

    terminal_move_to(2, 1);
    terminal_set_fg(t->header_border);
    for (int c = 0; c < cols; c++) {
        terminal_write("─");
    }
    terminal_reset_style();
}

static void draw_clock(const App *app, int start_row, int clock_h, int cols) {
    const Theme *t = &app->theme;

    /* Box border */
    for (int r = 0; r < clock_h; r++) {
        terminal_move_to(start_row + r, 1);
        terminal_set_fg(t->clock_border);
        if (r == 0) {
            terminal_write("┌");
            int title_len = 9;
            terminal_write("─");
            terminal_set_fg(t->clock);
            terminal_write(" relógio ");
            terminal_set_fg(t->clock_border);
            for (int c = 0; c < cols - 2 - title_len - 1; c++) terminal_write("─");
            terminal_write("┐");
        } else if (r == clock_h - 1) {
            terminal_write("└");
            for (int c = 0; c < cols - 2; c++) terminal_write("─");
            terminal_write("┘");
        } else {
            terminal_write("│");
            terminal_move_to(start_row + r, cols);
            terminal_write("│");
        }
    }
    terminal_reset_style();

    /* Render clock digits */
    time_t now_sec = time(NULL);
    struct tm tm_now;
    localtime_r(&now_sec, &tm_now);

    char time_str[32];
    if (app->show_seconds) {
        strftime(time_str, sizeof(time_str), "%H:%M:%S", &tm_now);
    } else {
        strftime(time_str, sizeof(time_str), "%H:%M", &tm_now);
    }

    char **digit_lines = NULL;
    int digit_count = 0;
    clock_digits_render_time(time_str, app->size, &digit_lines, &digit_count);

    if (digit_lines && digit_count > 0) {
        int d_len = (int)strlen(digit_lines[0]);
        int glyph_cols = (app->show_seconds ? 8 : 5) * (ECLOCK_GLYPH_COLS * app->size) +
                         (app->show_seconds ? 7 : 4) * (ECLOCK_CHAR_SPACING * app->size);
        (void)d_len;
        int left = (cols - glyph_cols) / 2;
        if (left < 2) left = 2;

        terminal_set_fg(t->clock);
        terminal_set_bold(true);
        for (int r = 0; r < digit_count && r < clock_h - 2; r++) {
            terminal_move_to(start_row + 1 + r, 2);
            for (int sp = 2; sp < left; sp++) terminal_write(" ");
            terminal_write(digit_lines[r]);
            int used_end = left + (int)strlen(digit_lines[r]);
            for (int sp = used_end; sp < cols; sp++) terminal_write(" ");
        }
        terminal_reset_style();
        clock_digits_free_lines(digit_lines, digit_count);
    }

    if (app->show_date) {
        char date_buf[128];
        format_app_date(date_buf, sizeof(date_buf), &tm_now, app->language);
        int dlen = (int)strlen(date_buf);
        int dleft = (cols - dlen) / 2;
        if (dleft < 2) dleft = 2;

        int date_row = start_row + 1 + digit_count + 1;
        if (date_row < start_row + clock_h - 1) {
            terminal_move_to(date_row, 2);
            for (int sp = 2; sp < dleft; sp++) terminal_write(" ");
            terminal_set_fg(t->date);
            terminal_write(date_buf);
            terminal_reset_style();
            for (int sp = dleft + dlen; sp < cols; sp++) terminal_write(" ");
        }
    }
}

static void draw_single_widget(const App *app, const WidgetRuntime *w,
                               int start_row, int height, int start_col, int width,
                               const struct tm *tm_now) {
    const Theme *t = &app->theme;
    bool is_cal = is_calendar_widget(w->title);

    /* Draw border and title */
    for (int r = 0; r < height; r++) {
        terminal_move_to(start_row + r, start_col);
        terminal_set_fg(t->widget_border);
        if (r == 0) {
            terminal_write("┌");
            char title_full[128];
            snprintf(title_full, sizeof(title_full), " ● %s · %s ", w->title, w->running_hint);
            terminal_set_fg(t->widget_title);
            terminal_set_bold(true);
            terminal_write(title_full);
            terminal_reset_style();

            terminal_set_fg(t->widget_border);
            int used = 1 + (int)strlen(title_full);
            for (int c = 0; c < width - used - 1; c++) terminal_write("─");
            terminal_write("┐");
        } else if (r == height - 1) {
            terminal_write("└");
            for (int c = 0; c < width - 2; c++) terminal_write("─");
            terminal_write("┘");
        } else {
            terminal_write("│");
            terminal_move_to(start_row + r, start_col + width - 1);
            terminal_write("│");
        }
    }
    terminal_reset_style();

    /* Render lines in body */
    int max_body_lines = height - 2;
    int line_idx = 0;

    if (w->output) {
        char *copy = strdup(w->output);
        if (copy) {
            char *saveptr = NULL;
            char *raw_line = strtok_r(copy, "\n", &saveptr);

            while (raw_line && line_idx < max_body_lines) {
                char *line_to_print = NULL;
                if (app->privacy_mode && is_cal) {
                    line_to_print = sanitize_mask_agenda_line(raw_line);
                } else {
                    line_to_print = strdup(raw_line);
                }

                /* Decide style */
                ColorRgb fg_color = t->widget_body;
                bool bold = false;

                char lower[256];
                size_t len = strlen(line_to_print);
                if (len >= sizeof(lower)) len = sizeof(lower) - 1;
                for (size_t i = 0; i < len; i++) {
                    lower[i] = (char)tolower((unsigned char)line_to_print[i]);
                }
                lower[len] = '\0';

                if (is_cal && is_today_line(line_to_print, tm_now)) {
                    fg_color = t->accent_today;
                    bold = true;
                } else if (strstr(lower, "verify: ok") || strstr(lower, "ready")) {
                    fg_color = t->accent_ok;
                } else if ((strstr(lower, "verify:") && !strstr(lower, "ok")) ||
                           strstr(lower, "warn") || strstr(lower, "fail") || strstr(lower, "mismatch")) {
                    fg_color = t->widget_title;
                } else if (strstr(lower, "pr ") || strstr(lower, " pr #") ||
                           strstr(lower, "iss ") || strstr(lower, "issue")) {
                    fg_color = t->accent_b;
                } else if (strncasecmp(lower, "root:", 5) == 0 ||
                           strncasecmp(lower, "cli:", 4) == 0 ||
                           strncasecmp(lower, "seq:", 4) == 0 ||
                           strncasecmp(lower, "eligible:", 9) == 0 ||
                           strncasecmp(lower, "profile:", 8) == 0 ||
                           strncasecmp(lower, "próximas:", 9) == 0 ||
                           strncasecmp(lower, "proximas:", 9) == 0 ||
                           strncasecmp(lower, "suprimidas:", 11) == 0) {
                    fg_color = t->widget_title;
                    bold = true;
                } else if (line_to_print[0] == '-' || (unsigned char)line_to_print[0] == 0xC2) {
                    fg_color = t->accent_a;
                }

                terminal_move_to(start_row + 1 + line_idx, start_col + 1);
                terminal_set_fg(fg_color);
                if (bold) terminal_set_bold(true);

                int avail = width - 2;
                if (avail > 0) {
                    size_t p_len = strlen(line_to_print);
                    if ((int)p_len > avail) {
                        terminal_write_n(line_to_print, avail);
                    } else {
                        terminal_write(line_to_print);
                        for (int sp = (int)p_len; sp < avail; sp++) {
                            terminal_write(" ");
                        }
                    }
                }

                terminal_reset_style();
                free(line_to_print);
                raw_line = strtok_r(NULL, "\n", &saveptr);
                line_idx++;
            }
            free(copy);
        }
    }

    /* Fill remaining body lines with spaces */
    while (line_idx < max_body_lines) {
        terminal_move_to(start_row + 1 + line_idx, start_col + 1);
        int avail = width - 2;
        for (int sp = 0; sp < avail; sp++) {
            terminal_write(" ");
        }
        line_idx++;
    }
}

static void draw_footer(const App *app, int row, int cols) {
    (void)cols;
    const Theme *t = &app->theme;
    terminal_move_to(row, 1);

    if (app->prompt_active) {
        terminal_set_fg(t->accent_b);
        terminal_set_bold(true);
        if (strcmp(app->prompt_target, "conversation") == 0) {
            terminal_write(" Caminho Conversas: ");
        } else {
            terminal_write(" Caminho ESAA: ");
        }
        terminal_reset_style();

        terminal_set_fg(t->clock);
        terminal_set_bold(true);
        terminal_write(app->prompt_input);
        terminal_write("█");
        terminal_reset_style();

        terminal_set_fg(t->footer);
        terminal_write("  [");
        terminal_set_fg(t->footer_key);
        terminal_write("Enter");
        terminal_set_fg(t->footer);
        terminal_write(": salvar | ");
        terminal_set_fg(t->footer_key);
        terminal_write("Esc");
        terminal_set_fg(t->footer);
        terminal_write(": cancelar]");

        if (app->prompt_status[0] != '\0') {
            terminal_write("  ");
            terminal_set_fg(app->prompt_status_is_error ? t->widget_title : t->accent_ok);
            terminal_set_bold(true);
            terminal_write(app->prompt_status);
            terminal_reset_style();
        }
        terminal_clear_to_eol();
        return;
    }

    terminal_set_fg(t->footer_key);
    terminal_write("q");
    terminal_set_fg(t->footer);
    terminal_write(" sair  ");

    terminal_set_fg(t->footer_key);
    terminal_write("r");
    terminal_set_fg(t->footer);
    terminal_write(" refresh  ");

    terminal_set_fg(t->footer_key);
    terminal_write("s");
    terminal_set_fg(t->footer);
    terminal_write(" seg  ");

    terminal_set_fg(t->footer_key);
    terminal_write("d");
    terminal_set_fg(t->footer);
    terminal_write(" data  ");

    terminal_set_fg(t->footer_key);
    terminal_write("p");
    terminal_set_fg(t->footer);
    terminal_write(" esaa  ");

    terminal_set_fg(t->footer_key);
    terminal_write("c");
    terminal_set_fg(t->footer);
    terminal_write(" conv  ");

    terminal_set_fg(t->footer_key);
    terminal_write("+/-");
    terminal_set_fg(t->footer);
    terminal_write(" tam  ");

    if (app->prompt_status[0] != '\0' && (time(NULL) - app->prompt_status_time < 5)) {
        terminal_set_fg(app->prompt_status_is_error ? t->widget_title : t->accent_ok);
        terminal_set_bold(true);
        terminal_write(app->prompt_status);
        terminal_reset_style();
    } else {
        terminal_set_fg(t->subtitle);
        char cfg_buf[600];
        snprintf(cfg_buf, sizeof(cfg_buf), "config: %s", app->config.config_path);
        terminal_write(cfg_buf);
        terminal_reset_style();
    }
    terminal_clear_to_eol();
}

void app_prompt_start(App *app) {
    if (!app) return;
    app->prompt_active = true;
    snprintf(app->prompt_target, sizeof(app->prompt_target), "esaa");
    app->prompt_input[0] = '\0';
    app->prompt_cursor = 0;
    app->prompt_status[0] = '\0';
    app->prompt_status_is_error = false;
    app->prompt_status_time = 0;

    for (int i = 0; i < app->widget_count; i++) {
        WidgetRuntime *w = &app->widgets[i];
        if (w->argc > 1 && w->argv[0]) {
            const char *base = strrchr(w->argv[0], '/');
            base = base ? base + 1 : w->argv[0];
            if (strcmp(base, "eclock-esaa") == 0 && w->argv[1]) {
                snprintf(app->prompt_input, sizeof(app->prompt_input), "%s", w->argv[1]);
                app->prompt_cursor = (int)strlen(app->prompt_input);
                break;
            }
        }
    }
}

void app_prompt_start_conversation(App *app) {
    if (!app) return;
    app->prompt_active = true;
    snprintf(app->prompt_target, sizeof(app->prompt_target), "conversation");
    app->prompt_input[0] = '\0';
    app->prompt_cursor = 0;
    app->prompt_status[0] = '\0';
    app->prompt_status_is_error = false;
    app->prompt_status_time = 0;

    for (int i = 0; i < app->widget_count; i++) {
        WidgetRuntime *w = &app->widgets[i];
        if (w->argc > 1 && w->argv[0]) {
            const char *base = strrchr(w->argv[0], '/');
            base = base ? base + 1 : w->argv[0];
            if (strcmp(base, "eclock-topics") == 0 && w->argv[1]) {
                snprintf(app->prompt_input, sizeof(app->prompt_input), "%s", w->argv[1]);
                app->prompt_cursor = (int)strlen(app->prompt_input);
                break;
            }
        }
    }
}

bool app_prompt_handle_key(App *app, int key) {
    if (!app || !app->prompt_active) return false;

    if (key == ECLOCK_KEY_ESC) {
        app->prompt_active = false;
        app->prompt_status[0] = '\0';
        return true;
    }

    if (key == '\n' || key == '\r') {
        char canonical[1024];
        char err[256];
        bool is_conv = (strcmp(app->prompt_target, "conversation") == 0);

        if (is_conv) {
            if (resolve_conversation_path(app->prompt_input, canonical, sizeof(canonical), err, sizeof(err)) != 0) {
                snprintf(app->prompt_status, sizeof(app->prompt_status), "Erro: %.240s", err);
                app->prompt_status_is_error = true;
                app->prompt_status_time = time(NULL);
                return true;
            }

            bool found = false;
            for (int i = 0; i < app->widget_count; i++) {
                WidgetRuntime *w = &app->widgets[i];
                if (w->argc > 0 && w->argv[0]) {
                    const char *base = strrchr(w->argv[0], '/');
                    base = base ? base + 1 : w->argv[0];
                    if (strcmp(base, "eclock-topics") == 0) {
                        for (int k = 1; k < w->argc; k++) {
                            free(w->argv[k]);
                            w->argv[k] = NULL;
                        }
                        if (canonical[0] != '\0') {
                            w->argv[1] = strdup(canonical);
                            w->argc = 2;
                        } else {
                            w->argc = 1;
                        }
                        free(w->command);
                        w->command = NULL;
                        found = true;
                        break;
                    }
                }
            }

            for (int i = 0; i < app->config.widget_count; i++) {
                WidgetConfig *wc = &app->config.widgets[i];
                if (wc->argc > 0 && wc->argv[0]) {
                    const char *base = strrchr(wc->argv[0], '/');
                    base = base ? base + 1 : wc->argv[0];
                    if (strcmp(base, "eclock-topics") == 0) {
                        for (int k = 1; k < wc->argc; k++) {
                            free(wc->argv[k]);
                            wc->argv[k] = NULL;
                        }
                        if (canonical[0] != '\0') {
                            wc->argv[1] = strdup(canonical);
                            wc->argc = 2;
                        } else {
                            wc->argc = 1;
                        }
                        free(wc->command);
                        wc->command = NULL;
                        break;
                    }
                }
            }

            if (found) {
                app_refresh_widgets(app, true);
            }

            if (config_save_conversation_path(app->config.config_path, canonical[0] != '\0' ? canonical : NULL) != 0) {
                snprintf(app->prompt_status, sizeof(app->prompt_status), "Salvo em memória; falha ao salvar config");
                app->prompt_status_is_error = true;
            } else {
                if (canonical[0] != '\0') {
                    snprintf(app->prompt_status, sizeof(app->prompt_status), "Conversas salvas: %.950s", canonical);
                } else {
                    snprintf(app->prompt_status, sizeof(app->prompt_status), "Conversas: resetado para padrão (~/.conversation-esaa)");
                }
                app->prompt_status_is_error = false;
            }
            app->prompt_status_time = time(NULL);
            app->prompt_active = false;
            return true;
        }

        if (resolve_esaa_path(app->prompt_input, canonical, sizeof(canonical), err, sizeof(err)) != 0) {
            snprintf(app->prompt_status, sizeof(app->prompt_status), "Erro: %.240s", err);
            app->prompt_status_is_error = true;
            app->prompt_status_time = time(NULL);
            return true;
        }

        bool found = false;
        for (int i = 0; i < app->widget_count; i++) {
            WidgetRuntime *w = &app->widgets[i];
            if (w->argc > 0 && w->argv[0]) {
                const char *base = strrchr(w->argv[0], '/');
                base = base ? base + 1 : w->argv[0];
                if (strcmp(base, "eclock-esaa") == 0) {
                    for (int k = 1; k < w->argc; k++) {
                        free(w->argv[k]);
                        w->argv[k] = NULL;
                    }
                    w->argv[1] = strdup(canonical);
                    w->argc = 2;
                    free(w->command);
                    w->command = NULL;
                    found = true;
                    break;
                }
            }
        }

        for (int i = 0; i < app->config.widget_count; i++) {
            WidgetConfig *wc = &app->config.widgets[i];
            if (wc->argc > 0 && wc->argv[0]) {
                const char *base = strrchr(wc->argv[0], '/');
                base = base ? base + 1 : wc->argv[0];
                if (strcmp(base, "eclock-esaa") == 0) {
                    for (int k = 1; k < wc->argc; k++) {
                        free(wc->argv[k]);
                        wc->argv[k] = NULL;
                    }
                    wc->argv[1] = strdup(canonical);
                    wc->argc = 2;
                    free(wc->command);
                    wc->command = NULL;
                    break;
                }
            }
        }

        if (found) {
            app_refresh_widgets(app, true);
        }

        if (config_save_esaa_path(app->config.config_path, canonical) != 0) {
            snprintf(app->prompt_status, sizeof(app->prompt_status), "Salvo em memória; falha ao salvar config");
            app->prompt_status_is_error = true;
        } else {
            snprintf(app->prompt_status, sizeof(app->prompt_status), "Workspace salvo: %.950s", canonical);
            app->prompt_status_is_error = false;
        }
        app->prompt_status_time = time(NULL);
        app->prompt_active = false;
        return true;
    }

    if (key == 127 || key == '\b') {
        if (app->prompt_cursor > 0) {
            app->prompt_cursor--;
            app->prompt_input[app->prompt_cursor] = '\0';
            return true;
        }
        return false;
    }

    if ((key >= 32 && key <= 126) || (key >= 128 && key <= 255)) {
        if (app->prompt_cursor < (int)sizeof(app->prompt_input) - 1) {
            app->prompt_input[app->prompt_cursor++] = (char)key;
            app->prompt_input[app->prompt_cursor] = '\0';
            return true;
        }
    }

    return false;
}

void app_draw(App *app, bool full_clear) {
    if (!app) return;
    int rows = 24, cols = 80;
    terminal_get_size(&rows, &cols);

    if (full_clear) {
        terminal_clear();
    }

    terminal_begin_frame();

    /* Header */
    draw_header(app, cols);

    /* Clock block height */
    int digit_h = clock_digits_height(app->size);
    int date_h = app->show_date ? 2 : 0;
    int clock_h = digit_h + date_h + 3;

    draw_clock(app, 3, clock_h, cols);

    /* Widgets area */
    int widgets_start_row = 3 + clock_h + 1;
    int widgets_height = rows - widgets_start_row - 1;
    if (widgets_height < 4) widgets_height = 4;

    int n = app->widget_count < 3 ? app->widget_count : 3;
    if (n > 0) {
        int widths[3];
        app_calculate_widget_widths(cols, n, app->widgets, widths);

        time_t now_sec = time(NULL);
        struct tm tm_now;
        localtime_r(&now_sec, &tm_now);

        int cur_col = 1;
        for (int i = 0; i < n; i++) {
            draw_single_widget(app, &app->widgets[i], widgets_start_row,
                               widgets_height, cur_col, widths[i], &tm_now);
            cur_col += widths[i];
        }
    }

    /* Footer */
    draw_footer(app, rows, cols);
    terminal_end_frame();
}
