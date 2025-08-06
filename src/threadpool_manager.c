#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include "threadpool_manager.h"
#include "queue.h"
#include "logger.h"
#include "request_handler.h"
#include "constants.h"

thread_state_t threads[MAX_THREADS];
size_t active_threads = 0;
void *worker_function(void *args)
{
    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("WORKER", "Worker started: thread_id=%lu", (unsigned long)thread_id);

    while (1)
    {
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu waiting for work", (unsigned long)thread_id);
        int client_socket = dequeue();
        atomic_store(&threads[active_threads].state, WORKER_BUSY);
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu got client socket %d", (unsigned long)thread_id, client_socket);
        handle_request(client_socket);
        ;
        atomic_store(&threads[active_threads].state, WORKER_IDLE);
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
        pthread_t thread_id;
        int result = pthread_create(&thread_id, NULL, worker_function, NULL);
        if (result != 0)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Thread creation failed: %s", strerror(result));
            fprintf(stderr, "Thread creation failed: %s\n", strerror(result));
        }
        else
            LOG_DEBUG_MSG("THREAD_POOL", "Created worker thread %d with ID %lu", i, (unsigned long)thread_id);
        pthread_detach(thread_id);
        threads[active_threads].tid = thread_id;
        atomic_store(&threads[active_threads].state, WORKER_IDLE);
        active_threads++;
    }
}
void remove_threads(size_t max_threads_to_remove)
{
    LOG_INFO_MSG("THREAD_POOL", "Trying to remove %zu threads", max_threads_to_remove);
    for (int i = 0; i < MAX_THREADS && max_threads_to_remove > 0; i++)
    {
        if (atomic_load(&threads[i].state) == WORKER_IDLE)
        {
            LOG_INFO_MSG("THREAD_POOL", "Removing thread %d", i);
            pthread_cancel(threads[i].tid);
            max_threads_to_remove--;
        }
    }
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
        LOG_DEBUG_MSG("THREAD_POOL", "Scale down needed: queue_size=%d, current_threads=%zu, desired=%zu (no action taken)",
                      current_queue_size, current_threads, desired_threads);
        remove_threads(current_threads - desired_threads);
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