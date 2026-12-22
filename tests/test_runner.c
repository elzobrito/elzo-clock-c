#include "test_harness.h"

int g_tests_run = 0;
int g_tests_passed = 0;
int g_tests_failed = 0;

/* Declared in test_clock_digits.c */
void test_zero_is_solid_blocks(void);
void test_every_supported_glyph_renders_at_each_scale(void);
void test_unknown_glyph_renders_as_blank_space(void);

/* Declared in test_sanitize.c */
void test_strips_ansi_and_c0(void);
void test_redacts_google_and_github_tokens(void);
void test_redacts_pem(void);
void test_privacy_mode_agenda_masking(void);

/* Declared in test_config.c */
void test_parses_valid_config(void);
void test_restricted_perms(void);
void test_sky_city(void);
void test_cli_options_parse_and_validate(void);
void test_resolve_esaa_path(void);
void test_config_save_esaa_path(void);
void test_app_prompt_interaction(void);
void test_resolve_conversation_path(void);
void test_config_save_conversation_path(void);
void test_cli_options_conv_path(void);
void test_app_prompt_conversation_interaction(void);
void test_terminal_escape_sequences_not_esc(void);
void test_widget_runtime_free_fast_cleanup(void);

/* Declared in test_layout.c */
void test_esaa_gets_half_width_without_changing_order(void);
void test_widgets_without_esaa_keep_equal_widths(void);
void test_display_width_and_clipping(void);
void test_clock_fits_terminal(void);
void test_prompt_utf8_backspace(void);
void test_private_agenda_text(void);
void test_terminal_frame_diff(void);
void test_sky_cycle(void);
void test_sky_path(void);
void test_sun_times(void);
void test_sky_transitions(void);
void test_moon_phase(void);
void test_moon_shape(void);
void test_clouds_and_meteors(void);
void test_read_sky(void);
void test_frame_rate(void);
void test_visitors(void);
void test_save_panels(void);
void test_toggle_panels(void);
void test_visitor_sides(void);
void test_rocket_launch(void);
void test_visitor_seasons(void);
void test_visitor_calendar(void);
void test_rest_mode(void);
void test_rest_variety(void);
void test_punctual_visitors(void);
void test_narrow_visits(void);
void test_birthdays(void);

int main(void) {
    printf("========================================\n");
    printf("  elzo-clock-c: Executando suite de testes\n");
    printf("========================================\n\n");

    /* Clock digits */
    RUN_TEST(test_zero_is_solid_blocks);
    RUN_TEST(test_every_supported_glyph_renders_at_each_scale);
    RUN_TEST(test_unknown_glyph_renders_as_blank_space);

    /* Sanitize */
    RUN_TEST(test_strips_ansi_and_c0);
    RUN_TEST(test_redacts_google_and_github_tokens);
    RUN_TEST(test_redacts_pem);
    RUN_TEST(test_privacy_mode_agenda_masking);

    /* Config */
    RUN_TEST(test_parses_valid_config);
    RUN_TEST(test_restricted_perms);
    RUN_TEST(test_sky_city);
    RUN_TEST(test_cli_options_parse_and_validate);
    RUN_TEST(test_resolve_esaa_path);
    RUN_TEST(test_config_save_esaa_path);
    RUN_TEST(test_app_prompt_interaction);
    RUN_TEST(test_resolve_conversation_path);
    RUN_TEST(test_config_save_conversation_path);
    RUN_TEST(test_cli_options_conv_path);
    RUN_TEST(test_app_prompt_conversation_interaction);
    RUN_TEST(test_terminal_escape_sequences_not_esc);
    RUN_TEST(test_widget_runtime_free_fast_cleanup);

    /* Layout */
    RUN_TEST(test_sky_cycle);
    RUN_TEST(test_sky_path);
    RUN_TEST(test_sun_times);
    RUN_TEST(test_sky_transitions);
    RUN_TEST(test_moon_phase);
    RUN_TEST(test_moon_shape);
    RUN_TEST(test_clouds_and_meteors);
    RUN_TEST(test_read_sky);
    RUN_TEST(test_frame_rate);
    RUN_TEST(test_visitors);
    RUN_TEST(test_save_panels);
    RUN_TEST(test_toggle_panels);
    RUN_TEST(test_visitor_sides);
    RUN_TEST(test_rocket_launch);
    RUN_TEST(test_visitor_seasons);
    RUN_TEST(test_visitor_calendar);
    RUN_TEST(test_rest_mode);
    RUN_TEST(test_rest_variety);
    RUN_TEST(test_punctual_visitors);
    RUN_TEST(test_narrow_visits);
    RUN_TEST(test_birthdays);
    RUN_TEST(test_terminal_frame_diff);
    RUN_TEST(test_private_agenda_text);
    RUN_TEST(test_prompt_utf8_backspace);
    RUN_TEST(test_clock_fits_terminal);
    RUN_TEST(test_display_width_and_clipping);
    RUN_TEST(test_esaa_gets_half_width_without_changing_order);
    RUN_TEST(test_widgets_without_esaa_keep_equal_widths);

    printf("\n========================================\n");
    printf("Resultado: %d executados, %d passaram, %d falharam\n",
           g_tests_run, g_tests_passed, g_tests_failed);
    printf("========================================\n");

    return (g_tests_failed == 0) ? 0 : 1;
}
