#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include<sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000

int main(int argc, char** argv) {
    int server_fd, client_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // 1. create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {perror("socket failed\n"); exit(EXIT_FAILURE);};

    // 2. fill in address struct
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY; // listen on all interfaces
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

    printf("Listening on port 8000...\n");

    while (1) {
        // 5. accept a client
        client_fd = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);

        if (client_fd < 0) {
            perror("accept"); continue;
        };

        // 6. read the request (you can ignore its content for now)
        char buffer[4096] = {0};
        int n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

        if (n <= 0) {
            close(client_fd);
            continue; // client disconnected or error — skip to next iteration
        };
        buffer[n] = '\0';  // null-terminate only the actual received bytes

        printf("Received:\n%s\n", buffer);

        // 7. send a hardcoded response
        const char *response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Length: 14\r\n"
            "\r\n"
            "Hello World!\r\n";

        send(client_fd, response, strlen(response), 0);

        // 8. close this connection
        close(client_fd);
    };

    printf("\nShutting down.\n");
    close(server_fd);

    return 0;
};