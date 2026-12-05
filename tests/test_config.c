#include "test_framework.h"

#include <stdio.h>
#include <string.h>

#include "config.h"

static int test_config_sections(void)
{
    static const char text[] =
        "# comment\n"
        "; comment\n"
        "\n"
        "[server]\n"
        "port = 8080\n"
        "\n"
        "[network]\n"
        "timeout = 5\n"
        "  host  =  localhost  \n";

    config cfg;
    config_error err;
    TEST_ASSERT(config_parse_string(&cfg, text, &err) == 0);
    TEST_ASSERT_STR_EQ("8080", config_get(&cfg, "server.port"));
    TEST_ASSERT_STR_EQ("5", config_get(&cfg, "network.timeout"));
    TEST_ASSERT_STR_EQ("localhost", config_get(&cfg, "network.host"));
    TEST_ASSERT(config_get(&cfg, "missing.key") == NULL);
    return 0;
}

static int test_config_bare_keys(void)
{
    config cfg;
    config_error err;
    TEST_ASSERT(config_parse_string(&cfg, "port=9000\n", &err) == 0);
    TEST_ASSERT_STR_EQ("9000", config_get(&cfg, "port"));
    return 0;
}

static int test_config_rejects_malformed_line(void)
{
    config cfg;
    config_error err;
    TEST_ASSERT(config_parse_string(&cfg, "port=1\nno equals sign here\n",
                                    &err) != 0);
    TEST_ASSERT(err.line == 2);
    return 0;
}

static int test_config_rejects_duplicate_key(void)
{
    config cfg;
    config_error err;
    TEST_ASSERT(config_parse_string(&cfg,
                                    "[server]\nport = 1\nport = 2\n",
                                    &err) != 0);
    TEST_ASSERT(err.line == 3);
    return 0;
}

static int test_config_rejects_line_too_long(void)
{
    config cfg;
    config_error err;
    char text[CONFIG_MAX_LINE + 64];

    strcpy(text, "key = ");
    for (size_t i = 6; i < sizeof(text) - 1; i++)
        text[i] = 'a';
    text[sizeof(text) - 1] = '\0';
    TEST_ASSERT(config_parse_string(&cfg, text, &err) != 0);
    return 0;
}

static int test_config_rejects_value_too_long(void)
{
    config cfg;
    config_error err;
    char text[256];

    strcpy(text, "key = ");
    for (size_t i = 6; i < sizeof(text) - 1; i++)
        text[i] = 'a';
    text[sizeof(text) - 1] = '\0';
    TEST_ASSERT(strlen(text) < CONFIG_MAX_LINE);
    TEST_ASSERT(config_parse_string(&cfg, text, &err) != 0);
    return 0;
}

static int test_config_rejects_unterminated_section(void)
{
    config cfg;
    config_error err;
    TEST_ASSERT(config_parse_string(&cfg, "[server\nport = 1\n", &err) != 0);
    TEST_ASSERT(err.line == 1);
    return 0;
}

static int test_config_rejects_too_many_entries(void)
{
    config cfg;
    config_error err;
    char text[2048];

    text[0] = '\0';
    for (int i = 0; i < CONFIG_MAX_ENTRIES + 1; i++)
        snprintf(text + strlen(text), sizeof(text) - strlen(text),
                 "key%d = %d\n", i, i);
    TEST_ASSERT(config_parse_string(&cfg, text, &err) != 0);
    TEST_ASSERT(err.line == CONFIG_MAX_ENTRIES + 1);
    return 0;
}

static int test_config_rejects_file_too_large(void)
{
    config cfg;
    config_error err;
    const char *path = "/tmp/config_test_toobig.ini";
    FILE *fp = fopen(path, "w");

    TEST_ASSERT(fp != NULL);
    for (int i = 0; i < CONFIG_MAX_SIZE / 64 + 2; i++)
        fputs("0123456789012345678901234567890123456789012345678901234567890123\n",
              fp);
    fclose(fp);
    TEST_ASSERT(config_load(&cfg, path, &err) != 0);
    TEST_ASSERT(err.line == 0);
    remove(path);
    return 0;
}

int main(void)
{
    RUN_TEST(test_config_sections);
    RUN_TEST(test_config_bare_keys);
    RUN_TEST(test_config_rejects_malformed_line);
    RUN_TEST(test_config_rejects_duplicate_key);
    RUN_TEST(test_config_rejects_line_too_long);
    RUN_TEST(test_config_rejects_value_too_long);
    RUN_TEST(test_config_rejects_unterminated_section);
    RUN_TEST(test_config_rejects_too_many_entries);
    RUN_TEST(test_config_rejects_file_too_large);
    TEST_REPORT();
}
