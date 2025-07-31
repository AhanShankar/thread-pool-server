#include "queue.h"

#define MAX_QUEUE_SIZE 100

static int queue[MAX_QUEUE_SIZE];
static int front = 0;
static int rear = 0;
static int count = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

void init_queue()
{
    front = rear = count = 0;
}

void enqueue(int client_fd)
{
    pthread_mutex_lock(&mutex);

    queue[rear] = client_fd;
    rear = (rear + 1) % MAX_QUEUE_SIZE;
    count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

int dequeue()
{
    pthread_mutex_lock(&mutex);
    while (count == 0)
    {
        pthread_cond_wait(&not_empty, &mutex);
    }
    int fd = queue[front];
    front = (front + 1) % MAX_QUEUE_SIZE;
    count--;
    pthread_mutex_unlock(&mutex);
    return fd;
}

int queue_is_empty()
{
    pthread_mutex_lock(&mutex);
    int result = (count == 0);
    pthread_mutex_unlock(&mutex);
    return result;
}
