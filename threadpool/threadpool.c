#include "threadpool.h"

bool threadpool_init(threadpool_t *pool, int num_threads)
{
    if (pool == NULL || num_threads <= 0)
    {
        return false;
    }

    queue_t task_queue;
    if (!queue_init(&task_queue, num_threads))
    {
        return false;
    }

    pool->tasks = task_queue;
    pool->thread_count = num_threads;
    pool->state = POOL_RUNNING;

    pool->threads = malloc(num_threads * sizeof(pthread_t));
    pool->thread_contexts = malloc(num_threads * sizeof(pthread_ctxt_t));
    if (pool->threads == NULL || pool->thread_contexts == NULL)
    {
        free(pool->threads);
        free(pool->thread_contexts);
        free(pool->tasks.tasks);
        return false;
    }

    // initialize mutex and condition variable (already created when threadpool_t pool struct was created)
    // important to do so that mutex and condition variable don't stop existing when this function exits
    pthread_mutex_init(&pool->pool_lock, NULL);
    pthread_cond_init(&pool->sleep_cond, NULL);

    for (int i = 0; i < num_threads; i++)
    {
        pool->thread_contexts[i].pool = pool;
        pool->thread_contexts[i].pool_lock = &pool->pool_lock;
        pool->thread_contexts[i].sleep_cond = &pool->sleep_cond;

        // initialize directly into the threads array so thread doesn't stop existing when this function exits
        pthread_create(&pool->threads[i], NULL, &threadpool_worker, &pool->thread_contexts[i]);
    }

    return true;
}

bool threadpool_add_task(threadpool_t *pool, void *(*func)(void *), void *args)
{
    if (pool == NULL || func == NULL)
    {
        return false;
    }

    task_t task;
    task.func = func;
    task.args = args;

    // add task to queue and signal waiting threads to execute it
    pthread_mutex_lock(&pool->pool_lock);

    // make sure queue can actually accept tasks into pool
    if (pool->state == POOL_SHUTDOWN || !queue_add(&pool->tasks, task))
    {
        pthread_mutex_unlock(&pool->pool_lock);
        return false;
    }
     
    pthread_cond_signal(&pool->sleep_cond);
    pthread_mutex_unlock(&pool->pool_lock);

    return true;
}

bool threadpool_shutdown(threadpool_t *pool)
{
    if (pool == NULL)
    {
        return false;
    }

    // set state as shutdown
    pthread_mutex_lock(&pool->pool_lock);
    pool->state = POOL_SHUTDOWN;
    pthread_cond_broadcast(&pool->sleep_cond); // signal all threads to wake up, finish tasks, and exit
    pthread_mutex_unlock(&pool->pool_lock);

    // wait for all threads to exit
    for (int i = 0; i < pool->thread_count; i++) 
    {
        pthread_join(pool->threads[i], NULL);
    }

    // no lock needed because all threads have exited/joined with main thread
    pthread_mutex_destroy(&pool->pool_lock);
    pthread_cond_destroy(&pool->sleep_cond);

    // free all resources used by threadpool
    free(pool->threads);
    free(pool->thread_contexts);
    free(pool->tasks.tasks);

    return true;
}

void *threadpool_worker(void *args)
{
    pthread_ctxt_t *context = (pthread_ctxt_t*) args;
    
    threadpool_t *pool = context->pool;
    pthread_mutex_t *pool_lock = context->pool_lock;
    pthread_cond_t *sleep_cond = context->sleep_cond;
    
    while (1)
    {
        pthread_mutex_lock(pool_lock);
        
        // go to sleep if no tasks to run (and still supposed to be active)
        while (queue_isempty(&pool->tasks) && pool->state == POOL_RUNNING)
        {
            // automatically releases lock when going to sleep
            // and automatically reacquires the lock when waking up
            pthread_cond_wait(sleep_cond, pool_lock); 
        }

        // check if pool is still active; if not active, exit
        if (pool->state == POOL_SHUTDOWN && queue_isempty(&pool->tasks))
        {
            pthread_mutex_unlock(pool_lock);
            return NULL;
        }

        task_t to_run;
        if (!queue_remove(&pool->tasks, &to_run)) // check for failure to pop from queue
        {
            pthread_mutex_unlock(pool_lock);
            return NULL;
        }

        // release the lock and start work on the task
        pthread_mutex_unlock(pool_lock);
        (*to_run.func)(to_run.args); // run the worker task
    }
}