#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <stdlib.h> // Required for malloc and free
#include "threadpool_manager.h"
#include "queue.h"
#include "logger.h"
#include "request_handler.h"
#include "constants.h"

thread_state_t threads[MAX_THREADS];
size_t active_threads = 0;

typedef struct
{
    int worker_id;
} worker_args_t;

void *worker_function(void *args)
{
    worker_args_t *worker_args = (worker_args_t *)args;
    int worker_id = worker_args->worker_id;
    free(args);

    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("WORKER", "Worker %d started: thread_id=%lu", worker_id, (unsigned long)thread_id);

    while (1)
    {
        LOG_DEBUG_MSG("WORKER", "Worker thread %d (%lu) waiting for work", worker_id, (unsigned long)thread_id);
        int client_socket = dequeue();

        atomic_store(&threads[worker_id].state, WORKER_BUSY);
        LOG_DEBUG_MSG("WORKER", "Worker thread %d (%lu) got client socket %d", worker_id, (unsigned long)thread_id, client_socket);
        
        handle_request(client_socket);
        
        atomic_store(&threads[worker_id].state, WORKER_IDLE);
    }
    return NULL;
}
void add_threads(size_t count)
{
    if (active_threads + count > MAX_THREADS)
    {
        LOG_ERROR_MSG("THREAD_POOL", "Cannot add more threads than the maximum allowed");
        return;
    }
    for (int i = 0; i < count; i++)
    {
        worker_args_t *args = malloc(sizeof(worker_args_t));
        if (args == NULL) {
            LOG_ERROR_MSG("THREAD_POOL", "Failed to allocate memory for worker arguments");
            continue;
        }
        args->worker_id = active_threads;

        pthread_t thread_id;
        int result = pthread_create(&thread_id, NULL, worker_function, args);
        if (result != 0)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Thread creation failed: %s", strerror(result));
            fprintf(stderr, "Thread creation failed: %s\n", strerror(result));
            free(args);
        }
        else
        {
            LOG_DEBUG_MSG("THREAD_POOL", "Created worker thread with index %zu and ID %lu", active_threads, (unsigned long)thread_id);
            pthread_detach(thread_id);
            threads[active_threads].tid = thread_id;
            atomic_store(&threads[active_threads].state, WORKER_IDLE);
            active_threads++;
        }
    }
}
void remove_threads(size_t max_threads_to_remove)
{
    size_t threads_removed = 0;
    LOG_INFO_MSG("THREAD_POOL", "Attempting to remove up to %zu threads from a pool of %zu", max_threads_to_remove, active_threads);

    // Iterate backwards from the end of the active list.
    // This is safer and prevents holes in the thread array.
    for (int i = active_threads - 1; i >= 0 && threads_removed < max_threads_to_remove; i--)
    {
        if (atomic_load(&threads[i].state) == WORKER_IDLE)
        {
            LOG_INFO_MSG("THREAD_POOL", "Removing idle thread at index %d.", i);
            pthread_cancel(threads[i].tid);
            active_threads--;
            threads_removed++;
        }
        else
        {
            // If we encounter a busy thread, we stop. We can't remove threads
            // from the middle without leaving holes or complex re-indexing.
            LOG_INFO_MSG("THREAD_POOL", "Stopping removal scan at busy thread index %d.", i);
            break;
        }
    }
    LOG_INFO_MSG("THREAD_POOL", "Removed %zu threads. New pool size: %zu", threads_removed, active_threads);
}
void init_thread_pool(size_t count)
{
    LOG_INFO_MSG("THREAD_POOL", "Initializing thread pool with %zu threads", count);
    add_threads(count);
    LOG_INFO_MSG("THREAD_POOL", "Thread pool initialization complete");
}

size_t get_active_thread_count()
{
    return active_threads;
}

size_t calculate_desired_threads(int queue_size)
{
    if (queue_size <= Q_MIN)
    {
        return MIN_THREADS;
    }
    else if (queue_size >= Q_MAX)
    {
        return MAX_THREADS_ACTIVE;
    }
    else
    {
        // Linear interpolation between the two extremes
        double ratio = (double)(queue_size - Q_MIN) / (Q_MAX - Q_MIN);
        size_t threads = MIN_THREADS + (size_t)ceil(ratio * (MAX_THREADS_ACTIVE - MIN_THREADS));
        return threads;
    }
}

void scale_thread_pool()
{
    int current_queue_size = get_queue_size();
    size_t desired_threads = calculate_desired_threads(current_queue_size);
    size_t current_threads = get_active_thread_count();

    if (desired_threads > current_threads)
    {
        size_t threads_to_add = desired_threads - current_threads;
        LOG_INFO_MSG("THREAD_POOL", "Scaling up: queue_size=%d, current_threads=%zu, desired=%zu, adding=%zu",
                     current_queue_size, current_threads, desired_threads, threads_to_add);
        add_threads(threads_to_add);
    }
    else if (desired_threads < current_threads)
    {
        size_t threads_to_remove = current_threads - desired_threads;
        LOG_INFO_MSG("THREAD_POOL", "Scale down needed: queue_size=%d, current_threads=%zu, desired=%zu, removing=%zu",
                     current_queue_size, current_threads, desired_threads, threads_to_remove);
        remove_threads(threads_to_remove);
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