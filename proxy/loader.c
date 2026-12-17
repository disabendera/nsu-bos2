#include "loader.h"

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>

#define BUFFER_SIZE 4096

typedef struct {
    CacheEntry *entry;
    HttpRequest request;
} LoaderArgs;

static int load_response(LoaderArgs *args) {
    int fd = http_connect(&args->request);

    if (fd == -1)
        return -1;

    if (http_send_request(fd, &args->request) != 0) {
        close(fd);
        return -1;
    }

    char buffer[BUFFER_SIZE];
    int received_data = 0;

    while (1) {
        ssize_t received = recv(
            fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (received < 0) {
            if (errno == EINTR)
                continue;

            close(fd);
            return -1;
        }

        if (received == 0)
            break;

        received_data = 1;

        if (cache_append(args->entry,
                         buffer, received) != 0) {
            close(fd);
            return -1;
        }
    }

    close(fd);

    return received_data ? 0 : -1;
}

static void *loader(void *arg) {
    LoaderArgs *args = arg;

    int result = load_response(args);

    if (result == 0)
        cache_finish(args->entry, COMPLETE);
    else
        cache_finish(args->entry, FAILED);

    free(args);

    return NULL;
}

int loader_start(CacheEntry *entry, HttpRequest *request) {
    LoaderArgs *args = malloc(sizeof(LoaderArgs));

    if (args == NULL)
        return -1;

    args->entry = entry;
    args->request = *request;

    pthread_attr_t attr;

    if (pthread_attr_init(&attr) != 0) {
        free(args);
        return -1;
    }

    if (pthread_attr_setdetachstate(
            &attr, PTHREAD_CREATE_DETACHED) != 0) {
        pthread_attr_destroy(&attr);
        free(args);
        return -1;
    }

    pthread_t tid;

    int err = pthread_create(&tid, &attr, loader, args);

    pthread_attr_destroy(&attr);

    if (err != 0) {
        free(args);
        return -1;
    }

    return 0;
}