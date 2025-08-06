#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <stdlib.h>
#include "threadpool_manager.h"
#include "queue.h"
#include "logger.h"
#include "request_handler.h"
#include "constants.h"

static thread_node_t *thread_pool_head = NULL;
static pthread_mutex_t pool_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct
{
    thread_node_t *node;
} worker_args_t;

void *worker_function(void *args)
{
    worker_args_t *worker_args = (worker_args_t *)args;
    thread_node_t *node = worker_args->node;
    free(args);

    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("WORKER", "Worker started: thread_id=%lu", (unsigned long)thread_id);

    while (1)
    {
        int client_socket = dequeue();

        atomic_store(&node->thread_data.state, WORKER_BUSY);
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu got client socket %d", (unsigned long)thread_id, client_socket);
        handle_request(client_socket);
        atomic_store(&node->thread_data.state, WORKER_IDLE);
    }
    return NULL;
}

void add_threads(size_t count)
{
    pthread_mutex_lock(&pool_mutex);

    size_t current_count = get_active_thread_count();
    if (current_count + count > MAX_THREADS_ACTIVE)
    {
        count = MAX_THREADS_ACTIVE - current_count;
        LOG_WARN_MSG("THREAD_POOL", "Thread creation capped at %zu to not exceed MAX_THREADS_ACTIVE", count);
    }

    for (int i = 0; i < count; i++)
    {
        thread_node_t *new_node = malloc(sizeof(thread_node_t));
        if (!new_node)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Failed to allocate memory for new thread node");
            continue;
        }

        worker_args_t *args = malloc(sizeof(worker_args_t));
        if (!args)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Failed to allocate memory for worker args");
            free(new_node);
            continue;
        }
        args->node = new_node;

        int result = pthread_create(&new_node->thread_data.tid, NULL, worker_function, args);
        if (result != 0)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Thread creation failed: %s", strerror(result));
            free(new_node);
            free(args);
            continue;
        }

        pthread_detach(new_node->thread_data.tid);
        atomic_store(&new_node->thread_data.state, WORKER_IDLE);
        new_node->next = thread_pool_head;
        thread_pool_head = new_node;

        LOG_DEBUG_MSG("THREAD_POOL", "Created and added new worker thread. Total threads: %zu", get_active_thread_count());
    }
    pthread_mutex_unlock(&pool_mutex);
}

void remove_threads(size_t max_threads_to_remove)
{
    pthread_mutex_lock(&pool_mutex);

    thread_node_t *current = thread_pool_head;
    thread_node_t *prev = NULL;
    size_t removed_count = 0;

    while (current != NULL && removed_count < max_threads_to_remove)
    {
        if (atomic_load(&current->thread_data.state) == WORKER_IDLE)
        {
            pthread_cancel(current->thread_data.tid);

            thread_node_t *node_to_remove = current;
            if (prev == NULL)
            {
                thread_pool_head = current->next;
            }
            else
            {
                prev->next = current->next;
            }
            current = current->next;
            free(node_to_remove);
            removed_count++;
        }
        else
        {
            prev = current;
            current = current->next;
        }
    }

    if (removed_count > 0)
    {
        LOG_INFO_MSG("THREAD_POOL", "Removed %zu idle threads. New pool size: %zu", removed_count, get_active_thread_count());
    }

    pthread_mutex_unlock(&pool_mutex);
}

size_t get_active_thread_count()
{
    size_t count = 0;
    thread_node_t *current = thread_pool_head;
    while (current != NULL)
    {
        count++;
        current = current->next;
    }
    return count;
}

void init_thread_pool(size_t count)
{
    LOG_INFO_MSG("THREAD_POOL", "Initializing thread pool with %zu threads", count);
    add_threads(count);
    LOG_INFO_MSG("THREAD_POOL", "Thread pool initialization complete");
}

void scale_thread_pool()
{
    int current_queue_size = get_queue_size();
    size_t current_threads = get_active_thread_count();

    if (current_queue_size > 0 && current_threads < MAX_THREADS_ACTIVE)
    {
        LOG_INFO_MSG("THREAD_POOL", "Queue has work (size=%d). Scaling up to %zu threads.", current_queue_size, current_threads + 1);
        add_threads(current_queue_size);
    }
    else if (current_queue_size == 0 && current_threads > MIN_THREADS)
    {
        LOG_INFO_MSG("THREAD_POOL", "Queue is empty. Removing all excess threads.");
        remove_threads(current_threads - MIN_THREADS);
    }
    else
    {
        LOG_DEBUG_MSG("THREAD_POOL", "Thread pool optimal: queue_size=%d, threads=%zu",
                      current_queue_size, current_threads);
    }
}

void *scaling_monitor_function(void *args)
{
    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("SCALING_MONITOR", "Scaling monitor started: thread_id=%lu", (unsigned long)thread_id);

    while (1)
    {
        sleep(SCALING_MONITOR_INTERVAL_SECONDS);
        scale_thread_pool();
    }
    return NULL;
}

void start_scaling_monitor()
{
    pthread_t monitor_thread;
    int result = pthread_create(&monitor_thread, NULL, scaling_monitor_function, NULL);
    if (result != 0)
    {
        LOG_ERROR_MSG("SCALING_MONITOR", "Failed to create scaling monitor thread: %s", strerror(result));
        fprintf(stderr, "Failed to create scaling monitor thread: %s\n", strerror(result));
    }
    else
    {
        LOG_INFO_MSG("SCALING_MONITOR", "Scaling monitor thread started");
        pthread_detach(monitor_thread);
    }
}