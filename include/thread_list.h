#ifndef THREAD_LIST_H
#define THREAD_LIST_H

#include <pthread.h>
#include <stddef.h>

void thread_list_add(pthread_t tid);
void thread_list_remove(pthread_t tid);
size_t thread_list_count(void);
size_t thread_list_join_all(void);

#endif
