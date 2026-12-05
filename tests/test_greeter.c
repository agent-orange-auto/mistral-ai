#include "test_framework.h"

#include "greeter.h"

int test_count;
int test_failures;

static int test_greet_default(void)
{
    TEST_ASSERT_STR_EQ("Hello, world!", greet(NULL));
    TEST_ASSERT_STR_EQ("Hello, world!", greet(""));
    return 0;
}

static int test_greet_name(void)
{
    TEST_ASSERT_STR_EQ("Hello, Mistral!", greet("Mistral"));
    return 0;
}

int main(void)
{
    RUN_TEST(test_greet_default);
    RUN_TEST(test_greet_name);
    TEST_REPORT();
}
