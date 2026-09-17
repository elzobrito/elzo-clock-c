#include "test_harness.h"
#include "clock_digits.h"
#include <string.h>

void test_zero_is_solid_blocks(void) {
    char **lines = NULL;
    int count = 0;
    int ret = clock_digits_render_char('0', 1, &lines, &count);
    TEST_ASSERT(ret == 5, "ret must be 5 rows");
    TEST_ASSERT_INT_EQ(count, 5, "count must be 5");
    TEST_ASSERT(strstr(lines[0], "█") != NULL, "line 0 must contain █");
    TEST_ASSERT(strchr(lines[0], '#') == NULL, "line 0 must not contain #");
    clock_digits_free_lines(lines, count);
}

void test_every_supported_glyph_renders_at_each_scale(void) {
    const char *chars = "0123456789:.-";
    for (size_t i = 0; i < strlen(chars); i++) {
        char c = chars[i];
        for (int scale = 1; scale <= 3; scale++) {
            char **lines = NULL;
            int count = 0;
            int ret = clock_digits_render_char(c, scale, &lines, &count);
            TEST_ASSERT(ret == 5 * scale, "ret must match 5 * scale");
            TEST_ASSERT_INT_EQ(count, 5 * scale, "count must match 5 * scale");
            clock_digits_free_lines(lines, count);
        }
    }
}

void test_unknown_glyph_renders_as_blank_space(void) {
    char **lines = NULL;
    int count = 0;
    int ret = clock_digits_render_char('x', 1, &lines, &count);
    TEST_ASSERT(ret == 5, "ret must be 5");
    for (int i = 0; i < count; i++) {
        for (size_t k = 0; k < strlen(lines[i]); k++) {
            TEST_ASSERT(lines[i][k] == ' ', "all characters must be blank spaces");
        }
    }
    clock_digits_free_lines(lines, count);
}
