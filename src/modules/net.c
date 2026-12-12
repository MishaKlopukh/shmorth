#define _POSIX_C_SOURCE 200809L
#define SECTION shm_net
#include "shmorth.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

PRIM("SOCK-TCP", p_sock_tcp, "( -- fd|-1 ) Create a TCP socket", 0) {
    PUSH((cell)socket(AF_INET, SOCK_STREAM, 0));
}

PRIM("SOCK-CLOSE", p_sock_close, "( fd -- ) Close a socket", 0) {
    NEED(1);
    int fd = (int)POP();
    if (fd >= 0) close(fd);
}

PRIM("SOCK-CONNECT", p_sock_connect, "( ip port fd -- rc ) Connect TCP socket", 0) {
    NEED(3);
    int                fd   = (int)POP();
    uint16_t           port = (uint16_t)POP();
    const char        *ip   = (const char *)POP();
    struct sockaddr_in addr = {0};
    addr.sin_family         = AF_INET;
    addr.sin_port           = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);
    PUSH((cell)connect(fd, (struct sockaddr *)&addr, sizeof(addr)));
}

PRIM("SOCK-LISTEN", p_sock_listen, "( port fd -- rc ) Bind and listen on port", 0) {
    NEED(2);
    int      fd   = (int)POP();
    uint16_t port = (uint16_t)POP();
    int      opt  = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {0};
    addr.sin_family         = AF_INET;
    addr.sin_addr.s_addr    = INADDR_ANY;
    addr.sin_port           = htons(port);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        PUSH(-1);
        return;
    }
    PUSH((cell)listen(fd, 16));
}

PRIM("SOCK-ACCEPT", p_sock_accept, "( fd -- client-fd|-1 ) Accept incoming connection", 0) {
    NEED(1);
    int fd = (int)POP();
    PUSH((cell)accept(fd, NULL, NULL));
}

PRIM("SOCK-SEND", p_sock_send, "( buf len fd -- sent ) Send bytes on socket", 0) {
    NEED(3);
    int         fd  = (int)POP();
    size_t      len = (size_t)POP();
    const void *buf = (const void *)POP();
    PUSH((cell)send(fd, buf, len, 0));
}

PRIM("SOCK-RECV", p_sock_recv, "( buf max fd -- n ) Receive bytes from socket", 0) {
    NEED(3);
    int    fd  = (int)POP();
    size_t max = (size_t)POP();
    void  *buf = (void *)POP();
    PUSH((cell)recv(fd, buf, max, 0));
}
