#include "stats.h"

#include "log.h"

typedef struct {
    atomic_ulong accepted;
    atomic_ulong rejected;
    atomic_ulong active;
    atomic_ulong accept_errors;
} stats_counters;

static stats_counters g_stats;

void stats_inc_accepted(void)
{
    atomic_fetch_add(&g_stats.accepted, 1);
}

void stats_inc_rejected(void)
{
    atomic_fetch_add(&g_stats.rejected, 1);
}

void stats_inc_active(void)
{
    atomic_fetch_add(&g_stats.active, 1);
}

void stats_dec_active(void)
{
    atomic_fetch_sub(&g_stats.active, 1);
}

void stats_inc_accept_errors(void)
{
    atomic_fetch_add(&g_stats.accept_errors, 1);
}

unsigned long stats_accepted(void)
{
    return atomic_load(&g_stats.accepted);
}

unsigned long stats_rejected(void)
{
    return atomic_load(&g_stats.rejected);
}

unsigned long stats_active(void)
{
    return atomic_load(&g_stats.active);
}

unsigned long stats_accept_errors(void)
{
    return atomic_load(&g_stats.accept_errors);
}

void stats_log_summary(void)
{
    log_message(LOG_INFO,
                "stats: accepted=%lu rejected=%lu active=%lu accept_errors=%lu",
                stats_accepted(), stats_rejected(), stats_active(),
                stats_accept_errors());
}
