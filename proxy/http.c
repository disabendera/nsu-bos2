#include "http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netdb.h>

static int read_request(int fd, char *buffer, size_t capacity) {
    size_t size = 0;

    buffer[0] = '\0';

    while (size < capacity - 1) {
        ssize_t received = recv(
            fd,
            buffer + size,
            capacity - size - 1,
            0
        );

        if (received < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (received == 0)
            return -1;

        size += received;
        buffer[size] = '\0';

        if (strstr(buffer, "\r\n\r\n") != NULL)
            return 0;
    }

    return -1;
}

static int parse_url(HttpRequest *request) {
    if (strncmp(request->url, "http://", 7) != 0)
        return -1;

    const char *host_start = request->url + 7;
    const char *path_start = strpbrk(host_start, "/?");

    size_t host_size;

    if (path_start != NULL)
        host_size = path_start - host_start;
    else
        host_size = strlen(host_start);

    if (host_size == 0 ||
        host_size >= sizeof(request->host))
        return -1;

    memcpy(request->host, host_start, host_size);
    request->host[host_size] = '\0';

    strcpy(request->port, "80");

    char *colon = strchr(request->host, ':');

    if (colon != NULL) {
        char *end;
        long port = strtol(colon + 1, &end, 10);

        if (end == colon + 1 || *end != '\0' ||
            port < 1 || port > 65535)
            return -1;

        snprintf(request->port, sizeof(request->port),
                 "%ld", port);

        *colon = '\0';
    }

    if (request->host[0] == '\0')
        return -1;

    int written;

    if (path_start == NULL)
        written = snprintf(request->path,
                           sizeof(request->path), "/");
    else if (*path_start == '?')
        written = snprintf(request->path,
                           sizeof(request->path), "/%s", path_start);
    else
        written = snprintf(request->path,
                           sizeof(request->path), "%s", path_start);

    if (written < 0 ||
        (size_t)written >= sizeof(request->path))
        return -1;

    return 0;
}

int http_read_request(int fd, HttpRequest *request) {
    char buffer[MAX_REQUEST_SIZE];
    char method[16];
    char version[16];

    if (read_request(fd, buffer, sizeof(buffer)) != 0)
        return -1;

    char *line_end = strstr(buffer, "\r\n");

    if (line_end == NULL)
        return -1;

    *line_end = '\0';

    if (sscanf(buffer, "%15s %4095s %15s",
               method, request->url, version) != 3)
        return -1;

    if (strcmp(method, "GET") != 0)
        return -1;

    if (strcmp(version, "HTTP/1.0") != 0 &&
        strcmp(version, "HTTP/1.1") != 0)
        return -1;

    return parse_url(request);
}

int http_connect(HttpRequest *request) {
    struct addrinfo hints = {0};
    struct addrinfo *result;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(
        request->host,
        request->port,
        &hints,
        &result
    );

    if (err != 0)
        return -1;

    int fd = -1;

    for (struct addrinfo *addr = result;
         addr != NULL;
         addr = addr->ai_next) {

        fd = socket(
            addr->ai_family,
            addr->ai_socktype,
            addr->ai_protocol
        );

        if (fd == -1)
            continue;

        if (connect(fd, addr->ai_addr,
                    addr->ai_addrlen) == 0)
            break;

        close(fd);
        fd = -1;
    }

    freeaddrinfo(result);

    return fd;
}

int http_send_request(int fd, HttpRequest *request) {
    char buffer[MAX_REQUEST_SIZE];

    int size = snprintf(
        buffer,
        sizeof(buffer),
        "GET %s HTTP/1.0\r\n"
        "Host: %s:%s\r\n"
        "Connection: close\r\n"
        "\r\n",
        request->path,
        request->host,
        request->port
    );

    if (size < 0 || (size_t)size >= sizeof(buffer))
        return -1;

    return send_all(fd, buffer, size);
}

int send_all(int fd, const void *data, size_t size) {
    const char *ptr = data;

    while (size > 0) {
        ssize_t sent = send(fd, ptr, size, MSG_NOSIGNAL);

        if (sent < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (sent == 0)
            return -1;

        ptr += sent;
        size -= sent;
    }

    return 0;
}