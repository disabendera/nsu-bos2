#include "sync.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define THREADS 6
#define ITERATIONS 1000000

static SpinLock spin;
static Mutex mutex;

static long counter = 0;
static int use_mutex = 0;

static void *worker(void *arg) {
    for (int i = 0; i < ITERATIONS; i++) {
        if (use_mutex) {
            mutex_lock(&mutex);
        }
        else {
            spin_lock(&spin);
        }

        counter++;

        if (use_mutex) {
            mutex_unlock(&mutex);
        }
        else {
            spin_unlock(&spin);
        }
    }

    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("Usage: %s spinlock|mutex\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "mutex") == 0) {
        use_mutex = 1;
        mutex_init(&mutex);
    }
    else if (strcmp(argv[1], "spinlock") == 0) {
        use_mutex = 0;
        spin_init(&spin);
    }
    else {
        printf("Unknown lock type\n");
        return 1;
    }

    pthread_t threads[THREADS];

    int started = 0;
    int err = 0;
    
    for (int i = 0; i < THREADS; i++) {
        err = pthread_create(&threads[i], NULL, worker, NULL);

        if (err != 0) {
            break;
        }

        started++;
    }

    for (int i = 0; i < started; i++) {
        pthread_join(threads[i], NULL);
    }

    if (err != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(err));
        return 1;
    }

    long expected = THREADS * ITERATIONS;

    printf("Lock: %s\n", argv[1]);
    printf("Counter: %ld\n", counter);
    printf("Expected: %ld\n", expected);

    if (counter != expected) {
        printf("Incorrect counter\n");
        return 1;
    }

    return 0;
}