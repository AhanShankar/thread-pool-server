#ifndef CLIENT_QUEUE_H
#define CLIENT_QUEUE_H

#include <pthread.h>

// Global synchronization primitives
extern pthread_mutex_t mutex;
extern pthread_cond_t not_empty;

void init_queue(size_t max_size);
void enqueue(int client_fd);
int dequeue();
int queue_is_empty();
int get_queue_size();

#endif
