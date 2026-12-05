#include "thread_list.h"

#include <stdlib.h>

typedef struct thread_node {
    pthread_t tid;
    struct thread_node *next;
} thread_node;

static thread_node *g_head;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

void thread_list_add(pthread_t tid)
{
    thread_node *node = malloc(sizeof(*node));

    if (!node)
        return;
    node->tid = tid;
    pthread_mutex_lock(&g_lock);
    node->next = g_head;
    g_head = node;
    pthread_mutex_unlock(&g_lock);
}

void thread_list_remove(pthread_t tid)
{
    pthread_mutex_lock(&g_lock);
    thread_node **p = &g_head;

    while (*p) {
        if (pthread_equal((*p)->tid, tid)) {
            thread_node *dead = *p;

            *p = dead->next;
            free(dead);
            break;
        }
        p = &(*p)->next;
    }
    pthread_mutex_unlock(&g_lock);
}

size_t thread_list_count(void)
{
    pthread_mutex_lock(&g_lock);
    size_t n = 0;

    for (thread_node *p = g_head; p; p = p->next)
        n++;
    pthread_mutex_unlock(&g_lock);
    return n;
}

size_t thread_list_join_all(void)
{
    pthread_mutex_lock(&g_lock);
    size_t n = 0;

    for (thread_node *p = g_head; p; p = p->next)
        n++;
    pthread_t *tids = NULL;

    if (n > 0) {
        tids = malloc(n * sizeof(*tids));
        if (tids) {
            size_t i = 0;

            while (g_head) {
                thread_node *dead = g_head;

                if (i < n)
                    tids[i++] = dead->tid;
                g_head = dead->next;
                free(dead);
            }
        }
    }
    pthread_mutex_unlock(&g_lock);
    if (!tids)
        return 0;
    size_t joined = 0;

    for (size_t i = 0; i < n; i++) {
        if (pthread_join(tids[i], NULL) == 0)
            joined++;
    }
    free(tids);
    return joined;
}
