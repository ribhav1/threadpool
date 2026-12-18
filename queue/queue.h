#include <stdlib.h>
#include <stdbool.h>

typedef struct
{
    void *(*func)(void *);
    void *args;
} task_t;

typedef struct
{
    task_t *tasks; // pointer to array of tasks
    
    // mainainers of circular property
    int front;
    int back;

    int size;
    int capacity;
} queue_t;

bool queue_init(queue_t *queue, int init_size);
bool queue_add(queue_t *queue, task_t task);
bool queue_remove(queue_t *queue, task_t *removed_task);
bool queue_isempty(queue_t *queue);
int queue_size(queue_t *queue);
bool queue_peek(queue_t *queue, task_t *peeked_task);
bool queue_resize(queue_t *queue);