#define _POSIX_C_SOURCE 200809L
#define SECTION shm_http
#include "shmorth.h"
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int http_connect(const char *host, int port) {
    char pstr[16];
    snprintf(pstr, sizeof(pstr), "%d", port);
    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, pstr, &hints, &res) != 0 || !res) return -1;
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd >= 0 && connect(fd, res->ai_addr, res->ai_addrlen) < 0) {
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

static cell http_recv_all(int fd, char *buf, size_t max) {
    size_t total = 0;
    while (total + 1 < max) {
        ssize_t n = recv(fd, buf + total, max - 1 - total, 0);
        if (n <= 0) break;
        total += (size_t)n;
    }
    buf[total] = '\0';
    return (cell)total;
}

PRIM("HTTP-GET", p_http_get, "( host port path buf max -- n ) HTTP/1.0 GET request", 0) {
    NEED(5);
    size_t      max  = (size_t)POP();
    char       *buf  = (char *)POP();
    const char *path = (const char *)POP();
    int         port = (int)POP();
    const char *host = (const char *)POP();
    if (!host || !path || !buf || max == 0) { PUSH(-1); return; }

    int fd = http_connect(host, port);
    if (fd < 0) { PUSH(-1); return; }

    char req[1024];
    int  rlen = snprintf(req, sizeof(req),
                         "GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",
                         path, host);
    send(fd, req, (size_t)rlen, 0);
    cell n = http_recv_all(fd, buf, max);
    close(fd);
    PUSH(n);
}

PRIM("HTTP-POST", p_http_post, "( host port path body buf max -- n ) HTTP/1.0 POST request", 0) {
    NEED(6);
    size_t      max  = (size_t)POP();
    char       *buf  = (char *)POP();
    const char *body = (const char *)POP();
    const char *path = (const char *)POP();
    int         port = (int)POP();
    const char *host = (const char *)POP();
    if (!host || !path || !body || !buf || max == 0) { PUSH(-1); return; }

    int fd = http_connect(host, port);
    if (fd < 0) { PUSH(-1); return; }

    size_t blen = strlen(body);
    char   hdr[1024];
    int    hlen = snprintf(hdr, sizeof(hdr),
                           "POST %s HTTP/1.0\r\nHost: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
                           path, host, blen);
    send(fd, hdr, (size_t)hlen, 0);
    send(fd, body, blen, 0);
    cell n = http_recv_all(fd, buf, max);
    close(fd);
    PUSH(n);
}
