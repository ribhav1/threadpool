#include "../queue/queue.h"
#include <pthread.h>

#define POOL_RUNNING 1
#define POOL_SHUTDOWN 0

// forward declaration so type can be used in context struct
typedef struct threadpool threadpool_t;

typedef struct
{
    threadpool_t *pool;
    pthread_mutex_t *pool_lock;
    pthread_cond_t *sleep_cond;
} pthread_ctxt_t;

struct threadpool
{
    queue_t tasks;
    int thread_count;
    int state;

    pthread_t *threads; // array of active threads
    pthread_ctxt_t *thread_contexts; // array storing the active threads contexts

    pthread_mutex_t pool_lock;
    pthread_cond_t sleep_cond;
    
};

bool threadpool_init(threadpool_t *pool, int num_threads);
bool threadpool_add_task(threadpool_t *pool, void *(*func)(void *), void *args);
bool threadpool_shutdown(threadpool_t *pool);

void *threadpool_worker(void *args);