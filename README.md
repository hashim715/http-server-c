# http_server_in_c

A minimal HTTP server written from scratch in C using POSIX sockets, built as a learning project to understand how TCP/HTTP servers work under the hood.

## Features

- Raw TCP socket setup (`socket`, `bind`, `listen`, `accept`)
- Serves a hardcoded HTTP response
- Graceful shutdown on Ctrl+C (SIGINT)
- `SO_REUSEADDR` so the server can restart immediately without "Address already in use" errors

## Build

```sh
clang -o server server.c
```

## Run

```sh
./server
```

The server listens on port 8000. Test it with:

```sh
curl http://localhost:8000
```

Stop the server with Ctrl+C.

## Status

Work in progress — currently returns a fixed "Hello World!" response for any request. Request parsing and routing are not implemented yet.
