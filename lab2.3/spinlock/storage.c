#include "storage.h"
#include <stdlib.h>
#include <string.h>

static void random_string(char *str) {
    int len = rand() % 99 + 1;
    for (int i = 0; i < len; i++) {
        str[i] = 'a' + rand() % 26;
    }

    str[len] = '\0';
}

Storage *storage_create(int size) {
    Storage *storage = malloc(sizeof(Storage));

    if (storage == NULL) {
        return NULL;
    }

    storage->first = NULL;

    if (pthread_spin_init(&storage->sync, PTHREAD_PROCESS_PRIVATE) != 0) {
        free(storage);
        return NULL;
    }

    for (int i = 0; i < size; i++) {
        Node *node = malloc(sizeof(Node));

        if (node == NULL) {
            storage_destroy(storage);
            return NULL;
        }

        random_string(node->value);

        if (pthread_spin_init(&node->sync, PTHREAD_PROCESS_PRIVATE) != 0) {
            free(node);
            storage_destroy(storage);
            return NULL;
        }

        node->next = storage->first;
        storage->first = node;
    }

    return storage;
}

void storage_destroy(Storage *storage) {
    if (storage == NULL) {
        return;
    }

    Node *current = storage->first;

    while (current != NULL) {
        Node *next = current->next;

        pthread_spin_destroy(&current->sync);
        free(current);

        current = next;
    }

    pthread_spin_destroy(&storage->sync);
    free(storage);
}

int storage_count(Storage *storage, CompareType type) {
    int count = 0;

    pthread_spin_lock(&storage->sync);

    Node *current = storage->first;

    if (current != NULL) {
        pthread_spin_lock(&current->sync);
    }

    pthread_spin_unlock(&storage->sync);

    while (current != NULL) {
        Node *next = current->next;

        if (next == NULL) {
            pthread_spin_unlock(&current->sync);
            break;
        }

        pthread_spin_lock(&next->sync);

        size_t len1 = strlen(current->value);
        size_t len2 = strlen(next->value);

        switch (type) {
            case INCREASING:
                if (len1 < len2) {
                    count++;
                }
                break;
            case DECREASING:
                if (len1 > len2) {
                    count++;
                }
                break;
            case EQUAL:
                if (len1 == len2) {
                    count++;
                }
                break;
        }

        pthread_spin_unlock(&current->sync);

        current = next;
    }

    return count;
}

static void swap_nodes(Storage *storage, Node *prev, Node *current, Node *next) {
    current->next = next->next;
    next->next = current;

    if (prev != NULL) {
        prev->next = next;
    }
    else {
        storage->first = next;
    }
}

int storage_shuffle(Storage *storage, unsigned int *seed) {
    int swaps = 0;

    pthread_spin_lock(&storage->sync);

    Node *prev = NULL;
    Node *current = storage->first;

    if (current == NULL) {
        pthread_spin_unlock(&storage->sync);
        return 0;
    }

    if (current == NULL) {
        pthread_spin_unlock(&storage->sync);
        return 0;
    }

    pthread_spin_lock(&current->sync);

    while (current != NULL) {
        Node *next = current->next;

        if (next == NULL) {
            pthread_spin_unlock(&current->sync);

            if (prev != NULL) {
                pthread_spin_unlock(&prev->sync);
            }
            else {
                pthread_spin_unlock(&storage->sync);
            }

            break;
        }

        pthread_spin_lock(&next->sync);

        int swapped = rand_r(seed) % 2;
        
        if (swapped) {
            swap_nodes(storage, prev, current, next);
            swaps++;
        }

        if (prev != NULL) {
            pthread_spin_unlock(&prev->sync);
        }
        else {
            pthread_spin_unlock(&storage->sync);
        }

        if (swapped) {
            prev = next;
        }
        else {
            prev = current;
            current = next;
        }
    }

    return swaps;
}
