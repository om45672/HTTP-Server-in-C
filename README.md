# HTTP Server in C

A minimal, dependency-free HTTP/1.1 server written from scratch in C using raw POSIX TCP sockets (`sys/socket.h`). Built as a clean starting point for understanding how HTTP works under the hood—from socket creation and byte-order conversion to request-line parsing and response framing.

---

## Features

- **Zero external dependencies**: Uses only standard C headers and POSIX socket APIs.
- **Raw TCP socket lifecycle**: Implements `socket()`, `setsockopt()`, `bind()`, `listen()`, `accept()`, `recv()`, `send()`, and `close()` directly.
- **Fast restarts**: Enables `SO_REUSEADDR` so the server can rebind to port `8080` immediately after stopping.
- **Request logging**: Prints incoming raw HTTP requests to `stdout`.
- **Bounded request-line parsing**: Safely extracts the HTTP method and request path with width-limited `sscanf()`.
- **Static HTML routing**: Serves `/` and `/about` with `200 OK`, and falls back to `404 Not Found` for unknown paths.
- **HTTP/1.1 response headers**: Includes `Content-Type`, computed `Content-Length`, and `Connection: close`.

---

## Project Structure

```text
http_server_in_c/
├── server.c   # Complete HTTP server source code (98 lines)
├── server     # Precompiled macOS (arm64) binary
└── README.md  # Project documentation
```

> **Note:** The included `server` binary was compiled on macOS (`arm64`). Recompile from `server.c` before running on Linux, BSD, or Intel Macs.

---

## Requirements

- **Operating System**: A POSIX-compliant OS (macOS, Linux, or BSD) supporting `<sys/socket.h>`, `<netinet/in.h>`, and `<unistd.h>`.
  - *Windows is not supported out of the box because it uses Winsock (`<winsock2.h>`) instead of POSIX sockets.*
- **Compiler**: `clang` (`cc`) or `gcc`.
- **Client (optional)**: A web browser or `curl` for testing.

---

## Getting Started

### 1. Compile

Compile `server.c` with warnings enabled:

```sh
cc -Wall -Wextra -o server server.c
```

Or with `gcc`:

```sh
gcc -Wall -Wextra -o server server.c
```

### 2. Run

```sh
./server
```

When startup succeeds, the server prints:

```text
Server is running at http://localhost:8080
```

Press `Ctrl+C` in the terminal to stop the server.

---

## Routes & Usage Examples

### Available Routes

| Path | HTTP Status | Response Body |
| :--- | :--- | :--- |
| `/` | `200 OK` | Welcome HTML page with a link to `/about` |
| `/about` | `200 OK` | About HTML page with a link back to `/` |
| Any other path | `404 Not Found` | Simple HTML 404 error page |

### Testing with `curl`

**Home route (`/`):**

```sh
curl -i http://localhost:8080/
```

Response:

```http
HTTP/1.1 200 OK
Content-Type: text/html; charset=UTF-8
Content-Length: 84
Connection: close

<h1>Welcome!</h1><p>Your C HTTP server is alive.</p><a href='/about'>Go to About</a>
```

**About route (`/about`):**

```sh
curl -i http://localhost:8080/about
```

Response:

```http
HTTP/1.1 200 OK
Content-Type: text/html; charset=UTF-8
Content-Length: 89
Connection: close

<h1>About Page</h1><p>Built from scratch with raw C sockets.</p><a href='/'>Back Home</a>
```

**Unknown route (`/missing`):**

```sh
curl -i http://localhost:8080/missing
```

Response:

```http
HTTP/1.1 404 Not Found
Content-Type: text/html; charset=UTF-8
Content-Length: 55
Connection: close

<h1>404 Not Found</h1><p>That route does not exist.</p>
```

### Server Console Output

Every received request is logged to `stdout`:

```text
---- Incoming Request ---
GET / HTTP/1.1
Host: localhost:8080
User-Agent: curl/8.x
Accept: */*

```

You can also visit `http://localhost:8080` directly in a web browser and click between the Home and About links.

---

## How It Works

### Request Lifecycle

```text
socket(AF_INET, SOCK_STREAM, 0)
  │
  ▼
setsockopt(SO_REUSEADDR)
  │
  ▼
bind(0.0.0.0:8080) ──▶ listen(backlog = 10)
                           │
                           ▼
                    ┌──▶ accept()  (blocks until a client connects)
                    │      │
                    │      ▼
                    │    recv()    (reads up to 4095 bytes + '\0')
                    │      │
                    │      ▼
                    │    sscanf()  (extracts method & path)
                    │      │
                    │      ▼
                    │    Route match ("/", "/about", or 404)
                    │      │
                    │      ▼
                    │    snprintf() ──▶ send() ──▶ close(client_fd)
                    │                                    │
                    └────────────────────────────────────┘
```

### Step-by-Step Breakdown (`server.c`)

1. **Create the TCP socket (`socket`)**
   Creates an IPv4 (`AF_INET`), TCP (`SOCK_STREAM`) socket file descriptor (`server_fd`), exiting with `EXIT_FAILURE` if creation fails.
2. **Configure socket options (`setsockopt`)**
   Sets `SO_REUSEADDR` on `server_fd` so the OS allows rebinding the port even if old connections are still in `TIME_WAIT`.
3. **Bind to an address and port (`struct sockaddr_in` + `bind`)**
   Zero-initializes `server_addr` with `memset`, sets `sin_family = AF_INET`, binds to all local interfaces via `INADDR_ANY` (`0.0.0.0`), and converts `PORT` (`8080`) to network byte order using `htons()`.
4. **Listen for incoming connections (`listen`)**
   Marks `server_fd` as a passive socket with a backlog of `10` queued pending connections.
5. **Accept and read requests (`accept` + `recv`)**
   Enters an infinite `while (1)` loop, accepting one client (`client_fd`) at a time, reading up to `BUFFER_SIZE - 1` (`4095`) bytes into `buffer`, and null-terminating at `buffer[bytes_read] = '\0'`.
6. **Parse and route (`sscanf` + `strcmp`)**
   Reads up to 15 characters into `method` and 255 characters into `path` using `sscanf(buffer, "%15s %255s", method, path)`, then selects `status` and `body` based on `path`.
7. **Format and send the response (`snprintf` + `send` + `close`)**
   Builds an HTTP/1.1 response with `Content-Type: text/html; charset=UTF-8`, `Content-Length`, `Connection: close`, a `\r\n\r\n` header separator, and the HTML body, sends it over `client_fd`, and closes the client socket.

---

## Configuration

Compile-time constants at the top of `server.c`:

| Macro | Default | Description |
| :--- | :--- | :--- |
| `PORT` | `8080` | TCP port the server binds to |
| `BUFFER_SIZE` | `4096` | Byte size of both the request receive buffer and response send buffer |

After modifying either value in `server.c`, recompile the binary for changes to take effect.

---

## Known Limitations & Potential Improvements

Because this server is intentionally minimal and synchronous, keep the following behaviors in mind:

- **Single-threaded execution**: Requests are handled sequentially in one `while (1)` loop; a slow client blocks subsequent connections until `close(client_fd)`. Concurrency can be added with `pthread`, `fork()`, or I/O multiplexing (`poll`, `kqueue`, `epoll`).
- **Method-agnostic routing**: `method` is parsed from the request line, but routing only checks `path`, so `GET /`, `POST /`, and `HEAD /` all return the same HTML body.
- **Single-read / single-write I/O**: Assumes the entire HTTP request arrives in one `recv()` call (under `4096` bytes) and the response fits in `BUFFER_SIZE` and sends in a single `send()` call without checking for partial writes or `snprintf()` truncation.
- **No persistent connections**: Always responds with `Connection: close` and closes `client_fd` after each request.
- **No static file serving**: Responses are hardcoded HTML strings rather than files read from disk with MIME-type detection.
- **No graceful signal handling**: Terminating with `Ctrl+C` (`SIGINT`) ends the process directly instead of breaking out of `while (1)` to reach `close(server_fd)`.
- **Unchecked `setsockopt()` return value**: Errors from `setsockopt()` are currently ignored.
