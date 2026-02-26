#ifndef QUEUE_H
#define QUEUE_H

// Forward declaration: tells the compiler "struct Frame exists, trust me."
typedef struct Frame Frame;

// A single node in the linked list
typedef struct QueueNode
{
    Frame *frame;
    struct QueueNode *next;
} QueueNode;

// The Queue manager
typedef struct Queue
{
    QueueNode *head;
    QueueNode *tail;
    int current_size;
    int max_capacity;
} Queue;

// Function prototypes
Queue *create_queue(int max_capacity);
int enqueue(Queue *q, Frame *f);
Frame *dequeue(Queue *q);

// Always plan for memory cleanup in C!
void free_queue(Queue *q);

#endif // QUEUE_H