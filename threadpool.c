#include "threadpool.h"

void threadpool_init(threadpool_t *pool, int num_threads)
{
    queue_t task_queue;
    queue_init(&task_queue, num_threads);

    pool->tasks = task_queue;
    pool->thread_count = num_threads;
}