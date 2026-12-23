#include "app.h"
#include "display.h"
#include "scene.h"
#include "visitors.h"
#include "terminal.h"
#include "clock_digits.h"
#include "sanitize.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>
#include <math.h>

static int smaller(int a, int b) { return a < b ? a : b; }

static bool is_esaa_widget(const char *title) {
    if (!title) return false;
    while (*title == ' ' || *title == '\t') title++;
    return strncasecmp(title, "ESAA", 4) == 0;
}

static long long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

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
    if (*cfg->sky.city) {
        WidgetConfig locator = {.argv = {"eclock-sky", app->config.sky.city, "--no-weather"},
                                .argc = cfg->sky.weather ? 2 : 3,
                                .refresh_secs = 600, .timeout_secs = 30};
        widget_runtime_init(&app->locator, &locator);
        app->has_locator = true;
    }
    app->visitors = visitors_new();
    visitors_birthdays(app->visitors, app->config.sky.birthdays, app->config.sky.birthday_count);
    app->last_key = now_ms();
    app_refresh_widgets(app, true);
}

void app_free(App *app) {
    if (!app) return;
    visitors_free(app->visitors);
    for (int i = 0; i < app->widget_count; i++) {
        widget_runtime_free(&app->widgets[i]);
    }
    if (app->has_locator) widget_runtime_free(&app->locator);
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

/* "geo" gives the place and "weather" the conditions when they are known.
 * Every number is checked, since it comes from the network. */
bool app_read_sky(App *app, const char *text) {
    double lat, lon, temperature;
    long long when;
    int cover, rain;
    const char *weather = text ? strstr(text, "weather ") : NULL;
    bool changed = false;
    if (text && sscanf(text, "geo %lf %lf", &lat, &lon) == 2 && fabs(lat) <= 90 && fabs(lon) <= 180) {
        changed = !app->has_place;
        app->latitude = lat;
        app->longitude = lon;
        app->has_place = true;
    }
    if (weather && sscanf(weather, "weather %lld %d %d %lf", &when, &cover, &rain, &temperature) == 4 &&
        when > 0 && cover >= 0 && cover <= 100 && rain >= 0 && rain <= 100 && fabs(temperature) < 100) {
        app->weather_time = (time_t)when;
        app->forecast_cover = cover;
        app->forecast_rain = rain;
        app->temperature = temperature;
        changed = true;
    }
    return changed;
}

/* Conditions older than three hours no longer describe the sky outside. */
static bool has_weather(const App *app, time_t now) {
    return app->weather_time && now - app->weather_time < 3 * 3600 && app->weather_time - now < 3600;
}

/* Update every half hour, or every ten minutes while something is missing. */
static bool locate(App *app) {
    if (!app->has_locator || (app->has_place && !app->config.sky.weather)) return false;
    bool updated = false;
    if (widget_runtime_poll(&app->locator)) {
        updated = app_read_sky(app, app->locator.output);
        app->locator.refresh_secs = app->has_place && time(NULL) - app->weather_time < 1800 ? 1800 : 600;
    }
    if (widget_runtime_needs_refresh(&app->locator)) {
        /* Part of the program, so it is not subject to the widget allowlist. */
        SecurityConfig own = {0};
        widget_runtime_refresh(&app->locator, &own);
    }
    return updated;
}

/* Milliseconds between frames while something moves fast, or 0 when one
 * frame per second is enough. */
static int frame_interval(const App *app, long long ms) {
    unsigned seed;
    if (!app->config.sky.animations) return 0;
    /* The frame after a meteor burns out is drawn by the next second. */
    if (app->stars_out && meteor_step(ms, &seed) >= 0) return 50;
    int interval = app->rain ? 100 : 0, busy = visitors_interval(app->visitors);
    if (busy && (!interval || busy < interval)) interval = busy;
    return interval;
}

/* Time to wait for a key before the next frame. */
int app_frame_wait(const App *app) {
    long long ms = now_ms(), elapsed = ms - app->last_frame;
    int interval = frame_interval(app, ms);
    if (!interval || elapsed < 0) return 100;
    return elapsed >= interval ? 1 : (int)(interval - elapsed);
}

bool app_frame_due(const App *app) {
    long long ms = now_ms();
    int interval = frame_interval(app, ms);
    return interval && ms - app->last_frame >= interval;
}

/* Ease towards the target so a new forecast never makes the sky jump. */
static int ease(int current, int target, long long elapsed_ms, bool first) {
    int step = (int)(elapsed_ms > 60000 ? 60 : elapsed_ms / 1000);
    if (first || abs(target - current) <= step) return target;
    return current + (target > current ? step : -step);
}

static Weather update_weather(App *app, long long ms, bool known) {
    int cover = known ? app->forecast_cover : simulated_cover(ms / 1000);
    int rain = known ? app->forecast_rain : 0;
    long long elapsed = ms - app->last_ease;
    if (!app->last_ease || elapsed >= 1000 || elapsed < 0) {
        if (elapsed < 0) elapsed = 1000;
        app->cover = ease(app->cover, cover, elapsed, !app->last_ease);
        app->rain = ease(app->rain, rain, elapsed, !app->last_ease);
        app->last_ease = ms;
    }
    return (Weather){.cover = app->cover, .rain = app->rain, .heat = known ? (int)lround(app->temperature) : 0,
                     .moon = moon_phase(ms / 1000),
                     .south = !app->has_place || app->latitude < 0,
                     .animate = app->config.sky.animations, .ms = ms};
}

void app_toggle_panels(App *app) {
    static const char *const names[] = {"automáticos, seguem o céu", "claros", "escuros"};
    /* The first press always inverts what is on the screen. */
    PanelMode same = app->light_hour ? PANELS_LIGHT : PANELS_DARK;
    PanelMode other = app->light_hour ? PANELS_DARK : PANELS_LIGHT;
    PanelMode mode = app->config.clock.panels;
    mode = mode == PANELS_AUTO ? other : mode == other ? same : PANELS_AUTO;
    app->config.clock.panels = mode;
    bool saved = config_save_panels(app->config.config_path, mode) == 0;
    snprintf(app->prompt_status, sizeof(app->prompt_status), "Painéis %s%s", names[mode],
             saved ? "" : " (não foi possível gravar a escolha)");
    app->prompt_status_is_error = !saved;
    app->prompt_status_time = time(NULL);
}

/* The palette of the hour stays when it already is what was asked for. */
static Theme panel_theme(Theme now, PanelMode mode) {
    bool light = luminance(now.brand_fg) > 0.2;
    if (mode == PANELS_LIGHT && !light) return phase_palette(theme_named("travessia"), DAY);
    if (mode == PANELS_DARK && light) return phase_palette(theme_named("travessia"), NIGHT);
    return now;
}

void app_rest(App *app, bool on) {
    if (app->resting == on) return;
    app->resting = on;
    app->rest_since = app->last_key = now_ms();
    visitors_hurry(app->visitors, on, app->rest_since);
}

bool app_wake(App *app, int key) {
    app->last_key = now_ms();
    /* These have a use of their own there. */
    if (!app->resting || key == 'f' || key == 'v' || key == 'q') return false;
    app_rest(app, false);
    return true;
}

static bool time_to_rest(App *app) {
    long long idle = now_ms() - app->last_key;
    if (idle < 0) app->last_key += idle;   /* the clock was set back */
    return app->config.sky.rest_after > 0 && !app->resting && !app->prompt_active &&
           idle >= app->config.sky.rest_after * 60000LL;
}

static Layout current_layout(const App *app, int rows, int cols) {
    if (app->resting) return rest_layout(rows, cols, app->show_seconds, app->show_date);
    return layout_for(rows, cols, smaller(app->widget_count, 3), app->size, app->show_seconds, app->show_date);
}

/* On demand, so nobody has to wait to see them all. */
void app_visit(App *app) {
    int rows, cols;
    terminal_get_size(&rows, &cols);
    Layout l = current_layout(app, rows, cols);
    if (app->config.sky.animations && l.scale && visitors_fit(cols, l.sky)) {
        visitors_call(app->visitors, now_ms());
        return;
    }
    snprintf(app->prompt_status, sizeof(app->prompt_status), "%s",
             app->config.sky.animations ? "As visitas precisam de uma janela maior." : "As animações estão desligadas.");
    app->prompt_status_is_error = false;
    app->prompt_status_time = time(NULL);
}

bool app_tick(App *app) {
    if (!app) return false;
    bool updated = false;
    for (int i = 0; i < app->widget_count; i++) {
        if (widget_runtime_poll(&app->widgets[i])) {
            updated = true;
            if (is_esaa_widget(app->widgets[i].title)) visitors_watch(app->visitors, app->widgets[i].output);
        }
    }
    app_refresh_widgets(app, false);
    if (locate(app)) updated = true;
    if (time_to_rest(app)) {
        app_rest(app, true);
        updated = true;
    }
    return updated;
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

/* Words stay readable while someone passes behind them. */
static ColorRgb over(const Scene *s, ColorRgb color, ColorRgb behind) {
    if (!s->visitors || contrast(color, behind) >= 3) return color;
    return readable(color, &behind, 1, luminance(behind) < 0.18, 3);
}

/* Whoever flies past the top line covers it, so words never mix. */
static bool covered(const Scene *s, int row, int x, int width) {
    if (!s->visitors || row > 2) return false;
    int y = 2 * (s->height - row);
    for (int i = x; i < x + width && i < s->cols; i++)
        if (s->visitors[y * s->cols + i].alpha >= 90 || s->visitors[(y + 1) * s->cols + i].alpha >= 90) return true;
    return false;
}

/* Text over the sky keeps whatever is behind each cell. */
static void sky_label(const Scene *s, int row, int col, int width,
                      ColorRgb color, bool bold, const char *text) {
    int y = 2 * (s->height - row) + 1;
    char run[256];
    size_t len = 0;
    int start = col, used;
    const char *end = fit_cells(text, width, &used);
    ColorRgb bg = scene_pixel(s, col - 1, y);
    while (text < end) {
        const char *next = text;
        bool valid;
        int n = next_cell(&next, &valid);
        ColorRgb behind = scene_pixel(s, col - 1, y);
        if (n && covered(s, row, col - 1, n)) {
            run[len] = 0;
            terminal_set_bg(bg);
            label(row, start, col - start, over(s, color, bg), bold, run);
            col += n;
            start = col;
            len = 0;
            text = next;
            continue;
        }
        size_t bytes = (size_t)(next - text);
        if (len && ((n && !same_color(bg, behind)) || len + bytes >= sizeof(run))) {
            run[len] = 0;
            terminal_set_bg(bg);
            label(row, start, col - start, over(s, color, bg), bold, run);
            start = col;
            len = 0;
        }
        if (n) bg = behind;
        memcpy(run + len, text, bytes);
        len += bytes;
        col += n;
        text = next;
    }
    run[len] = 0;
    terminal_set_bg(bg);
    label(row, start, col - start, over(s, color, bg), bold, run);
}

static void sky_centered(const Scene *s, int row, ColorRgb color, const char *text) {
    int width = smaller(s->cols, cells(text));
    sky_label(s, row, (s->cols - width) / 2 + 1, width, color, true, text);
}

/* Write only the solid blocks, leaving the sky visible around them. */
static void draw_glyph_line(int row, int col, const char *line) {
    while (*line) {
        size_t blank = strspn(line, " ");
        col += (int)blank;
        line += blank;
        size_t bytes = strcspn(line, " ");
        if (!bytes) break;
        terminal_move_to(row, col);
        terminal_write_n(line, (int)bytes);
        col += cells(line) - cells(line + bytes);
        line += bytes;
    }
}

static bool english(const App *app) { return !strncasecmp(app->language, "en", 2); }

/* Optional details first, so narrow terminals can drop them. */
static void sky_info(const App *app, const Scene *s, const struct tm *now, int width,
                     char *out, size_t size) {
    static const char *phases[][2] = {
        {"Lua nova", "New moon"}, {"Lua crescente", "Waxing crescent"},
        {"Quarto crescente", "First quarter"}, {"Crescente gibosa", "Waxing gibbous"},
        {"Lua cheia", "Full moon"}, {"Minguante gibosa", "Waning gibbous"},
        {"Quarto minguante", "Last quarter"}, {"Lua minguante", "Waning crescent"}
    };
    char zone[16] = {0}, phase[48] = "", degrees[24] = "";
    strftime(zone, sizeof(zone), "%z", now);
    if (!s->sun)
        snprintf(phase, sizeof(phase), "%s  /  ", phases[(int)(s->weather.moon * 8 + 0.5) % 8][english(app)]);
    if (has_weather(app, (time_t)(s->weather.ms / 1000)))
        snprintf(degrees, sizeof(degrees), "%ld°C  /  ", lround(app->temperature));
    for (int drop = 0; drop < 3; drop++) {
        snprintf(out, size, "%s%s%s  /  UTC%.3s:%.2s", drop < 1 ? phase : "", drop < 2 ? degrees : "",
                 app->theme.name, zone, zone + 3);
        if (cells(out) <= width) return;
    }
}

static void draw_clock(App *app, Layout l, Sky sky, bool sun, Weather weather,
                       int cols, const struct tm *now) {
    const Theme *t = &app->theme;
    int h = l.scale ? clock_digits_height(l.scale) : 1;
    int spare = l.sky - h - l.date;
    int gap = l.date && spare >= 2;
    int start = 1 + (spare - gap + 1) / 2;
    Scene scene = scene_for(sky, sun, weather, cols, l.sky, l.clock_width, t,
                            app->resting && cols >= 100 ? smaller(16, (l.sky - 22) / 2) : 0);
    Digits digits = {.x = (cols - l.clock_width) / 2, .top = 2 * (l.sky - start + 1), .scale = l.scale,
                     .step = clock_digits_char_width(l.scale) + l.scale * ECLOCK_CHAR_SPACING};
    /* A reminder of the way back, soon out of sight. */
    bool hint = app->resting && weather.ms - app->rest_since < 4000 && l.sky >= 10;
    visitors_update(app->visitors, &scene, &digits, now, weather.ms, app->config.sky.visitors);
    draw_sky(&scene, t);
    /* Digits must stand out from the sky and from any cloud passing by. */
    ColorRgb behind[4] = {sky_color(sky, start, l.sky), sky_color(sky, start + h - 1, l.sky)};
    int count = 2;
    if (weather.cover > 4) {
        behind[count++] = scene.cloud[0];
        behind[count++] = scene.cloud[1];
    }
    bool light = luminance(t->clock) > luminance(sky_color(sky, l.sky / 2, l.sky));

    if (start >= 3 && cols >= 40) {
        int row = start >= 4 ? 2 : 1;
        behind[0] = sky_color(sky, row, l.sky);
        behind[1] = behind[0];
        sky_label(&scene, row, 3, 16, readable(t->brand_bg, behind, count, light, 4), true, "▂▅█  elzo-clock");
        char info[160];
        sky_info(app, &scene, now, cols - 24, info, sizeof(info));
        int width = smaller(cells(info), cols - 22);
        sky_label(&scene, row, cols - width - 1, width, readable(t->footer, behind, count, light, 4), false, info);
        behind[0] = sky_color(sky, start, l.sky);
        behind[1] = sky_color(sky, start + h - 1, l.sky);
    }

    struct tm shown = *now;
    int lag = visitors_lag(app->visitors, weather.ms);
    if (lag) {
        time_t fake = (time_t)(weather.ms / 1000) - lag;
        localtime_r(&fake, &shown);
    }
    if (hint) {
        ColorRgb last = scene_pixel(&scene, cols / 2, 0);
        sky_centered(&scene, l.sky, readable(t->date, &last, 1, luminance(last) < 0.2, 4), "qualquer tecla volta aos painéis");
    }

    char time_str[16];
    strftime(time_str, sizeof(time_str), app->show_seconds ? "%H:%M:%S" : "%H:%M", &shown);
    if (l.scale) {
        int x = (cols - l.clock_width) / 2 + 1;
        for (int i = 0; time_str[i]; i++) {
            char **lines = NULL;
            int rows = 0;
            if (clock_digits_render_char(time_str[i], l.scale, &lines, &rows) < 0) return;
            ColorRgb color = time_str[i] == ':' ? t->clock_border : i >= 6 ? t->widget_title : t->clock;
            /* Only the digit in front of the moon has to stand out from it. */
            ColorRgb nearby[5];
            memcpy(nearby, behind, sizeof(behind));
            int extra = 0;
            if (light && scene.disk && scene.x + 6 >= x - 1 &&
                scene.x - 6 < x - 1 + clock_digits_char_width(l.scale)) {
                nearby[count] = mix(scene.light, behind[0], scene.strength);
                extra = 1;
            }
            terminal_set_fg(readable(color, nearby, count + extra, light, 3));
            for (int r = 0; r < rows; r++) {
                terminal_set_bg(sky_color(sky, start + r, l.sky));
                draw_glyph_line(start + r, x, lines[r]);
            }
            x += clock_digits_char_width(l.scale) + l.scale * ECLOCK_CHAR_SPACING;
            clock_digits_free_lines(lines, rows);
        }
    } else {
        sky_centered(&scene, start, readable(t->clock, behind, count, light, 4), time_str);
    }

    if (l.date) {
        char date[128];
        format_app_date(date, sizeof(date), now, app->language);
        if (cells(date) > cols - 2) strftime(date, sizeof(date), "%Y-%m-%d", now);
        if (date[0] >= 'a' && date[0] <= 'z') date[0] = (char)toupper(date[0]);
        behind[0] = behind[1] = sky_color(sky, start + h + gap, l.sky);
        sky_centered(&scene, start + h + gap, readable(t->date, behind, count, light, 4), date);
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
        {"p", "ESAA", "ESAA"}, {"c", "Conversas", "conv"}, {"+/-", "Tamanho", "tam"},
        {"t", "Painéis", "cor"}, {"v", "Visita", "visita"}, {"f", "Descanso", "céu"}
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
    int count = app->resting ? 0 : smaller(app->widget_count, 3);
    Layout l = current_layout(app, rows, cols);
    long long ms = now_ms();
    time_t stamp = (time_t)(ms / 1000);
    struct tm now;
    localtime_r(&stamp, &now);

    SunTimes sun = app->has_place ? sun_times(app->latitude, app->longitude, stamp) : SUN_TIMES_DEFAULT;
    Sky sky = sky_at((now.tm_hour * 60 + now.tm_min) * 60 + now.tm_sec, sun);
    app->theme = theme_named(app->config.clock.color);
    /* The other themes are always nocturnal, day and night. */
    bool natural = !strcmp(app->theme.name, "Travessia");
    if (natural) app->theme = sky_theme(app->theme, sky);
    else {
        sky.from = sky.to = NIGHT;
        sky.mix = 0;
    }
    Weather weather = update_weather(app, ms, has_weather(app, stamp));
    sky.gray = weather.cover <= 60 ? 0 : (weather.cover - 60) * 5 / 2;
    app->stars_out = star_share(sky) >= 80;
    app->last_frame = ms;
    terminal_begin_frame();
    if (full_clear) terminal_clear();
    draw_clock(app, l, sky, natural && sky.sun, weather, cols, &now);
    app->light_hour = luminance(app->theme.brand_fg) > 0.2;
    app->theme = panel_theme(app->theme, app->config.clock.panels);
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
