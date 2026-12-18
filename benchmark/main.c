#include <stdio.h>
#include "../threadpool/threadpool.h"

void* test_print(void *args)
{
    int a = *(int*)args;
    printf("%d\n", a);

    free(args);
    return NULL;
}

int main(int argc, char *argv[])
{
    printf("compiled successfully\n");
    
    threadpool_t threadpool;
    threadpool_init(&threadpool, 8);

    for (int i = 0; i < 5; i++)
    {
        int *arg = malloc(sizeof(int));
        *arg = i;

        threadpool_add_task(&threadpool, &test_print, arg);
    }

    threadpool_shutdown(&threadpool);
    printf("finished successfully\n");
    return 0;
}