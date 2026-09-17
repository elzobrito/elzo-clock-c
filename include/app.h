#ifndef ECLOCK_APP_H
#define ECLOCK_APP_H

#include "config.h"
#include "theme.h"
#include "widgets.h"

typedef struct {
    Config config;
    Theme theme;
    WidgetRuntime widgets[ECLOCK_MAX_WIDGETS];
    int widget_count;

    bool show_seconds;
    bool show_date;
    int size;
    char language[16];
    bool privacy_mode;
} App;

void app_init(App *app, const Config *cfg);
void app_free(App *app);
void app_toggle_seconds(App *app);
void app_toggle_date(App *app);
void app_grow(App *app);
void app_shrink(App *app);
void app_refresh_widgets(App *app, bool force);
bool app_tick(App *app);
void app_draw(App *app, bool full_clear);

void app_calculate_widget_widths(int total_width, int widget_count,
                                 const WidgetRuntime *widgets, int *out_widths);

#endif /* ECLOCK_APP_H */
