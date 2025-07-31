#include "queue.h"
#include "logger.h"

#define MAX_QUEUE_SIZE 100

static int queue[MAX_QUEUE_SIZE];
static int front = 0;
static int rear = 0;
static int count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

void init_queue()
{
    pthread_mutex_lock(&mutex);
    front = rear = count = 0;
    pthread_mutex_unlock(&mutex);
    LOG_INFO_MSG("QUEUE", "Queue initialized (max_size=%d)", MAX_QUEUE_SIZE);
}

void enqueue(int client_fd)
{
    pthread_mutex_lock(&mutex);

    if (count >= MAX_QUEUE_SIZE) {
        LOG_WARN_MSG("QUEUE", "Queue full! Dropping client_fd=%d (queue_size=%d)", client_fd, count);
        pthread_mutex_unlock(&mutex);
        return;
    }

    queue[rear] = client_fd;
    rear = (rear + 1) % MAX_QUEUE_SIZE;
    count++;
    
    LOG_DEBUG_MSG("QUEUE", "Enqueued client_fd=%d, new queue size=%d", client_fd, count);
    
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

int dequeue()
{
    pthread_mutex_lock(&mutex);
    
    while (count == 0)
    {
        LOG_DEBUG_MSG("QUEUE", "Queue empty, worker waiting...");
        pthread_cond_wait(&not_empty, &mutex);
    }
    
    int fd = queue[front];
    front = (front + 1) % MAX_QUEUE_SIZE;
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
