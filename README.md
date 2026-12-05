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
bind_address = 127.0.0.1
max_connections = 64
connection_timeout = 30
log_level = info
```

is read as `server.port`. Lines starting with `#` or `;` are comments.
Duplicate keys, malformed lines, oversized values, and oversized files
are rejected with an error naming the offending line.

The config file must be a regular file that is not group- or
world-writable.

| key | meaning | default | constraints |
|---|---|---|---|
| `server.port` | TCP port to listen on | required | 1–65535 |
| `server.bind_address` | IPv4 address to bind | `127.0.0.1` | valid IPv4 |
| `server.max_connections` | max concurrent connections | `64` | ≥ 1; extra connections are rejected |
| `server.connection_timeout` | socket send/recv timeout in seconds | `30` | 0–86400; `0` disables |
| `server.log_level` | minimum log level | `info` | `info`, `warn`, `error` |

## Logging and metrics

Logs go to stdout (`INFO`) and stderr (`WARN`, `ERROR`) with ISO-8601
timestamps and level tags. Connection counters (accepted, rejected,
active, accept errors) are maintained atomically and logged in a
summary at shutdown.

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
waits for in-flight connection threads, logs a metrics summary,
and exits with status 0.

## Backlog

Hardening work that is planned but not implemented yet:

- **Build hardening flags** — `-fstack-protector-strong`,
  `-D_FORTIFY_SOURCE=2`, RELRO (`-Wl,-z,relro,-z,now`), and explicit PIE
  are not enabled in the default build.
- **Sanitizers and static analysis in CI** — no ASan/UBSan/TSan build or
  `cppcheck`/`clang-tidy` run; the threading code in particular deserves
  a TSan pass.
- **Fuzzing the INI parser** — the parser handles untrusted input but
  has no libFuzzer/AFL target.
- **IPv6 support** — the listener is IPv4-only; dual-stack via
  `getaddrinfo` with `AI_PASSIVE` is not implemented.
- **TLS** — connections are plaintext; no certificate handling or
  encrypted transport.
- **Server integration tests in CI** — CI builds and unit-tests but
  never starts the server or connects to it; the shutdown and
  rejection paths are only verified manually.
- **Config file permission checks in tests** — the regular-file and
  write-permission checks are not covered by automated tests.
- **Config reload (SIGHUP)** — changing settings requires a restart.
- **License and versioning** — no LICENSE file, no version tags.
- **Signed commits** — recent commits are unsigned; consider enforcing
  commit signatures on `main`.
