#include <sys/types.h>
#include <stdatomic.h>

#define PORT 8080
#define MAX_MESSAGE_LENGTH 10
#define DEFAULT_THREAD_POOL_SIZE 4
#define DEFAULT_QUEUE_SIZE 10

// Thread pool scaling parameters
#define MAX_THREADS 32
#define MIN_THREADS 2
#define MAX_THREADS_ACTIVE 16
#define Q_MIN 2
#define Q_MAX 8
#define SCALING_MONITOR_INTERVAL_SECONDS 2

typedef enum
{
    WORKER_IDLE = 0,
    WORKER_BUSY = 1,
    WORKER_EXITED = 2
} worker_state_t;
typedef struct
{
    pthread_t tid;
    atomic_int state;
} thread_state_t;