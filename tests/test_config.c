#include "test_harness.h"
#include "config.h"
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
