#include "benchmark.h"
#include "../threadpool/threadpool.h"
#include <pthread.h>
#include <stdio.h>

// util function to extract wall time from c clock function
double get_elapsed_seconds(struct timespec start, struct timespec end)
{
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

// cpu intensive task to simulate threads under workload
void *cpu_task(void *args)
{
    benchmark_task_t *task = args;

    int value = task->seed % 1000003;

    for (int i = 0; i < task->iterations; i++)
    {
        value = (value * 31 + 17) % 1000003;
    }

    task->result = value;

    return NULL;
}

// time how long it tasks to finish if using threadpool
double pool_time(int task_count, int thread_count, void*(*task)(void*), void *args[])
{
    threadpool_t threadpool;

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    threadpool_init(&threadpool, thread_count);
    for (int i = 0; i < task_count; i++)
    {
        threadpool_add_task(&threadpool, task, args[i]);
    }
    threadpool_shutdown(&threadpool);
    
    clock_gettime(CLOCK_MONOTONIC, &end);

    return get_elapsed_seconds(start, end);
}

// time how long it tasks to finish if starting a new thread for every task
double pertask_time(int task_count, void*(*task)(void*), void *args[])
{
    struct timespec start, end;
    pthread_t threads[task_count];

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < task_count; i++)
    {
        pthread_create(&threads[i], NULL, task, args[i]);
    }
    
    for (int i = 0; i < task_count; i++)
    {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    return get_elapsed_seconds(start, end);
}

// time how long it tasks to finish if executing every task in the same thread sequentially
double sequential_time(int task_count, void*(*task)(void*), void *args[])
{
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    for (int i = 0; i < task_count; i++)
    {
        (*task)(args[i]);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    return get_elapsed_seconds(start, end);
}

// reusable benchmarking function
void run_benchmark(int task_count, int iterations, int pool_thread_count, int trial, int outfile_fd)
{
    // have each task perform a slightly different computation and store result 
    benchmark_task_t tasks[task_count];
    void *args[task_count]; // make task array passable to worker benchmarking functions

    for (int i = 0; i < task_count; i++)
    {
        tasks[i].seed = i + 1;
        tasks[i].iterations = iterations;
        tasks[i].result = 0;

        args[i] = &tasks[i];
    }
    
    // run tasks sequentially
    // and save results to compare with threaded implementations
    double seq_result = sequential_time(task_count, &cpu_task, args);
    int expected[task_count];
    for (int i = 0; i < task_count; i++)
    {
        expected[i] = tasks[i].result;
        tasks[i].result = -1; // make sure the following benchmarks are producing correct results
    }

    // run tasks with thread for each new task
    // and check that using threads still produces correct output
    double pertask_result = pertask_time(task_count, &cpu_task, args);
    for (int i = 0; i < task_count; i++)
    {
        if (tasks[i].result != expected[i])
        {
            printf("thread per task benchmarking returning wrong results\n");
            exit(1);
        }

        tasks[i].result = -1;
    } 

    // run tasks using threadpool
    // and check that using threadpool still produces correct output
    double pool_result = pool_time(task_count, pool_thread_count, &cpu_task, args);
    for (int i = 0; i < task_count; i++)
    {
        if (tasks[i].result != expected[i])
        {
            printf("threadpool benchmarking returning wrong results\n");
            exit(1);
        }
    } 

    // print this runs results
    printf("%d,%d,%d,%d,%.9f,%.9f,%.9f\n",
       task_count,
       iterations,
       pool_thread_count,
       trial,
       seq_result,
       pertask_result,
       pool_result
    );
}