#include "../src/visitors.h"
#include "../src/display.h"
#include "../src/scene.h"
#include "terminal.h"
#include <locale.h>
#include <unistd.h>
#include "test_harness.h"
#include "app.h"
#include <string.h>

void test_esaa_gets_half_width_without_changing_order(void) {
    WidgetRuntime widgets[3];
    memset(widgets, 0, sizeof(widgets));

    const char *cases[3][3] = {
        {"ESAA", "Agenda", "Sistema"},
        {"Agenda", "ESAA", "Sistema"},
        {"Agenda", "Sistema", "ESAA"}
    };

    for (int c = 0; c < 3; c++) {
        for (int i = 0; i < 3; i++) {
            snprintf(widgets[i].title, sizeof(widgets[i].title), "%s", cases[c][i]);
        }
        int widths[3] = {0};
        app_calculate_widget_widths(100, 3, widgets, widths);

        for (int i = 0; i < 3; i++) {
            if (strcmp(cases[c][i], "ESAA") == 0) {
                TEST_ASSERT(widths[i] >= 48 && widths[i] <= 52, "ESAA must get ~50% width");
            } else {
                TEST_ASSERT(widths[i] >= 23 && widths[i] <= 27, "Non-ESAA must get ~25% width");
            }
        }
        TEST_ASSERT_INT_EQ(widths[0] + widths[1] + widths[2], 100, "total width must sum to 100");
    }
}

void test_widgets_without_esaa_keep_equal_widths(void) {
    WidgetRuntime widgets[3];
    memset(widgets, 0, sizeof(widgets));
    snprintf(widgets[0].title, sizeof(widgets[0].title), "GitHub");
    snprintf(widgets[1].title, sizeof(widgets[1].title), "Agenda");
    snprintf(widgets[2].title, sizeof(widgets[2].title), "Sistema");

    int widths[3] = {0};
    app_calculate_widget_widths(90, 3, widgets, widths);

    TEST_ASSERT_INT_EQ(widths[0], 30, "widget 0 must get 30");
    TEST_ASSERT_INT_EQ(widths[1], 30, "widget 1 must get 30");
    TEST_ASSERT_INT_EQ(widths[2], 30, "widget 2 must get 30");
}

void test_display_width_and_clipping(void) {
    TEST_ASSERT(setlocale(LC_CTYPE, "C.UTF-8") != NULL || setlocale(LC_CTYPE, "") != NULL,
                "UTF-8 locale required");
    TEST_ASSERT_INT_EQ(cells("● relógio · ↻"), 13, "measure cells instead of bytes");
    TEST_ASSERT_INT_EQ(cells("e\xcc\x81"), 1, "combining accent");
    TEST_ASSERT_INT_EQ(cells("a\tb\r"), 4, "control characters consume one space");
    TEST_ASSERT_INT_EQ(cells("a\xff"), 2, "invalid byte is replaced");
    int width = 0;
    const char *tail = fit_cells("ação界x", 5, &width);
    TEST_ASSERT_INT_EQ(width, 4, "no partial wide character");
    TEST_ASSERT_STR_EQ(tail, "界x", "next character remains intact");
    tail = fit_cells("e\xcc\x81x", 1, &width);
    TEST_ASSERT_STR_EQ(tail, "x", "keep accent with its base");
}

void test_clock_fits_terminal(void) {
    Layout l = layout_for(55, 238, 3, 2, true, true);
    TEST_ASSERT(l.scale == 2 && !l.stacked && l.date, "desktop layout");
    l = layout_for(24, 80, 3, 3, true, true);
    TEST_ASSERT(l.scale == 1 && !l.stacked, "small landscape");
    l = layout_for(32, 75, 3, 2, false, true);
    TEST_ASSERT(l.scale == 2 && l.stacked, "portrait without seconds");
    l = layout_for(12, 40, 3, 2, true, false);
    TEST_ASSERT(!l.scale && l.stacked && !l.date, "plain time in a narrow viewport");
    for (int r = 1; r <= 60; r++) {
        for (int c = 1; c <= 240; c++) {
            for (int n = 0; n <= 3; n++) {
                l = layout_for(r, c, n, 3, true, true);
                TEST_ASSERT(l.sky + l.footer + l.gap <= r, "vertical budget");
                TEST_ASSERT(!l.scale || l.clock_width <= c, "horizontal budget");
                TEST_ASSERT(l.sky >= (l.scale ? 5 * l.scale : 1) + l.date, "clock visible");
            }
        }
    }
}

void test_prompt_utf8_backspace(void) {
    App app = {0};
    app.prompt_active = true;
    const unsigned char *p = (const unsigned char *)"/é";
    while (*p) app_prompt_handle_key(&app, *p++);
    app_prompt_handle_key(&app, 127);
    TEST_ASSERT_STR_EQ(app.prompt_input, "/", "delete a whole UTF-8 character");
    TEST_ASSERT_INT_EQ(app.prompt_cursor, 1, "cursor follows byte offset");
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    TEST_ASSERT(!app.prompt_active, "escape still cancels");
}

void test_private_agenda_text(void) {
    const char *input[] = {"qui dez 24       Título privado", "2026-12-25 Evento privado",
                           "Sat Jul 11", "sáb jan 02  Evento", "12:00 Evento", "segredo"};
    const char *want[] = {"qui dez 24 •••", "2026-12-25 •••", "Sat Jul 11",
                          "sáb jan 02 •••", "12:00 •••", "•••"};
    for (size_t i = 0; i < sizeof(input)/sizeof(input[0]); i++) {
        char *s = private_agenda_text(input[i]);
        TEST_ASSERT(s != NULL, "privacy mask");
        TEST_ASSERT_STR_EQ(s, want[i], "only retain date or time");
        free(s);
    }
}

/* Capture the actual output stream. Each frame paints a background first,
 * just like app_draw. Only the composited result should reach stdout. */
static long capture_frame(const char *digit, bool bold, bool full) {
    terminal_begin_frame();
    if (full) terminal_clear();
    terminal_move_to(1, 1);
    terminal_write("            ");
    terminal_move_to(1, 1);
    terminal_write("界e\xcc\x81 ");
    terminal_set_bold(bold);
    terminal_write(digit);
    terminal_reset_style();
    terminal_move_to(2, 1);
    terminal_write("Agenda");
    terminal_end_frame();
    return ftell(stdout);
}

void test_terminal_frame_diff(void) {
    setlocale(LC_CTYPE, "C.UTF-8");
    FILE *out = tmpfile();
    TEST_ASSERT(out, "temporary frame capture");
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    TEST_ASSERT(saved >= 0, "save stdout");
    TEST_ASSERT(dup2(fileno(out), STDOUT_FILENO) >= 0, "redirect stdout");
    long first = capture_frame("8", false, true);
    long same = capture_frame("8", false, false);
    long next = capture_frame("9", false, false);
    long style = capture_frame("9", true, false);
    long full = capture_frame("9", true, true);
    terminal_restore();
    int restored = dup2(saved, STDOUT_FILENO);
    close(saved);
    TEST_ASSERT(restored >= 0, "restore stdout");
    char delta[256] = {0};
    fseek(out, same, SEEK_SET);
    size_t size = (size_t)(next - same);
    size_t n = size < sizeof(delta) ? fread(delta, 1, size, out) : 0;
    fclose(out);
    TEST_ASSERT(first > 0 && first == same, "identical frames are silent");
    TEST_ASSERT(next > same && (long)n == next - same, "small incremental write");
    TEST_ASSERT(strstr(delta, "\033[1;5H9") != NULL, "wide and combining cells place digit correctly");
    TEST_ASSERT(!strstr(delta, "Agenda") && !strstr(delta, "\033[2J"), "no redraw of static content");
    TEST_ASSERT(style > next, "style-only updates reach terminal");
    TEST_ASSERT(full - style >= first, "explicit invalidation redraws even unchanged cells");
}

void test_sky_cycle(void) {
    Theme base = theme_named("travessia");
    Theme day = phase_palette(base, DAY);
    Theme dawn = phase_palette(base, DAWN);
    Theme dusk = phase_palette(base, DUSK);
    TEST_ASSERT(day.header_border.r > 235 && day.clock.r < 40, "day is light with dark digits");
    TEST_ASSERT(dawn.header_border.b < day.header_border.b && dawn.clock.r != day.clock.r, "distinct dawn");
    TEST_ASSERT(dusk.header_border.r > base.header_border.r && dusk.clock.r != base.clock.r, "distinct dusk");
    TEST_ASSERT(phase_palette(base, NIGHT).clock.r == base.clock.r, "original night");
    Theme blue = theme_named("blue");
    TEST_ASSERT(phase_palette(blue, DAY).clock.r == blue.clock.r, "manual theme");
}

static int minutes_apart(int second, int hour, int minute) {
    return abs(second - (hour * 60 + minute) * 60) / 60;
}

void test_sun_times(void) {
    /* Published times for Sao Paulo at both solstices, and an equator check. */
    setenv("TZ", "<-03>3", 1);
    tzset();
    SunTimes s = sun_times(-23.55, -46.64, 1797951600); /* 2026-12-22 12:00 */
    TEST_ASSERT(minutes_apart(s.rise, 5, 17) <= 3 && minutes_apart(s.set, 18, 53) <= 3, "summer");
    s = sun_times(-23.55, -46.64, 1782054000);          /* 2026-06-21 12:00 */
    TEST_ASSERT(minutes_apart(s.rise, 6, 47) <= 3 && minutes_apart(s.set, 17, 28) <= 3, "winter");
    SunTimes early = sun_times(-23.55, -46.64, 1782054000 - 12 * 3600 + 1);
    SunTimes late = sun_times(-23.55, -46.64, 1782054000 + 12 * 3600 - 1);
    TEST_ASSERT(early.rise == s.rise && late.rise == s.rise, "stable during the whole day");
    for (int lat = -90; lat <= 90; lat += 5) {
        s = sun_times(lat, -46.64, 1782054000);
        TEST_ASSERT(s.set - s.rise >= 4 * 3600 - 2 && s.set - s.rise <= 20 * 3600 + 2, "polar limits");
    }
    unsetenv("TZ");
    tzset();
}

/* Share of each phase, to check that nothing jumps between seconds. */
static void shares(Sky s, int out[4]) {
    memset(out, 0, 4 * sizeof(int));
    out[s.from] += 100 - s.mix;
    out[s.to] += s.mix;
}

void test_sky_transitions(void) {
    SunTimes cases[] = {SUN_TIMES_DEFAULT, {5 * 3600 + 1020, 18 * 3600 + 3180},
                        {10 * 3600, 14 * 3600}, {2 * 3600, 22 * 3600}, {20 * 3600, 32 * 3600}};
    for (size_t c = 0; c < sizeof(cases)/sizeof(cases[0]); c++) {
        int before[4], after[4], bodies = 0;
        Sky last = sky_at(86399, cases[c]);
        shares(last, before);
        for (int t = 0; t < 86400; t++) {
            Sky s = sky_at(t, cases[c]);
            shares(s, after);
            TEST_ASSERT(s.mix >= 0 && s.mix <= 100, "valid mix");
            TEST_ASSERT(s.elapsed >= 0 && s.elapsed < s.length, "body above the horizon");
            for (int i = 0; i < 4; i++)
                TEST_ASSERT(abs(after[i] - before[i]) <= 2, "the sky never jumps");
            if (s.sun != last.sun) bodies++;
            memcpy(before, after, sizeof(before));
            last = s;
        }
        TEST_ASSERT_INT_EQ(bodies, 2, "one sunrise and one sunset");
    }
    Sky noon = sky_at(12 * 3600, SUN_TIMES_DEFAULT), midnight = sky_at(0, SUN_TIMES_DEFAULT);
    TEST_ASSERT(noon.sun && noon.from == DAY && !noon.mix, "day");
    TEST_ASSERT(!midnight.sun && midnight.to == NIGHT && midnight.mix == 100, "night");
}

void test_sky_path(void) {
    int x, y, px = 0, py = 0;
    const int lengths[] = {4 * 3600, 12 * 3600, 20 * 3600};
    for (int i = 0; i < 3; i++) {
        int n = lengths[i];
        sky_path(0, n, 200, 8, 6, 32, &x, &y);
        TEST_ASSERT(x == 8 && y == 6, "rises on the left horizon");
        sky_path(n / 2, n, 200, 8, 6, 32, &x, &y);
        TEST_ASSERT((x == 99 || x == 100) && y == 32, "halfway overhead");
        sky_path(n - 1, n, 200, 8, 6, 32, &x, &y);
        TEST_ASSERT(x >= 190 && x <= 191 && y == 6, "sets on the right horizon");
        for (int s = 0; s < n; s++) {
            sky_path(s, n, 200, 8, 6, 32, &x, &y);
            TEST_ASSERT(x >= 8 && x <= 191 && y >= 6 && y <= 32, "inside the sky");
            if (s) {
                TEST_ASSERT(x == px || x == px + 1, "steady movement to the right");
                TEST_ASSERT(s <= n / 2 ? y >= py : y <= py, "rises, then sets");
            }
            px = x;
            py = y;
        }
    }
}

void test_moon_phase(void) {
    /* Published instants (UTC): full 2026-12-24 01:28, new 2024-04-08 18:21,
     * first quarter 2024-04-15 19:13, last quarter 2024-05-01 11:27. */
    const struct { time_t when; double phase; } known[] = {
        {1798075680, 0.5}, {1712600460, 0}, {1713208380, 0.25}, {1714562820, 0.75}};
    for (size_t i = 0; i < sizeof(known)/sizeof(known[0]); i++) {
        double off = moon_phase(known[i].when) - known[i].phase;
        if (off > 0.5) off -= 1;
        TEST_ASSERT(off < 0.006 && off > -0.006, "within a few hours");
    }
    for (time_t t = 0; t < 4000000000; t += 86400 * 5) {
        double phase = moon_phase(t);
        TEST_ASSERT(phase >= 0 && phase < 1, "phase range");
    }
}

static int lit_side(double phase, bool south) {
    Theme t = theme_named("travessia");
    Sky sky = sky_at(0, SUN_TIMES_DEFAULT);
    Weather w = {.moon = phase, .south = south};
    Scene s = scene_for(sky, false, w, 238, 20, 110, &t, 0);
    int left = 0, right = 0;
    for (int dy = -5; dy <= 5; dy++)
        for (int dx = 1; dx <= 5; dx++) {
            left += luminance(scene_pixel(&s, s.x - dx, s.y + dy)) > 0.12;
            right += luminance(scene_pixel(&s, s.x + dx, s.y + dy)) > 0.12;
        }
    if (left > 30 && right > 30) return 2;
    return left == right ? 0 : left > right ? -1 : 1;
}

void test_moon_shape(void) {
    TEST_ASSERT_INT_EQ(lit_side(0.5, true), 2, "full moon");
    TEST_ASSERT_INT_EQ(lit_side(0, true), 0, "new moon");
    TEST_ASSERT_INT_EQ(lit_side(0.25, false), 1, "first quarter, north");
    TEST_ASSERT_INT_EQ(lit_side(0.25, true), -1, "first quarter, south");
    TEST_ASSERT_INT_EQ(lit_side(0.75, true), 1, "last quarter, south");
}

void test_clouds_and_meteors(void) {
    Theme t = theme_named("travessia");
    Sky sky = sky_at(12 * 3600, SUN_TIMES_DEFAULT);
    int clear = 0, highest = 0;
    for (long long s = 1798000000; s < 1798000000 + 60 * 86400; s += 600) {
        int cover = simulated_cover(s);
        TEST_ASSERT(cover >= 0 && cover <= 65, "simulated cover");
        TEST_ASSERT(abs(simulated_cover(s + 60) - cover) <= 2, "gradual change");
        clear += cover <= 4;
        if (cover > highest) highest = cover;
    }
    TEST_ASSERT(clear > 60 * 144 / 10 && highest > 45, "both clear and cloudy periods");
    Scene before = {0};
    for (int i = 0; i < 40000; i++) {
        Weather w = {.cover = 100, .animate = true, .ms = 1798000000000LL + i * 1000LL};
        Scene s = scene_for(sky, true, w, 238, 20, 110, &t, 0);
        for (int k = 0; k < ECLOCK_CLOUDS; k++) {
            const Cloud *a = &before.clouds[k], *b = &s.clouds[k];
            TEST_ASSERT(b->y >= 0 && b->y + b->h <= 40, "cloud inside the sky");
            bool outside = i && a->x + a->w <= 0 && b->x >= 238;
            TEST_ASSERT(!i || a->x == b->x || a->x == b->x + 1 || outside, "drifts one column at a time");
        }
        before = s;
    }
    int seen = 0, steps = 0;
    unsigned seed;
    for (long long ms = 1798000200000LL; ms < 1798000200000LL + 86400000LL; ms += 100) {
        int step = meteor_step(ms, &seed);
        TEST_ASSERT(step >= -1 && step <= 43, "meteor path");
        if (step >= 0 && !steps) seen++;
        steps = step >= 0;
    }
    TEST_ASSERT_INT_EQ(seen, 96, "one per quarter of an hour");
}

void test_read_sky(void) {
    App app = {0};
    TEST_ASSERT(!app_read_sky(&app, NULL) && !app_read_sky(&app, "erro: sem acesso"), "failure");
    TEST_ASSERT(!app.has_place && !app.weather_time, "nothing known");
    TEST_ASSERT(app_read_sky(&app, "geo -23.55 -46.64\n"), "place only");
    TEST_ASSERT(app.has_place && !app.weather_time, "no weather yet");
    TEST_ASSERT(app_read_sky(&app, "geo -23.55 -46.64\nweather 1798000000 80 65 21.4\n"), "weather");
    TEST_ASSERT(app.forecast_cover == 80 && app.forecast_rain == 65 && app.temperature > 21, "values");
    TEST_ASSERT(!app_read_sky(&app, "geo 999 0\nweather 1798000000 180 65 21.4\n"), "out of range");
    TEST_ASSERT(!app_read_sky(&app, "geo nan nan\nweather 1798000000 80 65 nan\n"), "not a number");
    TEST_ASSERT(app.forecast_cover == 80 && app.latitude < -23, "previous values are kept");
}

void test_frame_rate(void) {
    App app = {0};
    app.rain = 50;
    TEST_ASSERT(!app_frame_due(&app) && app_frame_wait(&app) == 100, "animations off");
    app.config.sky.animations = true;
    TEST_ASSERT(app_frame_due(&app) && app_frame_wait(&app) == 1, "late frame with rain");
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    app.last_frame = ts.tv_sec * 1000LL + ts.tv_nsec / 1000000 + 5000;
    TEST_ASSERT(!app_frame_due(&app) && app_frame_wait(&app) == 100, "clock moved back");
    app.last_frame = 0;
    app.rain = 0;
    TEST_ASSERT(!app_frame_due(&app) && app_frame_wait(&app) == 100, "calm sky");
}

static Scene visit_scene(int cols, int height, long long ms) {
    Theme t = theme_named("travessia");
    Weather w = {.animate = true, .ms = ms, .moon = 0.5};
    return scene_for(sky_at(12 * 3600, SUN_TIMES_DEFAULT), true, w, cols, height, 110, &t, 0);
}

void test_visitors(void) {
    const long long start = 1800000000000LL;
    struct tm now = {.tm_hour = 12, .tm_wday = 5};
    Digits d = {.x = 20, .step = 14, .top = 32, .scale = 2};
    Visitors *v = visitors_new();
    for (int k = 0; k < VISITOR_KINDS; k++) {
        for (unsigned seed = 0; seed < 64; seed += 33) {
            visitors_start(v, (VisitorKind)k, start, seed);
            int drawn = 0, frames = 0;
            for (long long t = 0; visitors_current(v) == k && frames < 1000; t += 200, frames++) {
                Scene s = visit_scene(150, 20, start + t);
                visitors_update(v, &s, &d, &now, start + t, false);
                bool any = false;
                for (int i = 0; s.visitors && i < 150 * 40; i++) any |= s.visitors[i].alpha > 0;
                drawn += any;
            }
            TEST_ASSERT(drawn > 20 && frames < 600, "every visitor shows up and leaves");
        }
    }
    TEST_ASSERT(visitors_interval(v) == 0, "back to one frame per second");
    visitors_start(v, PLANE, start, 1);
    TEST_ASSERT(visitors_interval(v) == 100, "smooth while someone passes");
    Scene s = visit_scene(60, 12, start);
    visitors_update(v, &s, &d, &now, start, true);
    TEST_ASSERT(!s.visitors && visitors_current(v) == NOBODY, "no room in small windows");
    visitors_call(v, start);
    TEST_ASSERT(visitors_current(v) == ROCKET, "the rocket comes first");
    visitors_free(v);
}

static VisitorKind after_panel(Visitors *v, const char *panel, bool spontaneous) {
    struct tm now = {.tm_hour = 12};
    Digits d = {.x = 20, .step = 14, .top = 32, .scale = 2};
    Scene s = visit_scene(150, 20, 1800000000000LL);
    visitors_watch(v, panel);
    visitors_update(v, &s, &d, &now, 1800000000000LL, spontaneous);
    VisitorKind kind = visitors_current(v);
    visitors_start(v, NOBODY, 0, 0);
    return kind;
}

void test_rocket_launch(void) {
    Visitors *v = visitors_new();
    TEST_ASSERT(after_panel(v, "status T:1 I:0 R:1 D:7 B:0\nroot: /a\n", true) == NOBODY, "first reading");
    TEST_ASSERT(after_panel(v, "status T:1 I:0 R:1 D:7 B:0\nroot: /a\n", true) == NOBODY, "nothing new");
    TEST_ASSERT(after_panel(v, "status T:1 I:0 R:0 D:8 B:0\nroot: /a\n", true) == ROCKET, "task finished");
    TEST_ASSERT(after_panel(v, "status T:1 I:0 R:0 D:8 B:0\nroot: /a\n", true) == NOBODY, "only once");
    TEST_ASSERT(after_panel(v, "falha: tempo esgotado\n", true) == NOBODY, "failed update");
    TEST_ASSERT(after_panel(v, "status T:1 I:0 R:0 D:9 B:0\nroot: /a\n", true) == ROCKET, "after a failure");
    TEST_ASSERT(after_panel(v, "status T:0 I:0 R:0 D:90 B:0\nroot: /b\n", true) == NOBODY, "another project");
    TEST_ASSERT(after_panel(v, "status T:0 I:0 R:0 D:91 B:0\nroot: /b\n", false) == NOBODY, "visitors off");
    TEST_ASSERT(after_panel(v, NULL, true) == NOBODY, "no panel");
    visitors_free(v);
}

void test_visitor_seasons(void) {
    Omens noon = {.hour = 12, .month = 11, .day = 22}, late = {.hour = 1, .night = true, .month = 5};
    Omens eve = {.hour = 21, .night = true, .month = 11, .day = 24}, wet = {.hour = 12, .rain = 60};
    TEST_ASSERT(!visitor_weight(SANTA, &noon) && visitor_weight(SANTA, &eve), "only on Christmas Eve");
    Omens morning = {.hour = 9, .month = 11, .day = 24}, after = {.hour = 9, .month = 11, .day = 25};
    TEST_ASSERT(visitor_weight(CHIMNEY, &morning) && visitor_weight(CHIMNEY, &eve) && !visitor_weight(CHIMNEY, &noon) &&
                !visitor_weight(CHIMNEY, &after), "the chimney is for Christmas Eve");
    TEST_ASSERT(visitor_weight(CHOIR, &noon) && visitor_weight(CHOIR, &eve) && !visitor_weight(CHOIR, &wet),
                "carols are for December");
    TEST_ASSERT(!visitor_weight(OWL, &noon) && visitor_weight(OWL, &late), "owls after midnight");
    TEST_ASSERT(!visitor_weight(JUNINA, &eve) && visitor_weight(JUNINA, &late), "June nights");
    TEST_ASSERT(!visitor_weight(UMBRELLA, &noon) && visitor_weight(UMBRELLA, &wet), "umbrellas in the rain");
    TEST_ASSERT(visitor_weight(ARK, &wet) > visitor_weight(ARK, &noon), "the ark likes the rain");
    TEST_ASSERT(visitor_weight(DAYDREAM, &noon) && !visitor_weight(DAYDREAM, &late), "clouds are for the day");
    TEST_ASSERT(!visitor_weight(FRIED_EGG, &noon), "eggs do not fry on a mild day");
    noon.heat = late.heat = wet.heat = 34;
    TEST_ASSERT(visitor_weight(FRIED_EGG, &noon) && !visitor_weight(FRIED_EGG, &late) &&
                !visitor_weight(FRIED_EGG, &wet), "only under a hot sun");
    TEST_ASSERT(!visitor_weight(WITCH, &late), "witches need a full moon");
    late.full_moon = true;
    TEST_ASSERT(visitor_weight(WITCH, &late) && !visitor_weight(TURTLE, &late), "full moon");
    late.stuck = true;
    TEST_ASSERT(visitor_weight(TURTLE, &late), "slow task");
    TEST_ASSERT(!visitor_weight(ROCKET, &late) && !visitor_weight(RETURN, &late), "these follow events");
}

/* Average column of whatever is drawn, from 0 to 149. */
static int visit_column(Visitors *v, VisitorKind kind, long long t) {
    const long long start = 1800000000000LL;
    struct tm now = {.tm_hour = 12};
    Digits d = {.x = 20, .step = 14, .top = 32, .scale = 2};
    Scene s = visit_scene(150, 20, start + t);
    visitors_start(v, kind, start, 7);
    visitors_update(v, &s, &d, &now, start + t, false);
    long sum = 0, count = 0;
    for (int i = 0; s.visitors && i < 150 * 40; i++)
        if (s.visitors[i].alpha) { sum += i % 150; count++; }
    return count ? (int)(sum / count) : -1;
}

void test_visitor_sides(void) {
    Visitors *v = visitors_new();
    for (int k = 0; k < VISITOR_KINDS; k++) {
        /* On both sides at once, in the middle or always the same way. */
        if (k == FIREFLIES || k == FIREWORKS || k == CANDLES || k == VALENTINES || k == WEDNESDAY || k == BIRTHDAY || k == SURPRISE ||
            k == BANNER || k == MUNDIAL || k == FOOTBALL || k == ARK) continue;
        int a = visit_column(v, (VisitorKind)k, 2500), b = visit_column(v, (VisitorKind)k, 2500);
        TEST_ASSERT(a >= 0 && b >= 0 && abs(a + b - 149) <= 3, "the next visit mirrors the last one");
        TEST_ASSERT((a < 75) != (b < 75) || k == HERO || k == CAT, "opposite sides");
    }
    visitors_free(v);
}

void test_toggle_panels(void) {
    App app = {0};
    const PanelMode night[] = {PANELS_LIGHT, PANELS_DARK, PANELS_AUTO};
    const PanelMode day[] = {PANELS_DARK, PANELS_LIGHT, PANELS_AUTO};
    for (int i = 0; i < 6; i++) {
        app.light_hour = i >= 3;
        app_toggle_panels(&app);
        TEST_ASSERT(app.config.clock.panels == (i < 3 ? night[i] : day[i - 3]), "first press inverts the panels");
    }
    TEST_ASSERT(app.prompt_status_is_error, "says when the choice was not saved");
}

static VisitorKind day_kind(int year, int month, int day, int weekday, int hour) {
    Omens o = {.year = year, .month = month - 1, .day = day, .weekday = weekday, .hour = hour};
    VisitorKind best = NOBODY;
    for (int k = FIREWORKS; k <= PROGRAMMERS; k++)
        if (visitor_weight((VisitorKind)k, &o)) best = (VisitorKind)k;
    return best;
}

void test_visitor_calendar(void) {
    static const struct { int year, month, day; VisitorKind kind; } days[] = {
        {2027, 1, 1, HAMMOCK}, {2027, 1, 25, BUS}, {2027, 2, 5, NOBODY}, {2027, 2, 6, CARNIVAL},
        {2027, 2, 9, CARNIVAL}, {2027, 2, 10, NOBODY}, {2027, 3, 26, REHEARSAL}, {2027, 3, 28, EASTER},
        {2027, 5, 27, CARPET}, {2024, 3, 31, EASTER}, {2024, 2, 13, CARNIVAL}, {2025, 4, 20, EASTER},
        {2026, 4, 5, EASTER}, {2038, 4, 25, EASTER}, {2027, 4, 1, PRANK}, {2027, 4, 21, TOOTH},
        {2027, 5, 1, DAY_OFF}, {2027, 6, 12, VALENTINES}, {2027, 7, 9, STEAM_TRAIN}, {2027, 9, 7, CRY},
        {2027, 9, 13, PROGRAMMERS}, {2028, 9, 12, PROGRAMMERS}, {2028, 9, 13, NOBODY},
        {2027, 10, 12, TRAMPOLINE}, {2027, 11, 2, CANDLES}, {2027, 11, 15, MARSHAL},
        {2027, 11, 20, CAPOEIRA}, {2027, 12, 25, BEACH_SANTA}, {2027, 12, 26, NOBODY}
    };
    for (size_t i = 0; i < sizeof(days) / sizeof(days[0]); i++)
        TEST_ASSERT(day_kind(days[i].year, days[i].month, days[i].day, 2, 12) == days[i].kind, "each one on its date");
    TEST_ASSERT(day_kind(2027, 1, 1, 5, 0) == FIREWORKS, "fireworks at night");
    TEST_ASSERT(day_kind(2027, 5, 9, 0, 12) == MOTHERS && day_kind(2027, 5, 2, 0, 12) == NOBODY, "second Sunday of May");
    TEST_ASSERT(day_kind(2027, 8, 8, 0, 12) == FATHERS && day_kind(2027, 8, 15, 0, 12) == NOBODY, "second Sunday of August");
    for (int k = FIREWORKS; k < VISITOR_KINDS; k++) {
        bool ever = false;
        for (int day = 0; day < 366 * 24 && !ever; day++) {
            time_t t = 1798772400 + day * 3600LL;    /* 2027 */
            struct tm now;
            gmtime_r(&t, &now);
            Omens o = {.year = now.tm_year + 1900, .month = now.tm_mon, .day = now.tm_mday, .weekday = now.tm_wday,
                       .hour = now.tm_hour, .night = now.tm_hour < 5 || now.tm_hour > 18, .rain = day % 3 ? 0 : 50,
                       .birthday = now.tm_mday == 7, .surprise = now.tm_mday == 7, .heat = 34};
            ever = visitor_weight((VisitorKind)k, &o) > 0;
        }
        TEST_ASSERT(ever, "nobody is forgotten");
    }
}

static VisitorKind arrival(Visitors *v, struct tm now, long long ms) {
    Digits d = {.x = 20, .step = 14, .top = 32, .scale = 2};
    Scene s = visit_scene(150, 20, ms);
    visitors_update(v, &s, &d, &now, ms, true);
    VisitorKind kind = visitors_current(v);
    visitors_start(v, NOBODY, 0, 0);
    return kind;
}

void test_punctual_visitors(void) {
    const long long start = 1800000000000LL;
    Visitors *v = visitors_new();
    struct tm wed = {.tm_wday = 3, .tm_hour = 15, .tm_min = 59, .tm_mon = 5, .tm_mday = 9, .tm_year = 127, .tm_yday = 159};
    TEST_ASSERT(arrival(v, wed, start) == NOBODY, "not yet");
    wed.tm_hour = 16; wed.tm_min = 0;
    TEST_ASSERT(arrival(v, wed, start + 1000) == WEDNESDAY, "16h on the dot");
    TEST_ASSERT(arrival(v, wed, start + 2000) == NOBODY, "once is enough");
    wed.tm_wday = 4; wed.tm_yday++; wed.tm_mday++;
    TEST_ASSERT(arrival(v, wed, start + 3000) == NOBODY, "not on Thursdays");
    struct tm year = {.tm_mday = 1, .tm_year = 128, .tm_wday = 6};
    TEST_ASSERT(arrival(v, year, start + 4000) == FIREWORKS, "midnight");

    TEST_ASSERT(visitors_lag(v, start) == 0, "honest clock");
    visitors_start(v, PRANK, start, 1);
    int lags[] = {0, 0, 0, 2, 4, 6, 0, 0};
    for (int i = 0; i < 8; i++) TEST_ASSERT(visitors_lag(v, start + i * 1000 + 500) == lags[i], "three seconds backwards");
    visitors_free(v);
}

void test_narrow_visits(void) {
    /* Long names, odd letters and the smallest header that has room. */
    const long long start = 1800000000000LL;
    Birthday list[] = {{1, 1, "Conceição d'Ávila Müller", true}, {2, 2, "Zoë", false}, {3, 3, "", true}, {4, 4, "\xe2\x98\x83 \xc3", true}};
    struct tm now = {.tm_hour = 12, .tm_mday = 9};
    Digits d = {.x = 12, .step = 7, .top = 25, .scale = 1};
    Visitors *v = visitors_new();
    visitors_birthdays(v, list, 4);
    for (int k = FIREWORKS; k < VISITOR_KINDS; k++)
        /* Every proverb, and a few of everything else. */
        for (unsigned seed = 0; seed < 25; seed += k == CHAPOLIN ? 1 : k == BIRTHDAY || k == SURPRISE ? 5 : 13) {
            visitors_start(v, (VisitorKind)k, start, seed);
            int frames = 0;
            for (long long t = 0; visitors_current(v) == k && frames < 600; t += 200, frames++) {
                Scene s = visit_scene(80, 17, start + t);
                visitors_update(v, &s, &d, &now, start + t, false);
            }
            TEST_ASSERT(frames > 20 && frames < 600, "every scene ends in a small window too");
        }
    visitors_free(v);
}

void test_rest_mode(void) {
    App app = {0};
    app.config.sky.animations = app.show_seconds = app.show_date = true;
    app.visitors = visitors_new();
    app.config.sky.rest_after = 1;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    long long ms = ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
    app.last_key = ms - 50000;
    app_tick(&app);
    TEST_ASSERT(!app.resting, "still time to go");
    app.last_key = ms - 61000;
    app.prompt_active = true;
    app_tick(&app);
    TEST_ASSERT(!app.resting, "never while typing a path");
    app.prompt_active = false;
    TEST_ASSERT(app_tick(&app) && app.resting, "a minute without keys");
    TEST_ASSERT(!app_wake(&app, 'v') && app.resting, "visits can still be called");
    TEST_ASSERT(app_wake(&app, 's') && !app.resting, "any other key only brings the panels back");
    TEST_ASSERT(!app_wake(&app, 's'), "then keys work as usual");
    app_tick(&app);
    TEST_ASSERT(!app.resting, "the wait starts over");
    app.config.sky.rest_after = 0;
    app.last_key = 0;
    app_tick(&app);
    TEST_ASSERT(!app.resting, "off by default");
    app_rest(&app, true);
    TEST_ASSERT(app.resting, "by hand");
    visitors_free(app.visitors);
    for (int rows = 1; rows < 60; rows += 7)
        for (int cols = 10; cols < 220; cols += 30) {
            Layout l = rest_layout(rows, cols, true, true);
            TEST_ASSERT(l.sky == rows && !l.footer && l.clock_width <= cols, "the sky takes the whole window");
        }
    /* The usual landscape, moved down to uncover what the panels hide. */
    Theme t = theme_named("travessia");
    Weather w = {0};
    Sky sky = sky_at(12 * 3600, SUN_TIMES_DEFAULT);
    Scene usual = scene_for(sky, true, w, 238, 20, 110, &t, 0), rest = scene_for(sky, true, w, 238, 55, 165, &t, 16);
    int land = 0;
    for (int x = 0; x < 238; x++) {
        TEST_ASSERT(scene_floor(&rest, x) >= 16, "there is ground from side to side");
        for (int y = 0; y < 16; y++) {
            bool a = same_color(scene_pixel(&usual, x, y), usual.ground[3]);
            land += a;
            TEST_ASSERT(!a || scene_floor(&rest, x) + 14 >= y, "firs grow from the ground");
        }
    }
    TEST_ASSERT(land > 200, "there are mountains to compare");
    /* The lake never covers the cabin, not even in a window standing up. */
    int roof = 0;    /* and windows */
    for (int cols = 260; cols >= 100; cols -= 4) {
        Scene s = scene_for(sky, true, w, cols, 102, 55, &t, 16);
        int tiles = 0;
        for (int x = 0; x < cols; x++)
            for (int y = 0; y < 16; y++) tiles += same_color(scene_pixel(&s, x, y), (ColorRgb){178, 74, 62}) +
                                                same_color(scene_pixel(&s, x, y), (ColorRgb){150, 206, 226});
        if (!roof) roof = tiles;
        TEST_ASSERT(roof == 54 && tiles == roof, "the whole house is in sight");
    }
}

void test_rest_variety(void) {
    Digits d = {.x = 20, .step = 14, .top = 32, .scale = 2};
    struct tm now = {.tm_hour = 12, .tm_wday = 2, .tm_mon = 7, .tm_mday = 18, .tm_year = 127, .tm_yday = 229};
    long long ms = 1800000000000LL;
    Visitors *v = visitors_new();
    visitors_hurry(v, true, ms);
    int times[VISITOR_KINDS] = {0}, visits = 0;
    VisitorKind last = NOBODY;
    for (long long from = ms; ms < from + 20 * 60000 && visits < 25; ms += 200) {
        Scene s = visit_scene(150, 20, ms);
        visitors_update(v, &s, &d, &now, ms, true);
        VisitorKind kind = visitors_current(v);
        if (kind != last && kind != NOBODY) { times[kind]++; visits++; }
        last = kind;
    }
    int kinds = 0;
    for (int k = 0; k < VISITOR_KINDS; k++) kinds += times[k] > 0;
    TEST_ASSERT(visits == 25 && kinds >= 20, "one after another, hardly ever repeating");
    TEST_ASSERT(!times[BATS] && times[FLOCK] + times[BALLOON] + times[KITE] + times[TOUCAN] + times[VULTURE] >= 2,
                "noon belongs to the birds, not to the bats");
    visitors_hurry(v, false, ms);
    visitors_start(v, NOBODY, 0, 0);
    Scene s = visit_scene(150, 20, ms + 60000);
    visitors_update(v, &s, &d, &now, ms + 60000, true);
    TEST_ASSERT(visitors_current(v) == NOBODY, "back to the usual pace");
    visitors_free(v);
}
