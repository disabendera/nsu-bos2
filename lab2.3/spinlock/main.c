#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdatomic.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    Storage *storage;
    CompareType type;
    atomic_ulong iterations;
    atomic_int count;
} ReaderArgs;

typedef struct {
    Storage *storage;
    atomic_ulong iterations;
    atomic_ulong swaps;
    unsigned int seed;
} ShufflerArgs;

static atomic_bool running = 1;

static void *reader(void *arg) {
    ReaderArgs *args = arg;

    while (atomic_load(&running)) {
        int count = storage_count(args->storage, args->type);

        atomic_store(&args->count, count);
        atomic_fetch_add(&args->iterations, 1); 
    }

    return NULL;
}

static void *shuffler(void *arg) {
    ShufflerArgs *args = arg;

    while (atomic_load(&running)) {
        int swaps = storage_shuffle(args->storage, &args->seed);

        atomic_fetch_add(&args->swaps, swaps);
        atomic_fetch_add(&args->iterations, 1); 
    }

    return NULL;
}

int main(int argc, char **argv) {
    int size = 1000;

    if (argc > 1) {
        size = atoi(argv[1]);
    }

    if (size <= 0) {
        return 1;
    }

    srand(time(NULL));

    Storage *storage = storage_create(size);

    if (storage == NULL) {
        return 1;
    }

    pthread_t reader_threads[3];
    pthread_t shuffler_threads[3];

    ReaderArgs readers[3];
    ShufflerArgs shufflers[3];

    CompareType types[3] = {INCREASING, DECREASING, EQUAL};

    for (int i = 0; i < 3; i++) {
        readers[i].storage = storage;
        readers[i].type = types[i];

        atomic_init(&readers[i].iterations, 0);
        atomic_init(&readers[i].count, 0);

        shufflers[i].storage = storage;
        shufflers[i].seed = time(NULL) + i;

        atomic_init(&shufflers[i].iterations, 0);
        atomic_init(&shufflers[i].swaps, 0);
    }

    int readers_started = 0;
    int shufflers_started = 0;
    int err = 0;

    for (int i = 0; i < 3; i++) {
        err = pthread_create(&reader_threads[i], NULL, reader, &readers[i]);

        if (err != 0) {
            break;
        }

        readers_started++;
    }

    if (err == 0) {
        for (int i = 0; i < 3; i++) {
            err = pthread_create(&shuffler_threads[i], NULL, shuffler, &shufflers[i]);

            if (err != 0) {
                break;
            }

            shufflers_started++;
        }
    }

    if (err == 0) {
        for (int sec = 0; sec < 10; sec++) {
            sleep(1);

            printf("Second %d:\n", sec + 1);

            for (int i = 0; i < 3; i++) {
                printf("Reader %d: iterations = %lu, count = %d\n", i + 1,
                    atomic_load(&readers[i].iterations), atomic_load(&readers[i].count));
            }

            for (int i = 0; i < 3; i++) {
                printf("Shuffler %d: iterations = %lu, swaps = %lu\n", i + 1,
                    atomic_load(&shufflers[i].iterations), atomic_load(&shufflers[i].swaps));
            }
        }
    }
    else {
        fprintf(stderr, "Error creating threads: %d\n", err);
    }

    atomic_store(&running, 0);

    for (int i = 0; i < readers_started; i++) {
        pthread_join(reader_threads[i], NULL);
    }

    for (int i = 0; i < shufflers_started; i++) {
        pthread_join(shuffler_threads[i], NULL);
    }

    storage_destroy(storage);

    return err != 0;
}