#include <stdio.h>
#include "benchmark.h"

int main()
{
    // test many different configs
    int task_counts[] = {100, 1000};
    int iterations[] = {100, 1000, 10000};
    int worker_counts[] = {2, 4, 8, 12};

    // header (the run_benchmark() function will print the results of that run and config)
    printf("tasks, iterations, workers, trial, sequential, per_task, pool\n");

    // run every permutation of config
    for (int t = 0; t < 2; t++)
    {
        for (int w = 0; w < 3; w++)
        {
            for (int p = 0; p < 4; p++)
            {
                for (int trial = 1; trial <= 5; trial++)
                {
                    run_benchmark(task_counts[t], iterations[w], worker_counts[p], trial);
                }
            }
        }
    }

    return 0;
}