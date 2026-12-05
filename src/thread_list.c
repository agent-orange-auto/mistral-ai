#include "thread_list.h"

#include <stdlib.h>

typedef struct thread_node {
    pthread_t tid;
    struct thread_node *next;
} thread_node;

static thread_node *g_head;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_empty_cond = PTHREAD_COND_INITIALIZER;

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
    if (g_head == NULL)
        pthread_cond_broadcast(&g_empty_cond);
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

void thread_list_wait_empty(void)
{
    pthread_mutex_lock(&g_lock);
    while (g_head != NULL)
        pthread_cond_wait(&g_empty_cond, &g_lock);
    pthread_mutex_unlock(&g_lock);
}
