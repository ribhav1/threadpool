#include "queue.h"

bool queue_init(queue_t *queue, int init_size)
{
    if (queue == NULL || init_size <= 0)
    {
        return false;
    }

    queue->tasks = malloc(init_size * sizeof(task_t));
    if (queue->tasks == NULL)
    {
        return false;
    }

    queue->front = 0;
    queue->back = 0;
    queue->size = 0;
    queue->capacity = init_size;
    return true;
}

bool queue_add(queue_t *queue, task_t task)
{
    if (queue == NULL)
    {
        return false;
    }

    // expand first if at capacity
    if(queue->size == queue->capacity)
    {
        if (!queue_resize(queue))
        {
            return false;
        }
    }

    // update queue state
    queue->tasks[queue->back] = task;
    queue->back = (queue->back + 1) % queue->capacity;
    queue->size++;

    return true;
}

bool queue_remove(queue_t *queue, task_t *removed_task)
{
    if (queue == NULL || removed_task == NULL || queue_isempty(queue))
    {
        return false;
    }

    *removed_task = queue->tasks[queue->front];

    queue->front = (queue->front + 1) % queue->capacity;
    queue->size--;

    return true;
}

bool queue_isempty(queue_t *queue)
{
    return queue == NULL || queue->size == 0;
}

int queue_size(queue_t *queue)
{
    return queue == NULL ? 0 : queue->size;
}

bool queue_peek(queue_t *queue, task_t *peeked_task)
{
    if (queue == NULL || peeked_task == NULL || queue_isempty(queue))
    {
        return false;
    }

    *peeked_task =  queue->tasks[queue->front];
    return true;
}

// double the capacity of the queue
bool queue_resize(queue_t *queue)
{
    if (queue == NULL)
    {
        return false;
    }

    int old_size = queue->size;
    int old_capacity = queue->capacity;
    
    task_t *new_data = malloc(old_capacity * 2 * sizeof(task_t));
    if (new_data == NULL)
    {
        return false;
    }

    for (int i = 0; i < old_size; i++)
    {
        queue_remove(queue, &new_data[i]);
    }

    // replace old circular array with new array of tasks
    free(queue->tasks);
    queue->tasks = new_data;

    queue->front = 0;
    queue->back = old_size;
    queue->size = old_size;
    queue->capacity = old_capacity * 2;

    return true;
}