#include <stdio.h>
#include<string.h>
#include<stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include<sys/socket.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <errno.h>

#define PORT 8000
#define MAX_EVENTS 64
#define BUF_SIZE 1024

// Helper: set a fd to non-blocking mode
void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
};

int main(int argc, char** argv) {
    int server_fd, client_fd;
    struct sockaddr_in address;
    size_t addrlen = sizeof(address);

    // 1. create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {perror("socket failed\n"); exit(EXIT_FAILURE);};

    // 2. fill in address struct
    address.sin_addr.s_addr = INADDR_ANY; // listen on all interfaces
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);

    // Allow re-binding to this port immediately after restart, even if old
    // connections on it are still lingering in the kernel's TIME_WAIT state
    // (otherwise bind() below would fail with "Address already in use").
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt"); exit(1);
    };

    // 3. bind
    if (bind(server_fd, (struct sockaddr*)&address, addrlen) < 0) {
        perror("bind"); exit(1);
    };

    // 4. listen
    if (listen(server_fd, SOMAXCONN) < 0) {
        perror("listen"); exit(1);
    };


    // ---- 5. Make the LISTENING socket non-blocking too ----
    // Why does the listening socket itself need this? Think about what
    // accept() does when epoll says server_fd is "readable" but, by the time
    // you call accept(), the pending connection was somehow already gone
    // (e.g. client disconnected super fast). Non-blocking accept() avoids
    // hanging in that rare edge case.
    set_nonblocking(server_fd);

    // ---- 6. Create the epoll instance ----
    int epfd = epoll_create1(0);

    if (epfd < 0) {
        perror("epoll_create1");exit(1);
    };

    // ---- 7. Register the listening socket with epoll ----
    struct epoll_event ev, EVENTS[MAX_EVENTS];
    ev.events = EPOLLIN;
    ev.data.fd = server_fd;
    epoll_ctl(epfd, EPOLL_CTL_ADD, server_fd, &ev);

    printf("Listening on port 8000...\n");

    // ---- 8. The event loop ----
    while (1) {
        // ---9. creating epoll_wait instance
        int n = epoll_wait(epfd, EVENTS, MAX_EVENTS, -1);
        if (n < 0) { perror("epoll_wait"); continue; };

        for (int i = 0; i < n; i++) {
            int fd = EVENTS[i].data.fd;

            if (fd == server_fd) {
                while (1) {
                    int client_fd = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
                    
                    if (client_fd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            break;  // no more pending connections right now, stop looping
                        }
                        perror("accept");
                        break;
                    };

                    set_nonblocking(client_fd);

                    ev.events = EPOLLIN;       // "notify me when this fd is readable"
                    ev.data.fd = client_fd;    // "and here's the fd this refers to"

                    epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &ev);
                };
            } else {
                while (1) {
                    char buffer[4096] = {0};

                    int n = recv(fd, buffer, sizeof(buffer) - 1, 0);

                    if (n == 0) {
                        // client closed the connection — always clean up, no errno check needed
                        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                        break;
                    } else if (n < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            break;  // no more data right now, connection still open
                        }
                        perror("recv");
                        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                        break;
                    };

                    buffer[n] = '\0';  // null-terminate only the actual received bytes

                    if (send(fd, buffer, n, 0) == -1) {
                        perror("send failed");
                        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                        break;
                    };
                };
            };
        };
    };

    printf("\nShutting down.\n");
    close(server_fd);

    return 0;
};