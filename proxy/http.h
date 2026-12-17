#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

#define MAX_REQUEST_SIZE 8192
#define MAX_URL_SIZE 4096
#define MAX_HOST_SIZE 256
#define MAX_PORT_SIZE 6
#define MAX_PATH_SIZE 4096

int send_all(int fd, const void *data, size_t size);

typedef struct {
    char url[MAX_URL_SIZE];
    char host[MAX_HOST_SIZE];
    char port[MAX_PORT_SIZE];
    char path[MAX_PATH_SIZE];
} HttpRequest;

int http_read_request(int fd, HttpRequest *request);
int http_connect(HttpRequest *request);
int http_send_request(int fd, HttpRequest *request);

#endif