#include "theme.h"
#include <string.h>
#include <strings.h>

static inline ColorRgb rgb(uint8_t r, uint8_t g, uint8_t b) {
    ColorRgb c = {r, g, b};
    return c;
}

Theme theme_akita(void) {
    Theme t;
    strncpy(t.name, "akita", sizeof(t.name) - 1);
    t.name[sizeof(t.name) - 1] = '\0';
    t.clock = rgb(168, 184, 154);
    t.clock_border = rgb(90, 100, 88);
    t.date = rgb(150, 150, 145);
    t.brand_bg = rgb(168, 184, 154);
    t.brand_fg = rgb(20, 24, 28);
    t.subtitle = rgb(110, 115, 120);
    t.widget_title = rgb(232, 156, 74);
    t.widget_border = rgb(70, 78, 88);
    t.widget_body = rgb(210, 214, 220);
    t.accent_a = rgb(130, 150, 230);
    t.accent_b = rgb(180, 140, 220);
    t.accent_ok = rgb(140, 200, 150);
    t.accent_today = rgb(235, 80, 80);
    t.footer_key = rgb(232, 156, 74);
    t.footer = rgb(100, 105, 110);
    t.header_border = rgb(55, 60, 68);
    return t;
}

static Theme theme_simple(const char *name, ColorRgb primary, ColorRgb accent) {
    Theme t;
    strncpy(t.name, name, sizeof(t.name) - 1);
    t.name[sizeof(t.name) - 1] = '\0';
    t.clock = primary;
    t.clock_border = primary;
    t.date = rgb(180, 180, 180);
    t.brand_bg = primary;
    t.brand_fg = rgb(0, 0, 0);
    t.subtitle = rgb(120, 120, 120);
    t.widget_title = accent;
    t.widget_border = rgb(100, 100, 100);
    t.widget_body = rgb(240, 240, 240);
    t.accent_a = primary;
    t.accent_b = accent;
    t.accent_ok = rgb(80, 220, 80);
    t.accent_today = rgb(240, 60, 60);
    t.footer_key = accent;
    t.footer = rgb(120, 120, 120);
    t.header_border = rgb(80, 80, 80);
    return t;
}

Theme theme_named(const char *name) {
    if (!name || name[0] == '\0') {
        return theme_akita();
    }
    if (strcasecmp(name, "akita") == 0 || strcasecmp(name, "tclock") == 0 || strcasecmp(name, "sage") == 0) {
        return theme_akita();
    }
    if (strcasecmp(name, "cyan") == 0) {
        return theme_simple("cyan", rgb(0, 230, 230), rgb(240, 220, 0));
    }
    if (strcasecmp(name, "green") == 0) {
        return theme_simple("green", rgb(80, 220, 80), rgb(240, 220, 0));
    }
    if (strcasecmp(name, "magenta") == 0 || strcasecmp(name, "pink") == 0) {
        return theme_simple("magenta", rgb(240, 80, 240), rgb(0, 230, 230));
    }
    if (strcasecmp(name, "yellow") == 0) {
        return theme_simple("yellow", rgb(240, 220, 0), rgb(240, 80, 240));
    }
    if (strcasecmp(name, "blue") == 0) {
        return theme_simple("blue", rgb(80, 140, 255), rgb(240, 220, 0));
    }
    if (strcasecmp(name, "white") == 0) {
        return theme_simple("white", rgb(240, 240, 240), rgb(240, 220, 0));
    }
    return theme_akita();
}
