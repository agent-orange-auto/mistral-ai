#include "test_framework.h"

#include <string.h>

#include "log.h"

static int test_sanitize_escapes_control_characters(void)
{
    char dst[64];

    log_sanitize(dst, sizeof(dst), "line1\nline2\rtab\there\x01\x7f");
    TEST_ASSERT_STR_EQ("line1\\nline2\\rtab\\there\\x01\\x7f", dst);
    return 0;
}

static int test_sanitize_keeps_printable_text(void)
{
    char dst[64];

    log_sanitize(dst, sizeof(dst), "safe text 123 !?");
    TEST_ASSERT_STR_EQ("safe text 123 !?", dst);
    return 0;
}

static int test_sanitize_truncates_safely(void)
{
    char dst[8];

    log_sanitize(dst, sizeof(dst), "abcdefghij\nklmnop");
    TEST_ASSERT(strlen(dst) <= 7);
    TEST_ASSERT(strncmp(dst, "abcdefg", 7) == 0);
    return 0;
}

static int test_sanitize_handles_null_and_empty(void)
{
    char dst[8];

    TEST_ASSERT_STR_EQ("", log_sanitize(dst, sizeof(dst), NULL));
    TEST_ASSERT_STR_EQ("", log_sanitize(dst, sizeof(dst), ""));
    return 0;
}

static int test_level_from_string(void)
{
    TEST_ASSERT(log_level_from_string("info") == LOG_INFO);
    TEST_ASSERT(log_level_from_string("warn") == LOG_WARN);
    TEST_ASSERT(log_level_from_string("error") == LOG_ERROR);
    TEST_ASSERT(log_level_from_string("bogus") == LOG_INFO);
    return 0;
}

int main(void)
{
    RUN_TEST(test_sanitize_escapes_control_characters);
    RUN_TEST(test_sanitize_keeps_printable_text);
    RUN_TEST(test_sanitize_truncates_safely);
    RUN_TEST(test_sanitize_handles_null_and_empty);
    RUN_TEST(test_level_from_string);
    TEST_REPORT();
}
