#include "../src/display.h"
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
    Theme base = theme_named("serra-lunar");
    Theme day = phase_palette(base, DAY);
    Theme dawn = phase_palette(base, DAWN);
    Theme dusk = phase_palette(base, DUSK);
    TEST_ASSERT(day.header_border.r > 235 && day.clock.r < 40, "day is light with dark digits");
    TEST_ASSERT(dawn.header_border.b < day.header_border.b && dawn.clock.r != day.clock.r, "distinct dawn");
    TEST_ASSERT(dusk.header_border.r > base.header_border.r && dusk.clock.r != base.clock.r, "distinct dusk");
    TEST_ASSERT(phase_palette(base, NIGHT).clock.r == base.clock.r, "original night");
    Theme blue = theme_named("blue");
    TEST_ASSERT(phase_palette(blue, DAY).clock.r == blue.clock.r, "manual theme");
    for (int hour = 0; hour < 24; hour++) {
        SkyPhase phase = sky_phase(hour);
        TEST_ASSERT((phase == NIGHT) == (hour < 6 || hour >= 18), "moon only at night");
    }
    TEST_ASSERT(sky_phase(6) == DAWN && sky_phase(7) == DAWN, "sunrise");
    TEST_ASSERT(sky_phase(8) == DAY && sky_phase(16) == DAY, "daylight");
    TEST_ASSERT(sky_phase(17) == DUSK, "sunset");
}
