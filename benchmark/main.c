#include <stdio.h>
#include "benchmark.h"
#include <unistd.h> // STDOUT_FILENO header
#include <fcntl.h> // open() call header

int main(int argc, char *argv[])
{
    int outfile_fd = argc < 2 ? STDOUT_FILENO : open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, S_IWUSR);
    if (argc < 2)
    {
        printf("include filename argument to write results to file\n");
        printf("usage: ./threadpool <output_filename>\n");
        close(outfile_fd);
    }

    // test many different configs
    int task_counts[] = {100, 1000};
    int iterations[] = {100, 1000, 10000};
    int worker_counts[] = {2, 4, 8, 12};

    // redirect output to the output file
    int old_stdout = dup(STDOUT_FILENO); // save standard output file descriptor to restore later
    dup2(outfile_fd, STDOUT_FILENO); 
    printf("tasks, iterations, workers, trial, sequential, per_task, pool\n"); // header for run data

    // run every permutation of config
    for (int t = 0; t < 2; t++) // choose number of tasks
    {
        for (int w = 0; w < 3; w++) // choose number of times to repeat cpu intensive task per run
        {
            for (int p = 0; p < 4; p++) // choose worker count
            {
                for (int trial = 1; trial <= 5; trial++) // number of times to repeat each experiment (config)
                {
                    run_benchmark(task_counts[t], iterations[w], worker_counts[p], trial, outfile_fd);
                }
            }
        }
    }

    // restore standard output
    fflush(stdout);
    dup2(old_stdout, STDOUT_FILENO);
    close(outfile_fd);
    return 0;
}