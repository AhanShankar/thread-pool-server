#include "queue.h"
#include "logger.h"
#include <stdlib.h>
#include <unistd.h>

static int *queue = NULL;
static size_t max_queue_size = 0;
static int front = 0;
static int rear = 0;
static int count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

void init_queue(size_t max_size)
{
    pthread_mutex_lock(&mutex);
    
    if (queue != NULL)
    {
        free(queue);
    }
    
    max_queue_size = max_size;
    queue = malloc(max_queue_size * sizeof(int));
    if (queue == NULL)
    {
        pthread_mutex_unlock(&mutex);
        LOG_ERROR_MSG("QUEUE", "Failed to allocate memory for queue of size %zu", max_size);
        exit(1);
    }
    
    front = rear = count = 0;
    pthread_mutex_unlock(&mutex);
    LOG_INFO_MSG("QUEUE", "Queue initialized (max_size=%zu)", max_queue_size);
}

void enqueue(int client_fd)
{
    pthread_mutex_lock(&mutex);

    if (count >= max_queue_size)
    {
        LOG_WARN_MSG("QUEUE", "Queue full! Dropping client_fd=%d (queue_size=%d)", client_fd, count);
        pthread_mutex_unlock(&mutex);
        close(client_fd);
        return;
    }

    queue[rear] = client_fd;
    rear = (rear + 1) % max_queue_size;
    count++;
    
    LOG_DEBUG_MSG("QUEUE", "Enqueued client_fd=%d, new queue size=%d", client_fd, count);
    
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

// Cleanup handler to unlock the mutex
void mutex_cleanup_handler(void *arg)
{
    pthread_mutex_t *mutex = (pthread_mutex_t *)arg;
    LOG_DEBUG_MSG("CLEANUP", "Thread canceled, unlocking mutex.");
    pthread_mutex_unlock(mutex);
}

int dequeue()
{
    pthread_mutex_lock(&mutex);

    pthread_cleanup_push(mutex_cleanup_handler, &mutex);

    while (count == 0)
    {
        LOG_DEBUG_MSG("QUEUE", "Queue empty, worker waiting...");
        pthread_cond_wait(&not_empty, &mutex);
    }
    pthread_cleanup_pop(0);

    int fd = queue[front];
    front = (front + 1) % max_queue_size;
    count--;

    LOG_DEBUG_MSG("QUEUE", "Dequeued client_fd=%d, remaining queue size=%d", fd, count);

    pthread_mutex_unlock(&mutex);
    return fd;
}

int queue_is_empty()
{
    pthread_mutex_lock(&mutex);
    int result = (count == 0);
    int current_count = count;
    pthread_mutex_unlock(&mutex);
    
    LOG_DEBUG_MSG("QUEUE", "Queue empty check: %s (current_size=%d)", 
                  result ? "true" : "false", current_count);
    return result;
}

int get_queue_size()
{
    pthread_mutex_lock(&mutex);
    int current_count = count;
    pthread_mutex_unlock(&mutex);
    return current_count;
}
