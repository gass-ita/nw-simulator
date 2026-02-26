#include <stdlib.h>
#include <stdio.h>
#include "queue.h"
#include "nic.h" // Needed so we can actually free the Frame struct if the queue is destroyed

// Initialize a new, empty queue
Queue *create_queue(int max_capacity)
{
    Queue *q = (Queue *)malloc(sizeof(Queue));
    if (q == NULL)
    {
        fprintf(stderr, "Fatal: Memory allocation failed for Queue.\n");
        exit(1);
    }
    q->head = NULL;
    q->tail = NULL;
    q->current_size = 0;
    q->max_capacity = max_capacity;
    return q;
}

// Add a frame to the back of the queue
int enqueue(Queue *q, Frame *f)
{
    if (q == NULL || f == NULL)
        return 0;

    // Buffer overflow check (Drop the packet!)
    if (q->current_size >= q->max_capacity)
    {
        return 0;
    }

    QueueNode *new_node = (QueueNode *)malloc(sizeof(QueueNode));
    if (new_node == NULL)
    {
        fprintf(stderr, "Fatal: Memory allocation failed for QueueNode.\n");
        exit(1);
    }

    new_node->frame = f;
    new_node->next = NULL;

    if (q->tail == NULL)
    {
        // Queue was empty
        q->head = new_node;
        q->tail = new_node;
    }
    else
    {
        // Append to the end
        q->tail->next = new_node;
        q->tail = new_node;
    }

    q->current_size++;
    return 1; // Success
}

// Remove and return the frame at the front of the queue
Frame *dequeue(Queue *q)
{
    if (q == NULL || q->head == NULL)
    {
        return NULL; // Queue is empty
    }

    QueueNode *front_node = q->head;
    Frame *f = front_node->frame;

    q->head = front_node->next;

    if (q->head == NULL)
    {
        q->tail = NULL; // Queue is now empty
    }

    free(front_node); // Free the linked-list node, but NOT the frame!
    q->current_size--;

    return f;
}

// Clean up the queue and any frames left inside it
void free_queue(Queue *q)
{
    if (q == NULL)
        return;

    QueueNode *current = q->head;
    while (current != NULL)
    {
        QueueNode *next = current->next;

        // --- NEW: Let the refcount system handle the payload and frame memory ---
        release_frame(current->frame);

        // We still need to free the queue's linked-list node itself
        free(current);

        current = next;
    }

    free(q);
}