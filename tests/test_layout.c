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
