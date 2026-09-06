#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include<sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8000

typedef struct {
    char method[16];
    char path[1024];
    char version[16];
    int content_length;
    char* body;
} HttpRequest;

typedef struct {
    char* data;
    size_t len;
} Response;

pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;

int parse_request(char *buffer, HttpRequest *req) {
    int parsed = sscanf(buffer, "%15s %1023s %15s", req->method, req->path, req->version);

    if (parsed != 3) {
        return 0;
    };

    return 1;
};

char* extract_contentType(char* filename) {
    char* ext = strrchr(filename, '.'); // find last '.'
    if (ext == NULL) return "application/octet-stream"; // unknown/no extension
    if (strcmp(ext, ".html") == 0) {
        return "text/html";
    } else if (strcmp(ext, ".css") == 0) {
        return "text/css";
    } else if (strcmp(ext, ".png") == 0) {
        return "image/png";
    };

    return "application/octet-stream"; // fallback for unrecognized types
};

void send_response(int client_fd, char* response, size_t response_size, int flag) {
    if (send(client_fd, response, response_size, flag) == -1) {
        perror("send failed");
        close(client_fd);
        return;
    };
    close(client_fd);
    return;
};

Response* route_request(HttpRequest *req, char* raw_buffer) {
    Response* response = (Response*)malloc(sizeof(Response));
    if (strcmp(req->method, "GET") == 0) {
        if (strcmp(req->path, "/") == 0) {
            response->data = strdup("HTTP/1.1 200 OK\r\n"
                "Content-Length: 14\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "Hello World!\r\n");
            response->len = strlen(response->data);
        } else if (strcmp(req->path, "/hello") == 0) {
            response->data = strdup("HTTP/1.1 200 OK\r\n"
                "Content-Length: 8\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "Hello!\r\n");
            response->len = strlen(response->data);
        } else if (strcmp(req->path, "/about") == 0) {
            response->data = strdup("HTTP/1.1 200 OK\r\n"
                "Content-Length: 8\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "About!\r\n");
            response->len = strlen(response->data);
        } else if (strcmp(req->path, "/users") == 0) {
            response->data = strdup("HTTP/1.1 200 OK\r\n"
                "Content-Length: 15\r\n"
                "Content-Type: application/json\r\n"
                "\r\n"
                "{\"users\": []}\r\n");
            response->len = strlen(response->data);
        }
        else {
            char path[1024];

            snprintf(path, sizeof(path), "public%s", req->path);

            if (strstr(path, "..") != NULL) {
                response->data = strdup("HTTP/1.1 400 Bad Request\r\n"
                "Content-Length: 14\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "Bad Request!\r\n");
                response->len = strlen(response->data);
                return response;
            };

            FILE* file = fopen(path, "rb");

            if (file == NULL) {
                perror("Error opening file in r mode");
                response->data = strdup("HTTP/1.1 404 Not Found\r\n"
                    "Content-Length: 16\r\n"
                    "Content-Type: text/plain\r\n"
                    "\r\n"
                    "404 Not Found!\r\n");
                response->len = strlen(response->data);
                return response;
            };

            char* buffer = NULL;

            fseek(file, 0, SEEK_END);
            long file_size = ftell(file);
            fseek(file, 0, SEEK_SET);

            if (file_size == 0) {
                response->data = strdup("HTTP/1.1 200 OK\r\n"
                "Content-Length: 0\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n");
                response->len = strlen(response->data);
                fclose(file);
                return response;
            };

            buffer = (char*)malloc((file_size + 1) * sizeof(char));

            fread(buffer, sizeof(char), file_size, file);
            char* header = "HTTP/1.1 200 OK\r\n";

            char content_length[255];

            snprintf(content_length, sizeof(content_length), "Content-Length: %ld\r\n",file_size);

            char content_type[255];

            snprintf(content_type, sizeof(content_type), "Content-Type: %s\r\n", extract_contentType(req->path));

            char headers[600];

            int headers_len = snprintf(headers, sizeof(headers), "%s%s%s\r\n",header,content_length,content_type);

            size_t total_len = headers_len + file_size;

            response->data = (char*)malloc(total_len * sizeof(char));

            memcpy(response->data, headers, headers_len);
            memcpy(response->data + headers_len, buffer, file_size);

            response->len = total_len;

            free(buffer);
            fclose(file);
        };
    } else if (strcmp(req->method, "POST") == 0) {
        if (strcmp(req->path, "/users") == 0) {
            char* pointer = strstr(raw_buffer, "Content-Length");

            if (pointer == NULL) {
                response->data = strdup("HTTP/1.1 400 Bad Request\r\n"
                "Content-Length: 14\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "Bad Request!\r\n");
                response->len = strlen(response->data);
                return response;
            };

            char content_length[25];
            sscanf(pointer, "Content-Length: %24s", content_length);
            req->content_length = atoi(content_length);

            pointer = strstr(raw_buffer, "{");
            if (pointer == NULL) {
                response->data = strdup("HTTP/1.1 400 Bad Request\r\n"
                "Content-Length: 14\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "Bad Request!\r\n");
                response->len = strlen(response->data);
                return response;
            };
            
            req->body = pointer;
            response->data = strdup("HTTP/1.1 201 Created\r\n"
                "Content-Length: 15\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "User Created!\r\n");
            pthread_mutex_lock(&print_lock);
            printf("%d\n", req->content_length);
            printf("%s\n", req->body);
            pthread_mutex_unlock(&print_lock);
            response->len = strlen(response->data);
        } else {
            response->data = strdup("HTTP/1.1 404 Not Found\r\n"
                "Content-Length: 16\r\n"
                "Content-Type: text/plain\r\n"
                "\r\n"
                "404 Not Found!\r\n");
            response->len = strlen(response->data);
        }
    } else {
        response->data = strdup("HTTP/1.1 405 Method Not Allowed\r\n"
            "Content-Length: 21\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "Method not allowed!\r\n");
        response->len = strlen(response->data);
    };

    return response;
};

void* handle_client(void* arg) {
    int client_fd = *(int*)arg;
    free(arg);  // done with this heap allocation, free it immediately

    // 6. read the request (you can ignore its content for now)
    char buffer[4096] = {0};
    int n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

    if (n <= 0) {
        close(client_fd);
        return NULL; // client disconnected or error — skip to next iteration
    };
    buffer[n] = '\0';  // null-terminate only the actual received bytes

    pthread_mutex_lock(&print_lock);
    printf("Received:\n%s\n", buffer);
    pthread_mutex_unlock(&print_lock);

    HttpRequest req;

    int parsed = parse_request(buffer, &req);

    if (parsed != 1) {
        char* response = strdup("HTTP/1.1 400 Bad Request\r\n"
        "Content-Length: 14\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Bad Request!\r\n");

        send_response(client_fd, response, strlen(response), 0);
        free(response);
        return NULL;
    };

    // 7. send a hardcoded response
    Response* response = route_request(&req, buffer);

    send_response(client_fd, response->data, response->len, 0);
    free(response->data);
    free(response);

    return NULL;
};

int main(int argc, char** argv) {
    int server_fd, client_fd;
    struct sockaddr_in address;
    size_t addrlen = sizeof(address);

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

        int* client_fd_pointer = (int*)malloc(sizeof(int));
        *client_fd_pointer = client_fd;

        pthread_t tid;

        if (pthread_create(&tid, NULL, handle_client, client_fd_pointer) != 0) {
            perror("pthread_create");
            free(client_fd_pointer);
            close(client_fd);
            continue;
        };

        pthread_detach(tid);
    };

    printf("\nShutting down.\n");
    close(server_fd);

    return 0;
};