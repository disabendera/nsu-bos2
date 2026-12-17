#include "cache.h"
#include "http.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int cache_init(Cache *cache) {
    cache->first = NULL;

    return pthread_mutex_init(&cache->mutex, NULL);
}

static CacheEntry *entry_create(const char *url) {
    CacheEntry *entry = malloc(sizeof(CacheEntry));

    if (entry == NULL)
        return NULL;

    entry->url = strdup(url);

    if (entry->url == NULL) {
        free(entry);
        return NULL;
    }

    entry->data = NULL;
    entry->size = 0;
    entry->capacity = 0;
    entry->state = LOADING;
    entry->next = NULL;

    if (pthread_mutex_init(&entry->mutex, NULL) != 0) {
        free(entry->url);
        free(entry);
        return NULL;
    }

    if (pthread_cond_init(&entry->cond, NULL) != 0) {
        pthread_mutex_destroy(&entry->mutex);
        free(entry->url);
        free(entry);
        return NULL;
    }

    return entry;
}

CacheEntry *cache_get_or_create(
    Cache *cache,
    const char *url,
    int *created
) {
    pthread_mutex_lock(&cache->mutex);

    *created = 0;

    CacheEntry *entry = cache->first;

    while (entry != NULL) {
        if (strcmp(entry->url, url) == 0) {
            pthread_mutex_unlock(&cache->mutex);
            return entry;
        }

        entry = entry->next;
    }

    entry = entry_create(url);

    if (entry != NULL) {
        entry->next = cache->first;
        cache->first = entry;

        *created = 1;
    }

    pthread_mutex_unlock(&cache->mutex);

    return entry;
}

int cache_append(
    CacheEntry *entry,
    const char *data,
    size_t size
) {
    pthread_mutex_lock(&entry->mutex);

    if (size > SIZE_MAX - entry->size) {
        pthread_mutex_unlock(&entry->mutex);
        return -1;
    }

    size_t required = entry->size + size;

    if (required > entry->capacity) {
        size_t capacity = entry->capacity;

        if (capacity == 0)
            capacity = 4096;

        while (capacity < required) {
            if (capacity > SIZE_MAX / 2) {
                capacity = required;
                break;
            }

            capacity *= 2;
        }

        char *new_data = realloc(entry->data, capacity);

        if (new_data == NULL) {
            pthread_mutex_unlock(&entry->mutex);
            return -1;
        }

        entry->data = new_data;
        entry->capacity = capacity;
    }

    memcpy(entry->data + entry->size, data, size);

    entry->size += size;

    pthread_cond_broadcast(&entry->cond);

    pthread_mutex_unlock(&entry->mutex);

    return 0;
}

void cache_finish(CacheEntry *entry, CacheState state) {
    pthread_mutex_lock(&entry->mutex);

    entry->state = state;

    pthread_cond_broadcast(&entry->cond);

    pthread_mutex_unlock(&entry->mutex);
}

void cache_destroy(Cache *cache) {
    CacheEntry *entry = cache->first;

    while (entry != NULL) {
        CacheEntry *next = entry->next;

        pthread_cond_destroy(&entry->cond);
        pthread_mutex_destroy(&entry->mutex);

        free(entry->url);
        free(entry->data);
        free(entry);

        entry = next;
    }

    cache->first = NULL;

    pthread_mutex_destroy(&cache->mutex);
}

int cache_send(CacheEntry *entry, int client_fd) {
    size_t offset = 0;
    char buffer[4096];

    while (1) {
        pthread_mutex_lock(&entry->mutex);

        while (offset == entry->size &&
               entry->state == LOADING) {
            pthread_cond_wait(&entry->cond,
                              &entry->mutex);
        }

        if (entry->state == FAILED) {
            pthread_mutex_unlock(&entry->mutex);

            if (offset == 0) {
                const char response[] =
                    "HTTP/1.0 502 Bad Gateway\r\n"
                    "Content-Length: 0\r\n"
                    "Connection: close\r\n"
                    "\r\n";

                send_all(client_fd, response, sizeof(response) - 1);
            }

            return -1;
        }

        if (offset == entry->size &&
            entry->state == COMPLETE) {
            pthread_mutex_unlock(&entry->mutex);
            return 0;
        }

        size_t available = entry->size - offset;

        if (available > sizeof(buffer))
            available = sizeof(buffer);

        memcpy(buffer, entry->data + offset, available);

        pthread_mutex_unlock(&entry->mutex);

        if (send_all(client_fd, buffer, available) != 0)
            return -1;

        offset += available;
    }
}