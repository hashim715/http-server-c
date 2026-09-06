# http_server_in_c

A minimal HTTP server written from scratch in C using POSIX sockets, built as a learning project to understand how TCP/HTTP servers work under the hood.

## TCP vs HTTP, simply

- **TCP** is just a raw, ordered, reliable stream of bytes between two
  sockets. TCP itself has no idea what those bytes mean — no concept of
  a "request," a "response," a method, or a path. `epoll_echo.c` is a
  TCP server: it only calls `recv`/`send` on raw bytes and echoes them
  back, with zero knowledge of HTTP.
- **HTTP** is a text-based protocol built *on top of* TCP that gives
  those bytes meaning — a request line (method, path, version), headers,
  and a body, followed by a status line and headers/body in the
  response. `server.c` is an HTTP server: it reads the same kind of raw
  TCP bytes but then parses them as HTTP (`parse_request`) and routes
  them (`route_request`) instead of just echoing them back.

In short: TCP moves bytes, HTTP gives the bytes structure and meaning.

## Features

- Raw TCP socket setup (`socket`, `bind`, `listen`, `accept`)
- Basic HTTP request parsing (method, path, version) and routing
- Hardcoded routes: `/`, `/hello`, `/about`, `GET /users`
- `POST /users` parses the `Content-Length` header and request body,
  returning `201 Created` on success or `400 Bad Request` if either
  is missing
- Static file serving from `public/` for any other path, with
  `Content-Type` inferred from file extension (`.html`, `.css`, `.png`,
  falling back to `application/octet-stream`)
- Path traversal protection — requests containing `..` are rejected
  with `400 Bad Request` before the file is opened
- `404 Not Found` for missing files, `405 Method Not Allowed` for
  unsupported methods, `400 Bad Request` for unparseable requests
- Concurrent client handling — each connection is served on its own
  thread (`pthread_create`/`pthread_detach`), with a mutex guarding
  shared console output
- `SO_REUSEADDR` so the server can restart immediately without "Address already in use" errors

This is a **multithreaded HTTP server**: it parses and routes real HTTP
requests (method, path, headers, body), and handles multiple clients at
once by spawning a new thread per connection.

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
curl http://localhost:8000/index.html
curl http://localhost:8000/style.css
curl -X POST http://localhost:8000/users -d '{"name":"test"}'
```

Files placed in `public/` are served automatically based on their request path.

Stop the server with Ctrl+C.

## Status

Work in progress. Currently supports basic routing, static file serving,
content-type detection, a minimal POST /users route with body parsing, and
concurrent client handling via one thread per connection. Not yet
implemented: actually storing/using POST body data, URL decoding,
general HTTP header parsing, and keep-alive/persistent connections.

## epoll echo server (`epoll_echo.c`)

A separate, minimal raw TCP echo server (`epoll_echo.c`) exploring a
single-threaded event loop architecture instead of one-thread-per-connection:

- Non-blocking listening and client sockets (`fcntl` + `O_NONBLOCK`)
- A single `epoll` instance multiplexes the listening socket and all
  client sockets on one thread
- Accepts all pending connections per `EPOLLIN` event on the listening
  socket, draining with `accept()` until `EAGAIN`/`EWOULDBLOCK`
- Echoes back whatever each client sends, draining each socket's
  buffered data per event the same way
- Handles many simultaneous connections without spawning a thread per
  client

This is a **TCP server**, not an HTTP server: it never parses a request
line, headers, or a body — it just reads whatever bytes a client sends and
writes the same bytes back. It handles concurrency differently too —
instead of one thread per connection (like `server.c`), one thread
watches all connections at once via `epoll` and reacts only when a socket
actually has data ready.

`epoll` is Linux-only, so this doesn't build on macOS directly. Run it via
Docker instead:

```sh
docker build -t epoll-echo .
docker run --rm -p 8000:8000 epoll-echo
```

Test it with netcat (it echoes back whatever you send):

```sh
echo "hello" | nc localhost 8000
```

`nc` (netcat) is a command-line tool for reading and writing raw data over
TCP/UDP connections. It's used here instead of `curl` because this server
speaks no HTTP at all — it just echoes back raw bytes — so a plain TCP
client is needed to open the connection, send data, and print whatever
comes back.
