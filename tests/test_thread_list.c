#include "test_framework.h"

#include <pthread.h>
#include <time.h>

#include "thread_list.h"

static void sleep_ms(long ms)
{
    struct timespec ts;

    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void *self_removing_worker(void *arg)
{
    (void)arg;
    thread_list_add(pthread_self());
    sleep_ms(50);
    thread_list_remove(pthread_self());
    return NULL;
}

static int test_thread_list_tracks_and_clears(void)
{
    pthread_t workers[4];

    for (int i = 0; i < 4; i++)
        TEST_ASSERT(pthread_create(&workers[i], NULL,
                                   self_removing_worker, NULL) == 0);
    int waited = 0;

    while (thread_list_count() < 4 && waited < 100) {
        sleep_ms(5);
        waited++;
    }
    TEST_ASSERT(thread_list_count() == 4);
    for (int i = 0; i < 4; i++)
        pthread_join(workers[i], NULL);
    TEST_ASSERT(thread_list_count() == 0);
    return 0;
}

static int test_thread_list_remove_unknown_is_noop(void)
{
    size_t before = thread_list_count();

    thread_list_remove(pthread_self());
    TEST_ASSERT(thread_list_count() == before);
    return 0;
}

static int test_thread_list_join_all(void)
{
    pthread_t workers[2];

    for (int i = 0; i < 2; i++)
        TEST_ASSERT(pthread_create(&workers[i], NULL,
                                   self_removing_worker, NULL) == 0);
    sleep_ms(10);
    size_t joined = thread_list_join_all();

    TEST_ASSERT(joined <= 2);
    TEST_ASSERT(thread_list_count() == 0);
    for (int i = 0; i < 2; i++)
        pthread_join(workers[i], NULL);
    return 0;
}

int main(void)
{
    RUN_TEST(test_thread_list_tracks_and_clears);
    RUN_TEST(test_thread_list_remove_unknown_is_noop);
    RUN_TEST(test_thread_list_join_all);
    TEST_REPORT();
}
