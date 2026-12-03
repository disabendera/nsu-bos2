#ifndef STORAGE_H
#define STORAGE_H

#include <pthread.h>

typedef enum {
    INCREASING,
    DECREASING,
    EQUAL
} CompareType;

typedef struct Node {
    char value[100];
    struct Node *next;
    pthread_spinlock_t sync;
} Node;

typedef struct Storage {
    Node *first;
    pthread_spinlock_t sync;
} Storage;

Storage *storage_create(int size);
void storage_destroy(Storage *storage);
int storage_count(Storage *storage, CompareType type);
int storage_shuffle(Storage *storage, unsigned int *seed);

#endif