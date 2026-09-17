#include "test_harness.h"
#include "config.h"
#include "app.h"
#include "terminal.h"
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

void test_parses_valid_config(void) {
    Config cfg;
    int ret = config_load(&cfg, "/home/elzobrito/desenvolvimento/elzo-clock/config.example.toml");
    TEST_ASSERT(ret == 0, "must parse config.example.toml");
    TEST_ASSERT(cfg.clock.show_date == true, "show_date must be true");
    TEST_ASSERT(cfg.clock.show_seconds == true, "show_seconds must be true");
    TEST_ASSERT_INT_EQ(cfg.clock.size, 2, "size must be 2");
    TEST_ASSERT_STR_EQ(cfg.clock.color, "akita", "color must be akita");
    TEST_ASSERT(cfg.widget_count == 3, "widget_count must be 3");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].title, "ESAA", "widget 0 title must be ESAA");
    config_free(&cfg);
}

void test_restricted_perms(void) {
    char test_path[] = "/tmp/elzo_test_config_perms/config.toml";
    unlink(test_path);
    rmdir("/tmp/elzo_test_config_perms");

    int ret = config_create_default_file(test_path);
    TEST_ASSERT(ret == 0, "create default file must succeed");

    struct stat st;
    stat(test_path, &st);
    TEST_ASSERT((st.st_mode & 0777) == 0600, "file mode must be 0600");

    stat("/tmp/elzo_test_config_perms", &st);
    TEST_ASSERT((st.st_mode & 0777) == 0700, "dir mode must be 0700");

    unlink(test_path);
    rmdir("/tmp/elzo_test_config_perms");
}

void test_cli_options_parse_and_validate(void) {
    CliOptions opts;
    char err[256];

    char *argv_help[] = {"eclock", "--help"};
    int r1 = cli_parse(2, argv_help, &opts, err, sizeof(err));
    TEST_ASSERT(r1 == 0, "cli_parse --help must succeed");
    TEST_ASSERT(opts.show_help, "show_help must be true");

    char *argv_unknown[] = {"eclock", "--invalid"};
    int r2 = cli_parse(2, argv_unknown, &opts, err, sizeof(err));
    TEST_ASSERT(r2 != 0, "cli_parse unknown must fail");

    char *argv_missing_path[] = {"eclock", "--path"};
    int r3 = cli_parse(2, argv_missing_path, &opts, err, sizeof(err));
    TEST_ASSERT(r3 != 0, "cli_parse missing path value must fail");

    char *argv_valid_path[] = {"eclock", "--path", "/home/elzobrito/desenvolvimento/elzo-clock-c"};
    int r4 = cli_parse(3, argv_valid_path, &opts, err, sizeof(err));
    TEST_ASSERT(r4 == 0, "cli_parse valid esaa path must succeed");
    TEST_ASSERT(opts.has_esaa_root, "has_esaa_root must be true");
    TEST_ASSERT(strstr(opts.esaa_root, "elzo-clock-c") != NULL, "esaa_root must contain path");
}

void test_resolve_esaa_path(void) {
    char out[1024];
    char err[256];

    int r0 = resolve_esaa_path(NULL, out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r0 != 0, "resolve_esaa_path NULL must fail");

    int r1 = resolve_esaa_path("", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r1 != 0, "resolve_esaa_path empty must fail");

    int r2 = resolve_esaa_path("/path/that/does/not/exist_12345", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r2 != 0, "resolve_esaa_path non-existent must fail");

    int r3 = resolve_esaa_path("/tmp", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r3 != 0, "resolve_esaa_path /tmp without .roadmap must fail");

    int r4 = resolve_esaa_path("/home/elzobrito/desenvolvimento/elzo-clock-c", out, sizeof(out), err, sizeof(err));
    TEST_ASSERT(r4 == 0, "resolve_esaa_path valid workspace must succeed");
    TEST_ASSERT(strstr(out, "elzo-clock-c") != NULL, "out must contain canonical path");
}

void test_config_save_esaa_path(void) {
    char test_cfg[] = "/tmp/elzo_test_save_cfg.toml";
    unlink(test_cfg);

    int ret = config_create_default_file(test_cfg);
    TEST_ASSERT(ret == 0, "create default file must succeed");

    const char *new_ws = "/home/elzobrito/desenvolvimento/elzo-clock-c";
    int r_save = config_save_esaa_path(test_cfg, new_ws);
    TEST_ASSERT(r_save == 0, "config_save_esaa_path must succeed");

    struct stat st;
    stat(test_cfg, &st);
    TEST_ASSERT((st.st_mode & 0777) == 0600, "file mode must remain 0600");

    Config cfg;
    int r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed on modified file");
    TEST_ASSERT(cfg.widget_count >= 1, "must have at least 1 widget");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].title, "ESAA", "widget 0 title must be ESAA");
    TEST_ASSERT_INT_EQ(cfg.widgets[0].argc, 2, "widget 0 argc must be 2");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[0], "eclock-esaa", "argv[0] must be eclock-esaa");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[1], new_ws, "argv[1] must match new path");
    config_free(&cfg);

    const char *another_ws = "/home/elzobrito/desenvolvimento/elzo-clock";
    r_save = config_save_esaa_path(test_cfg, another_ws);
    TEST_ASSERT(r_save == 0, "config_save_esaa_path 2nd update must succeed");

    r_load = config_load(&cfg, test_cfg);
    TEST_ASSERT(r_load == 0, "config_load must succeed");
    TEST_ASSERT_INT_EQ(cfg.widgets[0].argc, 2, "widget 0 argc must be 2");
    TEST_ASSERT_STR_EQ(cfg.widgets[0].argv[1], another_ws, "argv[1] must match second path");
    config_free(&cfg);

    unlink(test_cfg);
}

void test_app_prompt_interaction(void) {
    char test_cfg[] = "/tmp/elzo_test_prompt_cfg.toml";
    unlink(test_cfg);
    config_create_default_file(test_cfg);

    Config cfg;
    config_load(&cfg, test_cfg);

    App app;
    app_init(&app, &cfg);

    TEST_ASSERT(!app.prompt_active, "prompt initially inactive");

    /* Start prompt */
    app_prompt_start(&app);
    TEST_ASSERT(app.prompt_active, "prompt active after app_prompt_start");

    /* Cancel with ESC */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    TEST_ASSERT(!app.prompt_active, "prompt canceled after ESC");

    /* Start prompt again and type an invalid path */
    app_prompt_start(&app);
    const char *invalid = "/tmp/non_existent_folder_abc";
    for (size_t i = 0; i < strlen(invalid); i++) {
        app_prompt_handle_key(&app, invalid[i]);
    }
    TEST_ASSERT_STR_EQ(app.prompt_input, invalid, "input buffer matches typed string");

    /* Test backspace */
    app_prompt_handle_key(&app, 127);
    TEST_ASSERT_INT_EQ(strlen(app.prompt_input), strlen(invalid) - 1, "backspace removed 1 char");

    /* Submit invalid path with Enter */
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(app.prompt_active, "prompt still active on error");
    TEST_ASSERT(app.prompt_status_is_error, "status is error");
    TEST_ASSERT(strstr(app.prompt_status, "Erro:") != NULL, "status contains error message");

    /* Clear and type valid workspace path */
    app_prompt_handle_key(&app, ECLOCK_KEY_ESC);
    app_prompt_start(&app);

    const char *valid = "/home/elzobrito/desenvolvimento/elzo-clock-c";
    for (size_t i = 0; i < strlen(valid); i++) {
        app_prompt_handle_key(&app, valid[i]);
    }
    /* Submit valid path */
    app_prompt_handle_key(&app, '\n');
    TEST_ASSERT(!app.prompt_active, "prompt deactivated on success");
    TEST_ASSERT(!app.prompt_status_is_error, "status is success");
    TEST_ASSERT(strstr(app.prompt_status, "Workspace salvo") != NULL, "status confirms save");

    /* Check runtime widget was updated */
    TEST_ASSERT_INT_EQ(app.widgets[0].argc, 2, "runtime widget argc is 2");
    TEST_ASSERT_STR_EQ(app.widgets[0].argv[1], valid, "runtime widget argv[1] is valid workspace");

    /* Check config file on disk was also updated */
    Config verify_cfg;
    config_load(&verify_cfg, test_cfg);
    TEST_ASSERT_INT_EQ(verify_cfg.widgets[0].argc, 2, "disk config widget argc is 2");
    TEST_ASSERT_STR_EQ(verify_cfg.widgets[0].argv[1], valid, "disk config widget argv[1] is valid workspace");
    config_free(&verify_cfg);

    app_free(&app);
    config_free(&cfg);
    unlink(test_cfg);
}
