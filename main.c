#include <stdio.h>
#include "threadpool.h"

void test_print(int a)
{
    printf("%d\n", a);
}

void* test_print_wrapper(void *args)
{
    int a = *(int*)args;
    test_print(a);
    free(args);

    return NULL;
}

int main(int argc, char *argv[])
{
    printf("compiled successfully\n");
    
    threadpool_t threadpool;
    threadpool_init(&threadpool, 8);

    for (int i = 0; i < 10; i++)
    {
        int *arg = malloc(sizeof(int));
        *arg = i;

        task_t new_task;
        new_task.func = &test_print_wrapper;
        new_task.args = arg;

        threadpool_add_task(&threadpool, new_task);
    }

    threadpool_shutdown(&threadpool);
    printf("finished successfully\n");
    return 0;
}