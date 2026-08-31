# http_server_in_c

A minimal HTTP server written from scratch in C using POSIX sockets, built as a learning project to understand how TCP/HTTP servers work under the hood.

## Features

- Raw TCP socket setup (`socket`, `bind`, `listen`, `accept`)
- Basic HTTP request parsing (method, path, version) and routing
- Hardcoded routes: `/`, `/hello`, `/about`, `/users`
- Static file serving from `public/` for any other path, with
  `Content-Type` inferred from file extension (`.html`, `.css`, `.png`,
  falling back to `application/octet-stream`)
- Path traversal protection — requests containing `..` are rejected
  with `400 Bad Request` before the file is opened
- `404 Not Found` for missing files, `405 Method Not Allowed` for
  non-GET requests, `400 Bad Request` for unparseable requests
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
curl http://localhost:8000/index.html
curl http://localhost:8000/style.css
```

Files placed in `public/` are served automatically based on their request path.

Stop the server with Ctrl+C.

## Status

Work in progress. Currently supports basic routing, static file serving, and
content-type detection. Not yet implemented: URL decoding, HTTP headers
parsing (beyond the request line), keep-alive/persistent connections, and
concurrent client handling (requests are currently handled one at a time).
