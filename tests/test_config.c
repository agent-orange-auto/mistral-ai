#include "test_framework.h"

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
    TEST_ASSERT(config_parse_string(&cfg, text) == 0);
    TEST_ASSERT_STR_EQ("8080", config_get(&cfg, "server.port"));
    TEST_ASSERT_STR_EQ("5", config_get(&cfg, "network.timeout"));
    TEST_ASSERT_STR_EQ("localhost", config_get(&cfg, "network.host"));
    TEST_ASSERT(config_get(&cfg, "missing.key") == NULL);
    return 0;
}

static int test_config_bare_keys(void)
{
    config cfg;
    TEST_ASSERT(config_parse_string(&cfg, "port=9000\n") == 0);
    TEST_ASSERT_STR_EQ("9000", config_get(&cfg, "port"));
    return 0;
}

static int test_config_skips_malformed(void)
{
    config cfg;
    TEST_ASSERT(config_parse_string(&cfg, "no equals sign here\nport=1\n") == 0);
    TEST_ASSERT_STR_EQ("1", config_get(&cfg, "port"));
    return 0;
}

int main(void)
{
    RUN_TEST(test_config_sections);
    RUN_TEST(test_config_bare_keys);
    RUN_TEST(test_config_skips_malformed);
    TEST_REPORT();
}
