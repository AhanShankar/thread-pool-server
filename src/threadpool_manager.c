#include "threadpool_manager.h"
#include "queue.h"
#include "logger.h"
#include "request_handler.h"
#include <pthread.h>
#include <string.h>
#include <stdio.h>

void *worker_function(void *args)
{
    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("WORKER", "Worker started: thread_id=%lu", (unsigned long)thread_id);

    while (1)
    {
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu waiting for work", (unsigned long)thread_id);
        int client_socket = dequeue();
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu got client socket %d", (unsigned long)thread_id, client_socket);
        handle_request(client_socket);
    }
    return NULL;
}

void init_thread_pool(size_t count)
{
    LOG_INFO_MSG("THREAD_POOL", "Initializing thread pool with %zu threads", count);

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
        {
            LOG_DEBUG_MSG("THREAD_POOL", "Created worker thread %d with ID %lu", i, (unsigned long)thread_id);
        }
        pthread_detach(thread_id);
    }

    LOG_INFO_MSG("THREAD_POOL", "Thread pool initialization complete");
} 