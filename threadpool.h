#include "queue.h"

typedef struct
{
    queue_t tasks;
    int thread_count;

} threadpool_t;

void threadpool_init(threadpool_t *pool, int num_threads);