#include "cache.h"
#include "http.h"
#include "loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 80
#define BACKLOG 128

static Cache cache;

static void send_error(int fd, const char *status) {
    char response[256];

    int size = snprintf(
        response,
        sizeof(response),
        "HTTP/1.0 %s\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n",
        status
    );

    if (size > 0 && (size_t)size < sizeof(response))
        send_all(fd, response, size);
}

static void *client(void *arg) {
    int fd = *(int *)arg;
    free(arg);

    HttpRequest request;

    if (http_read_request(fd, &request) != 0) {
        send_error(fd, "400 Bad Request");
        close(fd);
        return NULL;
    }

    int created = 0;

    CacheEntry *entry = cache_get_or_create(
        &cache,
        request.url,
        &created
    );

    if (entry == NULL) {
        send_error(fd, "500 Internal Server Error");
        close(fd);
        return NULL;
    }

    if (created) {
        printf("CACHE MISS: %s\n", request.url);

        if (loader_start(entry, &request) != 0) {
            cache_finish(entry, FAILED);
        }
    } else {
        printf("CACHE HIT: %s\n", request.url);
    }

    cache_send(entry, fd);

    close(fd);

    return NULL;
}

static int create_listener(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return -1;
    }

    int opt = 1;

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        close(fd);
        return -1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(fd, (struct sockaddr *)&addr,
             sizeof(addr)) == -1) {
        perror("bind");
        close(fd);
        return -1;
    }

    if (listen(fd, BACKLOG) == -1) {
        perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}
