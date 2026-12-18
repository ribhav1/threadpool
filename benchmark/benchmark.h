#include <time.h>

typedef struct
{
    int seed;
    int iterations;
    int result;
} benchmark_task_t;

double get_elapsed_seconds(struct timespec start, struct timespec end);
void *cpu_task(void *args);
double sequential_time(int task_count, void*(*task)(void*), void *args[]);
double pertask_time(int task_count, void*(*task)(void*), void *args[]);
double pool_time(int task_count, int thread_count, void*(*task)(void*), void *args[]);
void run_benchmark(int task_count, int iterations, int pool_thread_count, int trial);
