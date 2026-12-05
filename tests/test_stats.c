#include "test_framework.h"

#include "stats.h"

static int test_stats_counters(void)
{
    unsigned long a0 = stats_accepted();

    stats_inc_accepted();
    stats_inc_accepted();
    stats_inc_rejected();
    stats_inc_accept_errors();
    TEST_ASSERT(stats_accepted() == a0 + 2);
    TEST_ASSERT(stats_rejected() >= 1);
    TEST_ASSERT(stats_accept_errors() >= 1);
    return 0;
}

static int test_stats_active_round_trip(void)
{
    unsigned long before = stats_active();

    stats_inc_active();
    stats_inc_active();
    TEST_ASSERT(stats_active() == before + 2);
    stats_dec_active();
    stats_dec_active();
    TEST_ASSERT(stats_active() == before);
    return 0;
}

int main(void)
{
    RUN_TEST(test_stats_counters);
    RUN_TEST(test_stats_active_round_trip);
    stats_log_summary();
    TEST_REPORT();
}
