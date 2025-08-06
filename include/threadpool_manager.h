#ifndef THREADPOOL_MANAGER_H
#define THREADPOOL_MANAGER_H

#include <sys/types.h>
#include <pthread.h>
#include <stdatomic.h>

typedef struct
{
    pthread_t tid;
    atomic_int state;
} thread_state_t;

// Node for the linked list of threads
typedef struct thread_node
{
    thread_state_t thread_data;
    struct thread_node *next;
} thread_node_t;

void init_thread_pool(size_t count);
void *worker_function(void *args);
void add_threads(size_t count);
void remove_threads(size_t max_threads_to_remove);
void scale_thread_pool();
void start_scaling_monitor();
size_t get_active_thread_count();

#endif