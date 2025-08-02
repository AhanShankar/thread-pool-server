#ifndef THREADPOOL_MANAGER_H
#define THREADPOOL_MANAGER_H
#include <sys/types.h>

void init_thread_pool(size_t count);
void *worker_function(void *args);

#endif