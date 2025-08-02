#ifndef THREADPOOL_MANAGER_H
#define THREADPOOL_MANAGER_H
#include <sys/types.h>

void init_thread_pool(size_t count);
void *worker_function(void *args);
void add_threads(size_t count);
size_t calculate_desired_threads(int queue_size);
void scale_thread_pool();
void start_scaling_monitor();
size_t get_active_thread_count();

#endif