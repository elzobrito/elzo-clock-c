#include "app.h"
#include "display.h"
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

    int esaa_count = 0;
    for (int i = 0; i < widget_count; i++) {
        if (is_esaa_widget(widgets[i].title)) {
            esaa_count++;
        }
    }

    if (widget_count == 3 && esaa_count == 1) {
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

    const char *days[] = {"dom", "seg", "ter", "qua", "qui", "sex", "sáb"};
    const char *months[] = {"jan", "fev", "mar", "abr", "mai", "jun",
                            "jul", "ago", "set", "out", "nov", "dez"};
    char pt[32];
    snprintf(pt, sizeof(pt), "%s %s %02d", days[tm_now->tm_wday],
             months[tm_now->tm_mon], tm_now->tm_mday);
    while (*line == ' ' || *line == '\t') line++;
    return (strncasecmp(line, pt, strlen(pt)) == 0 ||
            strncasecmp(line, eng, strlen(eng)) == 0 ||
            strncasecmp(line, iso, strlen(iso)) == 0);
}

static int smaller(int a, int b) { return a < b ? a : b; }

static void repeat(const char *s, int n) {
    for (int i = 0; i < n; i++) terminal_write(s);
}

static void paint(int row, int col, int width, ColorRgb bg) {
    if (width <= 0) return;
    terminal_move_to(row, col);
    terminal_set_bg(bg);
    repeat(" ", width);
}

/* Draw onto the current background. CUP coordinates are one-based. */
static void label(int row, int col, int width, ColorRgb color, bool bold, const char *s) {
    if (width <= 0 || !*s) return;
    int used;
    const char *end = fit_cells(s, width, &used);
    bool clipped = *end != 0;
    if (clipped) end = fit_cells(s, width - 1, &used);

    terminal_move_to(row, col);
    terminal_set_fg(color);
    if (bold) terminal_set_bold(true);
    const char *run = s;
    while (s < end) {
        bool valid;
        const char *prev = s;
        next_cell(&s, &valid);
        if (!valid) {
            terminal_write_n(run, (int)(prev - run));
            terminal_write(" ");
            run = s;
        }
    }
    terminal_write_n(run, (int)(end - run));
    if (clipped) terminal_write("…");
    if (bold) terminal_set_bold(false);
}

static void centered(int row, int cols, ColorRgb color, const char *s) {
    int width = smaller(cols, cells(s));
    label(row, (cols - width) / 2 + 1, width, color, true, s);
}

static ColorRgb sky_color(SkyPhase phase, int row, int height) {
    int level = 100 * row / height;
    int glow = level * level / 100;
    switch (phase) {
        case DAWN: return (ColorRgb){187 + level * 2 / 3, 163 + glow / 2, 206 - level / 2};
        case DAY:  return (ColorRgb){112 + level, 191 + level / 2, 238 + level / 10};
        case DUSK: return (ColorRgb){67 + glow * 17 / 10, 28 + glow, 77 + glow / 4};
        case NIGHT: break;
    }
    return (ColorRgb){16 + glow, 20 + glow / 2, 39 + glow};
}

/* Heights in half cells. Each ridge descends into a central valley,
 * leaving an uninterrupted background behind the clock. */
static int ridge(int x, int span, const int *peaks, int height) {
    int pos = x * 1000 / span;
    int i = pos / 100, f = pos % 100;
    int h = peaks[i] * (100 - f) + peaks[i + 1] * f;
    return h * height / 10000;
}

static int terrain(int x, int cols, int height, int y, int side) {
    static const int back[]  = {65, 78, 55, 86, 58, 39, 54, 36, 45, 18, 0};
    static const int front[] = {56, 39, 53, 35, 25, 36, 26, 13, 17, 10, 0};
    static const int near[]  = {30, 25, 18, 21, 14, 9, 12, 7, 3, 2, 0};
    int span = smaller(cols * 43 / 100, side + cols / 6);
    bool right = x >= cols / 2;
    if (right) x = cols - 1 - x;
    if (x >= span) return 0;

    int depth = smaller(height, 26);
    if (x >= side - 5) {
        /* Taper the mountains well before the outer digits. */
        int limit = (span - x) * depth / (span - side + 6);
        depth = smaller(depth, limit);
    }
    int base = ridge(x, span, near, depth);
    if (y < base) return 3;
    /* Small clusters of firs on the closest ridge. */
    if (height >= 14 && span >= 35 && x < smaller(span / 2, side - 5)) {
        int center = (x / 7) * 7 + 3;
        static const int fir[] = {0, 0, 1, 0, 1, 2, 1, 2, 3, 1, 2, 3, 0, 0};
        int h = 7 + ((center / 7) * 3 + (right ? 5 : 0)) % 7;
        int dy = ridge(center, span, near, depth) + h - y;
        if (dy >= 0 && dy <= h && abs(center - x) <= fir[dy]) return 3;
    }
    if (y < ridge(x, span, front, depth)) return 2;
    if (right) x = (x + x * x / span) / 2;
    return y < ridge(x, span, back, depth) ? 1 : 0;
}

static void draw_sky(SkyPhase phase, int cols, int height, int clock_width, const Theme *t) {
    ColorRgb colors[] = {{0}, {87, 84, 149}, {47, 53, 98}, t->brand_fg};
    bool sun = phase != NIGHT;
    if (phase == DAWN) {
        colors[1] = (ColorRgb){174, 116, 132};
        colors[2] = (ColorRgb){119, 81, 113};
        colors[3] = (ColorRgb){72, 53, 83};
    } else if (phase == DAY) {
        colors[3] = (ColorRgb){16, 62, 72};
        colors[1] = (ColorRgb){94, 155, 178};
        colors[2] = (ColorRgb){42, 110, 130};
    } else if (sun) {
        colors[1] = (ColorRgb){131, 83, 121};
        colors[2] = (ColorRgb){72, 54, 96};
    }
    int side = (cols - clock_width) / 2 - 2;
    for (int r = 1; r <= height; r++) {
        colors[0] = sky_color(phase, r, height);
        terminal_move_to(r, 1);
        terminal_set_bg(colors[0]);
        int bg = 0;
        for (int x = 0; x < cols; x++) {
            int y = 2 * (height - r);
            int top = 0, bottom = 0;
            if (height >= 8 && side >= 8 && y < 26) {
                top = terrain(x, cols, height, y + 1, side);
                bottom = terrain(x, cols, height, y, side);
            }
            if (top != bg) {
                bg = top;
                terminal_set_bg(colors[bg]);
            }
            unsigned hash = (unsigned)x * 2654435761u ^ (unsigned)r * 2246822519u;
            if (bottom != top) {
                terminal_set_fg(colors[bottom]);
                terminal_write("▄");
            } else if (!sun && !top && r > 2 && (x < side || x >= cols - side) && hash % 39 == 0) {
                terminal_set_fg(hash % 5 ? t->clock_border : t->date);
                terminal_write(hash % 5 ? "·" : "✦");
            } else {
                terminal_write(" ");
            }
        }
    }
    /* Keep the disk below the header and above the ridges. Use a
     * smaller symbol in the margins of compact layouts. */
    if (side < 7 || height < 8) return;
    int cx = cols - side / 2;
    int cy = height / 3 + 1;
    ColorRgb light = sun ? (ColorRgb){255, 222, 104} : t->widget_title;
    terminal_set_fg(light);
    if (side < 23 || height < 17) {
        terminal_set_bg(sky_color(phase, cy, height));
        terminal_move_to(cy, cx);
        terminal_write(sun ? "☀" : "☾");
        return;
    }

    /* Each terminal row holds two vertical pixels. */
    int radius = sun ? 6 : 4;
    for (int y = -radius; y <= radius; y += 2) {
        int row = cy + y / 2;
        terminal_set_bg(sky_color(phase, row, height));
        for (int x = -radius; x <= radius; x++) {
            int bits = 0;
            for (int j = y; j <= y + 1; j++) {
                int d = x*x + j*j;
                bool ray = d >= 32 && d <= 38 && (!x || !j || abs(x) == abs(j));
                bool lit = sun ? (d <= 19 || ray) :
                           (d <= 19 && (x-2)*(x-2) + (j+2)*(j+2) > 15);
                bits = 2 * bits + lit;
            }
            if (bits) {
                terminal_move_to(row, cx + x);
                terminal_write(bits == 3 ? "█" : bits == 2 ? "▀" : "▄");
            }
        }
    }
}

static void draw_clock(const App *app, Layout l, int cols, const struct tm *now) {
    const Theme *t = &app->theme;
    int h = l.scale ? clock_digits_height(l.scale) : 1;
    int spare = l.sky - h - l.date;
    int gap = l.date && spare >= 2;
    int start = 1 + (spare - gap + 1) / 2;
    SkyPhase phase = !strcmp(t->name, "Serra Lunar") ? sky_phase(now->tm_hour) : NIGHT;
    draw_sky(phase, cols, l.sky, l.clock_width, t);

    if (start >= 3 && cols >= 40) {
        int row = start >= 4 ? 2 : 1;
        terminal_set_bg(sky_color(phase, row, l.sky));
        label(row, 3, 16, t->brand_bg, true, "▂▅█  elzo-clock");
        char zone[16] = {0};
        strftime(zone, sizeof(zone), "%z", now);
        char info[128];
        snprintf(info, sizeof(info), "%s  /  UTC%.3s:%.2s", t->name, zone, zone + 3);
        int width = smaller(cells(info), cols - 22);
        label(row, cols - width - 1, width, phase == DAY ? t->date : t->footer, false, info);
    }

    char time_str[16];
    strftime(time_str, sizeof(time_str), app->show_seconds ? "%H:%M:%S" : "%H:%M", now);
    if (l.scale) {
        int x = (cols - l.clock_width) / 2 + 1;
        for (int i = 0; time_str[i]; i++) {
            char **lines = NULL;
            int count = 0;
            if (clock_digits_render_char(time_str[i], l.scale, &lines, &count) < 0) return;
            terminal_set_fg(time_str[i] == ':' ? t->clock_border :
                            i >= 6 ? t->widget_title : t->clock);
            for (int r = 0; r < count; r++) {
                terminal_set_bg(sky_color(phase, start + r, l.sky));
                terminal_move_to(start + r, x);
                terminal_write(lines[r]);
            }
            x += clock_digits_char_width(l.scale) + l.scale * ECLOCK_CHAR_SPACING;
            clock_digits_free_lines(lines, count);
        }
    } else {
        terminal_set_bg(sky_color(phase, start, l.sky));
        centered(start, cols, t->clock, time_str);
    }

    if (l.date) {
        char date[128];
        format_app_date(date, sizeof(date), now, app->language);
        if (cells(date) > cols - 2) strftime(date, sizeof(date), "%Y-%m-%d", now);
        if (date[0] >= 'a' && date[0] <= 'z') date[0] = (char)toupper(date[0]);
        int row = start + h + gap;
        terminal_set_bg(sky_color(phase, row, l.sky));
        centered(row, cols, t->date, date);
    }
}

static const char *skip_spaces(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    return s;
}

/* Map the ESAA helper's field names only. Preserve free-form diagnostics. */
static bool esaa_field(const Theme *t, int row, int col, int width, const char *s) {
    static const struct { const char *key, *name; } fields[] = {
        {"status ", "Tarefas"}, {"I:", "Em curso"}, {"R:", "Revisão"},
        {"root:", "Workspace"}, {"cli:", "CLI"}, {"verify:", "Verificação"},
        {"seq:", "Sequência"}, {"profile:", "Perfil"}, {"eligible:", "Elegíveis"},
        {"parallel:", "Paralelas"}, {"suppressed:", "Suprimidas"}
    };
    for (size_t i = 0; i < sizeof(fields)/sizeof(fields[0]); i++) {
        size_t len = strlen(fields[i].key);
        if (strncmp(s, fields[i].key, len)) continue;
        const char *v = skip_spaces(s + len);
        int pad = width >= 44 ? 14 : 12;
        ColorRgb fg = t->widget_body;
        if (strncmp(s, "verify:", 7) == 0)
            fg = !strcmp(v, "ok") ? t->accent_ok : t->accent_today;
        if (!strncmp(s, "status ", 7)) fg = t->accent_a;
        label(row, col, width, t->subtitle, false, fields[i].name);
        label(row, col + pad, width - pad, fg, !strncmp(s, "verify:", 7) || *s == 'I', v);
        return true;
    }
    return false;
}

/* The helper also emits error messages. Only the exact counter format
 * gets a summary strip, leaving any other text available for diagnosis. */
static bool draw_counts(const Theme *t, int row, int col, int width, const char *s) {
    const char *names[] = {"A fazer", "Em curso", "Revisão", "Concluídas", "Bloqueadas"};
    ColorRgb colors[] = {t->widget_body, t->accent_a, t->accent_b, t->accent_ok, t->widget_title};
    char n[5][11], tail;
    if (sscanf(s, "status T:%10[0-9] I:%10[0-9] R:%10[0-9] D:%10[0-9] B:%10[0-9]%c",
               n[0], n[1], n[2], n[3], n[4], &tail) != 5) return false;
    for (int i = 0; i < 5; i++) {
        int x = col + i * width / 5;
        label(row, x, width / 5, t->subtitle, false, names[i]);
        label(row + 1, x, width / 5, colors[i], true, n[i]);
    }
    terminal_move_to(row + 2, col);
    terminal_set_fg(t->widget_border);
    repeat("─", width);
    return true;
}

static void widget_body(const App *app, const WidgetRuntime *w, int row, int col,
                        int width, int height, const struct tm *now) {
    const Theme *t = &app->theme;
    bool cal = is_calendar_widget(w->title);
    bool esaa = !cal && is_esaa_widget(w->title);
    char *copy = strdup(w->output ? w->output : "");
    if (!copy) return;
    int count = 0;
    for (char *p = copy; *p; p++)
        if (*p != '\n' && (p == copy || p[-1] == '\n')) count++;
    int extra = height - count;
    /* Reserve one description line per event before spending rows on gaps. */
    bool split_events = cal && extra >= count - 1;
    int gaps = cal ? extra - (count - 1) : extra;
    int end = row + height;
    char *state = NULL;
    for (char *raw = strtok_r(copy, "\n", &state); raw && row < end;
         raw = strtok_r(NULL, "\n", &state)) {
        char *masked = cal && app->privacy_mode ? private_agenda_text(raw) : NULL;
        const char *s = cal && app->privacy_mode ? (masked ? masked : "•••") : raw;
        bool topic = !strncmp(s, "TOP-", 4);
        bool metadata = !strncmp(s, "via:", 4) || !strncmp(s, "upd:", 4);
        bool separate = cal ? !metadata && gaps >= count - 1 :
                        topic || !strncmp(s, "root:", 5) || !strncmp(s, "eligible:", 9) || *s == '(';
        if (extra > 0 && separate && raw != copy) {
            row++;
            extra--;
        }
        if (esaa && width >= 60 && extra >= 3 && draw_counts(t, row, col, width, s)) {
            row += 4;
            extra -= 3;
            continue;
        }
        if (esaa && width >= 31 && esaa_field(t, row, col, width, s)) {
            row++;
            continue;
        }

        ColorRgb fg = t->widget_body;
        bool bold = false;
        if (cal && is_today_line(s, now)) {
            fg = t->accent_today;
            bold = true;
        } else if (topic) {
            fg = strstr(s, "· act") ? t->accent_ok : t->accent_b;
            bold = true;
        } else if (metadata || *s == '(' || !strncmp(s, "…", 3)) {
            fg = t->subtitle;
        } else if (strcasestr(s, "verify: ok") || strcasestr(s, "ready")) {
            fg = t->accent_ok;
        } else if (strcasestr(s, "verify:") || strcasestr(s, "warn") ||
                   strcasestr(s, "fail") || strcasestr(s, "mismatch") ||
                   strcasestr(s, "erro:") || strcasestr(s, "falha")) {
            fg = t->accent_today;
        } else if (*s == '-' || !strncmp(skip_spaces(s), "·", 2) || !strncmp(s, "n:", 2)) {
            fg = t->accent_a;
        }

        /* Split a gcalcli date from its description when there is space. */
        const char *event = cal ? strstr(skip_spaces(s), "  ") : NULL;
        if (event && event - skip_spaces(s) <= 24 && *skip_spaces(event)) {
            const char *description = skip_spaces(event);
            char date[32];
            snprintf(date, sizeof(date), "%.*s", (int)(event - skip_spaces(s)), skip_spaces(s));
            int span = cells(date) + 2;
            bool split = split_events && extra > 0;
            label(row, col, width, bold ? fg : t->widget_title, true, date);
            if (!split) {
                label(row++, col + span, width - span, fg, false, description);
                free(masked);
                continue;
            }
            row++;
            extra--;
            s = description;
            fg = t->widget_body;
            bold = false;
            if (width >= 12 && extra > 0 && gaps > 0 && cells(s) > width) {
                int used;
                const char *cut = fit_cells(s, width, &used);
                while (cut > s && *cut != ' ') cut--;
                if (cut > s) {
                    char *first = strndup(s, (size_t)(cut - s));
                    if (first) {
                        label(row++, col, width, fg, false, first);
                        free(first);
                        s = skip_spaces(cut);
                        extra--;
                        gaps--;
                    }
                }
            }
        }
        label(row++, col, width, fg, bold, s);
        free(masked);
    }
    free(copy);
}

static void draw_widget(const App *app, const WidgetRuntime *w, int row, int col,
                        int width, int height, const struct tm *now) {
    if (height < 1 || width < 1) return;
    const Theme *t = &app->theme;
    ColorRgb accent = is_esaa_widget(w->title) ? t->accent_ok :
                      is_calendar_widget(w->title) ? t->widget_title : t->accent_b;
    int pad = width > 48 ? 3 : width > 30 ? 2 : width > 10 ? 1 : 0;
    for (int i = 0; i < height; i++) paint(row + i, col, width, t->header_border);
    col += pad;
    width -= 2 * pad;
    int top = height >= 16;
    int line = row + top;
    int hint = cells(w->running_hint);
    int marker = width >= 12 ? 3 : 0;
    if (hint + cells(w->title) + marker + 2 > width) hint = 0;
    if (marker) label(line, col, 2, accent, true, "▐");
    label(line, col + marker, width - marker - !!hint - hint, accent, true, w->title);
    if (hint) label(line, col + width - hint, hint, t->subtitle, false, w->running_hint);
    line++;
    if (height >= 7) {
        terminal_move_to(line++, col);
        terminal_set_fg(t->widget_border);
        repeat("─", width);
    }
    line += top;
    widget_body(app, w, line, col, width, row + height - line - top, now);
}

static void draw_footer(const App *app, int rows, int cols, int height) {
    if (!height) return;
    const Theme *t = &app->theme;
    int row = rows - height / 2;
    int pad = cols >= 100 ? 3 : 0;
    int col = 1 + pad, end = cols - pad + 1;
    bool status = *app->prompt_status && (app->prompt_active || time(NULL) - app->prompt_status_time < 5);
    if (status) {
        label(app->prompt_active && height > 1 ? rows : row, col, end - col,
              app->prompt_status_is_error ? t->accent_today : t->accent_ok, true, app->prompt_status);
        if (!app->prompt_active || height == 1) return;
    }
    if (app->prompt_active) {
        const char *title = !strcmp(app->prompt_target, "conversation") ? "Conversas" : "ESAA";
        const char *hint = "Enter salvar   Esc cancelar";
        if (cols >= 20) {
            label(row, col, end - col, t->accent_b, true, title);
            col += cells(title) + 2;
        }
        if (cols >= 66) {
            end -= cells(hint);
            label(row, end, cells(hint), t->footer, false, hint);
            end -= 2;
        }
        const char *s = app->prompt_input;
        int length = cells(s);
        while (*s && length >= end - col) {
            bool valid;
            length -= next_cell(&s, &valid);
        }
        label(row, col, end - col - 1, t->clock, false, s);
        label(row, col + length, 1, t->footer_key, true, "█");
        return;
    }

    static const struct { const char *key, *name, *short_name; } keys[] = {
        {"q", "Sair", "sair"}, {"r", "Atualizar", "atual."},
        {"s", "Segundos", "seg"}, {"d", "Data", "data"},
        {"p", "ESAA", "ESAA"}, {"c", "Conversas", "conv"}, {"+/-", "Tamanho", "tam"}
    };
    bool compact = cols < 111;
    for (size_t i = 0; i < sizeof(keys)/sizeof(keys[0]); i++) {
        const char *name = compact ? keys[i].short_name : keys[i].name;
        int key = cells(keys[i].key), len = cells(name);
        if (col + key + len + (compact ? 1 : 3) > end) break;
        if (!compact) {
            paint(row, col, key + 2, t->widget_border);
            col++;
        }
        label(row, col, key, t->footer_key, true, keys[i].key);
        terminal_set_bg(t->brand_fg);
        col += key + (compact ? 1 : 2);
        label(row, col, len, t->footer, false, name);
        col += len + (compact ? 2 : 3);
    }
    int path = cells(app->config.config_path);
    if (path && end - col >= path + 3)
        label(row, end - path, path, t->subtitle, false, app->config.config_path);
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
            do {
                app->prompt_cursor--;
            } while (app->prompt_cursor > 0 &&
                     ((unsigned char)app->prompt_input[app->prompt_cursor] & 0xc0) == 0x80);
            app->prompt_status[0] = 0;
            app->prompt_input[app->prompt_cursor] = '\0';
            return true;
        }
        return false;
    }

    if ((key >= 32 && key <= 126) || (key >= 128 && key <= 255)) {
        if (app->prompt_cursor < (int)sizeof(app->prompt_input) - 1) {
            app->prompt_status[0] = 0;
            app->prompt_input[app->prompt_cursor++] = (char)key;
            app->prompt_input[app->prompt_cursor] = '\0';
            return true;
        }
    }

    return false;
}

void app_draw(App *app, bool full_clear) {
    if (!app) return;
    int rows, cols;
    terminal_get_size(&rows, &cols);
    if (rows < 1 || cols < 1) return;
    int count = smaller(app->widget_count, 3);
    Layout l = layout_for(rows, cols, count, app->size, app->show_seconds, app->show_date);
    time_t stamp = time(NULL);
    struct tm now;
    localtime_r(&stamp, &now);

    app->theme = phase_palette(theme_named(app->config.clock.color), sky_phase(now.tm_hour));
    terminal_begin_frame();
    if (full_clear) terminal_clear();
    draw_clock(app, l, cols, &now);
    /* Repaint the gutters too, including when a toggle changes the layout. */
    for (int r = l.sky + 1; r <= rows; r++) paint(r, 1, cols, app->theme.brand_fg);
    int height = rows - l.sky - l.footer - l.gap;
    int margin = cols >= 110 ? 2 : 0;
    int gutter = cols >= 110 ? 2 : 1;
    int widths[3] = {0};
    if (!l.stacked) {
        int available = cols - 2 * margin - (count - 1) * gutter;
        /* Preserve the 2:1:1 split when all columns have room for a title. */
        if (count == 3 && available < 128) {
            widths[0] = widths[1] = available / 3;
            widths[2] = available - 2 * widths[0];
        } else {
            app_calculate_widget_widths(available, count, app->widgets, widths);
        }
    }
    int x = 1 + margin, y = l.sky + l.gap + 1;
    for (int i = 0; i < count && height > 0; i++) {
        int h = l.stacked ? (height + count - i - 1) / (count - i) : height;
        draw_widget(app, &app->widgets[i], y, x, l.stacked ? cols : widths[i], h, &now);
        if (l.stacked) {
            y += h;
            height -= h;
        } else x += widths[i] + gutter;
    }
    terminal_set_bg(app->theme.brand_fg);
    draw_footer(app, rows, cols, l.footer);
    terminal_reset_style();
    terminal_end_frame();
}
