#ifndef CACHE_H
#define CACHE_H

#include <pthread.h>
#include <stddef.h>

typedef enum {
    LOADING,
    COMPLETE,
    FAILED
} CacheState;

typedef struct CacheEntry {
    char *url;

    char *data;
    size_t size;
    size_t capacity;

    CacheState state;

    pthread_mutex_t mutex;
    pthread_cond_t cond;

    struct CacheEntry *next;
} CacheEntry;

typedef struct {
    CacheEntry *first;
    pthread_mutex_t mutex;
} Cache;

int cache_init(Cache *cache);

void cache_destroy(Cache *cache);

CacheEntry *cache_get_or_create(
    Cache *cache,
    const char *url,
    int *created
);

int cache_append(
    CacheEntry *entry,
    const char *data,
    size_t size
);

void cache_finish(
    CacheEntry *entry,
    CacheState state
);

int cache_send(CacheEntry *entry, int client_fd);

#endif