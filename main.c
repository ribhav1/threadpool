#include <stdio.h>
#include "threadpool.h"

int main(int argc, char *argv[])
{
    printf("compiled successfully\n");
    
    queue_t queue;
    queue_init(&queue, 10);

    while (queue_size(&queue) < 5)
    {
        queue_add(&queue, (task_t){.args = NULL, .func = NULL});
        printf("size: %d\n", queue_size(&queue));
    }

    printf("finished successfully\n");
    return 0;
}