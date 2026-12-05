# mistral-ai

A threaded TCP server in C targeting Linux, built with gcc.

## Layout

```
include/     public headers
src/         sources (entry point in src/main.c)
tests/       unit tests and a minimal test framework
server.ini   example configuration
```

## Configuration

The server reads an INI file (path given as the first CLI argument,
default `server.ini`). Sections are prefixed to keys, so:

```ini
[server]
port = 8080
```

is read as `server.port`. Lines starting with `#` or `;` are comments.

## Build and test

```sh
make            # build the server into build/app
make test       # build and run unit tests
make clean      # remove build artifacts
```

## Run

```sh
./build/app             # uses server.ini
./build/app my.ini      # uses a custom config
```

The server listens on the configured port. Each accepted connection is
handed to its own detached thread, which currently prints a
`Connection from <ip>:<port>` message and closes the socket.

Pressing Ctrl-C (SIGINT) or sending SIGTERM stops the accept loop,
closes the listening socket, prints `Shutting down`, and exits with
status 0.
