#include "threadpool.h"

bool threadpool_init(threadpool_t *pool, int num_threads)
{
    // check for valid inputs
    if (pool == NULL || num_threads <= 0)
    {
        return false;
    }

    queue_t task_queue;
    if (!queue_init(&task_queue, num_threads))
    {
        return false;
    }

    // initialize fields
    pool->tasks = task_queue;
    pool->thread_count = num_threads;
    pool->state = POOL_RUNNING;
    pool->tasks_in_progress = 0;

    pool->threads = malloc(num_threads * sizeof(pthread_t));
    if (pool->threads == NULL) // check for failure when allocating resources
    {
        free(pool->tasks.tasks);
        return false;
    }

    // initialize mutex and condition variables (already created when threadpool_t pool struct was created)
    // important to do so by referencing pool struct directly so that mutex and condition variables don't stop existing when this function exits
    pthread_mutex_init(&pool->pool_lock, NULL);
    pthread_cond_init(&pool->sleep_cond, NULL);
    pthread_cond_init(&pool->wait_cond, NULL);

    for (int i = 0; i < num_threads; i++)
    {
        // initialize directly into the threads array so thread doesn't stop existing when this function exits
        int ret = pthread_create(&pool->threads[i], NULL, &threadpool_worker, pool);
        
        if (ret != 0) // check for failure in creating threads
        {
            pool->thread_count = i; // update state to reflect actual number of threads created (so shutdown doesn't attempt to destroy threads that were never created)
            threadpool_shutdown(pool);
            return false;
        }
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
    if (pool->state != POOL_RUNNING || !queue_add(&pool->tasks, task))
    {
        pthread_mutex_unlock(&pool->pool_lock);
        return false;
    }
     
    pthread_cond_signal(&pool->sleep_cond);
    pthread_mutex_unlock(&pool->pool_lock);

    return true;
}

bool threadpool_wait(threadpool_t *pool)
{
    if (pool == NULL)
    {
        return false;
    }

    pthread_mutex_lock(&pool->pool_lock);

    // put main thread to sleep until workers signal that there are no tasks left
    // use while loop instead of if statement so that condition is rechecked after wakeup (in case another task is added right before the wait caller reacquires the lock)
    while (queue_size(&pool->tasks) > 0 || pool->tasks_in_progress > 0)
    {
        pthread_cond_wait(&pool->wait_cond, &pool->pool_lock); // go to sleep until all tasks finished
    }

    pthread_mutex_unlock(&pool->pool_lock);
    
    // queue is empty and main thread is no longer blocked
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
    pthread_cond_destroy(&pool->wait_cond);

    // free all resources used by threadpool
    free(pool->threads);
    free(pool->tasks.tasks);

    return true;
}

void *threadpool_worker(void *args)
{  
    threadpool_t *pool = (threadpool_t*) args; 
    pthread_mutex_t *pool_lock = &pool->pool_lock;
    pthread_cond_t *sleep_cond = &pool->sleep_cond;
    
    while (1)
    {
        pthread_mutex_lock(pool_lock);
        
        // go to sleep if no tasks to run (and still supposed to be active)
        // use while loop instead of if statement so after waking up the worker checks the condition again
        // (in case another worker grabs a newly added task before this worker reacquires the lock on wakeup)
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
        pool->tasks_in_progress++;
        pthread_mutex_unlock(pool_lock);

        (*to_run.func)(to_run.args); // run the worker task (oustide of mutex)

        pthread_mutex_lock(pool_lock);
        pool->tasks_in_progress--; // update worker state

        // signal main thread to wake up (if waiting) if there are no more tasks to run
        if (queue_size(&pool->tasks) == 0 && pool->tasks_in_progress == 0)
        {
            pthread_cond_broadcast(&pool->wait_cond); // signal to all producers waiting on tasks to finish that task queue has emptied
        }

        pthread_mutex_unlock(pool_lock);
    }
}